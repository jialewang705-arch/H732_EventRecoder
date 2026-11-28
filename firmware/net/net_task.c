/**
 * @file    net_task.c
 * @brief   M3-T1a：启动 lwIP（CMSIS-RTOS V2 适配）+ 静态 IP netif + PHY link 线程。
 *
 * 网络参数（M3 默认，见 docs/M3_PLAN.md）：
 *   板子 192.168.1.50/24，主机 USB-Ethernet 192.168.1.10/24，无网关。
 * T1a 不启动 TCP server；T2 在 netconn 层加帧传输。
 */
#include "net_task.h"

#include <string.h>

#include "main.h"
#include "lwip/tcpip.h"
#include "lwip/netif.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"
#include "lwip/api.h"
#include "ethernetif.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#define NET_TCP_PORT 5000U
#define NET_TASK_STACK_WORDS 1024U
#define NET_TASK_PRIO 2U
#define NET_TCP_SEND_TIMEOUT_MS 2000U

struct netif gnetif;

static net_status_t s_status;
static osThreadId_t s_link_thread = NULL;
static TaskHandle_t s_net_task = NULL;
static QueueHandle_t s_q_net_frame = NULL;
static SemaphoreHandle_t s_net_tx_done = NULL;

typedef struct
{
    const uint8_t *data;
    uint16_t len;
    volatile uint8_t *result;
} net_tx_msg_t;

volatile uint32_t g_net_link_changes = 0U;
volatile uint8_t g_net_connected = 0U;
volatile uint8_t g_net_srv_ready = 0U;
volatile uint32_t g_net_tx_ok = 0U;
volatile uint32_t g_net_tx_err = 0U;
volatile uint32_t g_net_tx_timeout = 0U;
volatile uint32_t g_net_conn_total = 0U;
volatile uint32_t g_net_conn_closed = 0U;
volatile uint32_t g_net_accept_err = 0U;
volatile uint32_t g_net_tx_drop = 0U;
volatile uint32_t g_net_tx_bytes = 0U;
volatile uint32_t g_net_rx_bytes = 0U;
extern volatile uint32_t g_eth_link_speed_mbps;
extern volatile uint32_t g_eth_link_full_duplex;
extern volatile uint32_t g_eth_rx_drop;

static void net_link_callback(struct netif *netif)
{
    if (netif_is_link_up(netif)) {
        s_status.link_up = 1U;
    } else {
        s_status.link_up = 0U;
    }
    g_net_link_changes++;
}

/* 有界发送：send_timeout 非 0 时 netconn_write() 不能直接用于阻塞发送；
 * 用 netconn_write_partly() 分块，单次最多等 NET_TCP_SEND_TIMEOUT_MS，慢消费者会失败返回。 */
static uint8_t net_write_all(struct netconn *conn, const uint8_t *data, uint16_t len)
{
    size_t offset = 0U;

    while (offset < (size_t)len) {
        size_t written = 0U;
        err_t err = netconn_write_partly(conn, data + offset,
                                         (size_t)len - offset,
                                         NETCONN_COPY, &written);
        offset += written;
        if (offset >= (size_t)len) {
            return 1U;
        }
        if ((err != ERR_OK) || (written == 0U)) {
            return 0U;
        }
    }
    return 1U;
}

static void net_server_task(void *arg)
{
    struct netconn *srv;
    struct netconn *conn;
    net_tx_msg_t msg;

    (void)arg;

    srv = netconn_new(NETCONN_TCP);
    if (srv == NULL) {
        s_status.init_rc = 3U;
        for (;;) { vTaskDelay(pdMS_TO_TICKS(1000)); }
    }

    if (netconn_bind(srv, IP_ADDR_ANY, NET_TCP_PORT) != ERR_OK) {
        s_status.init_rc = 4U;
        netconn_delete(srv);
        for (;;) { vTaskDelay(pdMS_TO_TICKS(1000)); }
    }
    if (netconn_listen(srv) != ERR_OK) {
        s_status.init_rc = 5U;
        netconn_delete(srv);
        for (;;) { vTaskDelay(pdMS_TO_TICKS(1000)); }
    }
    g_net_srv_ready = 1U;

    for (;;) {
        err_t acc_err = netconn_accept(srv, &conn);
        if ((acc_err != ERR_OK) || (conn == NULL)) {
            g_net_accept_err++;
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        g_net_conn_total++;
        g_net_connected = 1U;
        netconn_set_recvtimeout(conn, 100);
        netconn_set_sendtimeout(conn, NET_TCP_SEND_TIMEOUT_MS);

        for (;;) {
            struct netbuf *inbuf = NULL;
            err_t recv_err = netconn_recv(conn, &inbuf);
            if (recv_err == ERR_OK) {
                if (inbuf != NULL) {
                    g_net_rx_bytes += netbuf_len(inbuf);
                }
                netbuf_delete(inbuf);
                continue;
            }
            if ((recv_err != ERR_TIMEOUT) && (recv_err != ERR_WOULDBLOCK)) {
                break; /* client closed/reset */
            }

            if (xQueueReceive(s_q_net_frame, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
                continue;
            }
            if (net_write_all(conn, msg.data, msg.len) != 0U) {
                *msg.result = 1U;
                g_net_tx_ok++;
                g_net_tx_bytes += msg.len;
            } else {
                *msg.result = 0U;
                g_net_tx_err++;
                (void)xSemaphoreGive(s_net_tx_done);
                break;
            }
            (void)xSemaphoreGive(s_net_tx_done);
        }

        g_net_connected = 0U;
        g_net_conn_closed++;
        netconn_close(conn);
        netconn_delete(conn);
    }
}

void net_init(void)
{
    ip_addr_t ip;
    ip_addr_t mask;
    ip_addr_t gw;
    osThreadAttr_t attr;

    (void)memset(&s_status, 0, sizeof(s_status));
    s_status.init_rc = 1U;

    /* lwIP 的堆（LWIP_RAM_HEAP_POINTER）在 D2 SRAM1；先开时钟 */
    __HAL_RCC_D2SRAM1_CLK_ENABLE();

    s_q_net_frame = xQueueCreate(2U, sizeof(net_tx_msg_t));
    s_net_tx_done = xSemaphoreCreateBinary();
    if ((s_q_net_frame == NULL) || (s_net_tx_done == NULL)) {
        s_status.init_rc = 6U;
        return;
    }

    tcpip_init(NULL, NULL);

    IP_ADDR4(&ip, 192U, 168U, 1U, 50U);
    IP_ADDR4(&mask, 255U, 255U, 255U, 0U);
    IP_ADDR4(&gw, 0U, 0U, 0U, 0U);

    if (netif_add(&gnetif, &ip, &mask, &gw, NULL, ethernetif_init, tcpip_input) == NULL) {
        s_status.init_rc = 7U;
        return;
    }

    netif_set_default(&gnetif);
    netif_set_link_callback(&gnetif, net_link_callback);
    netif_set_up(&gnetif);

    s_status.ip[0] = 192U;
    s_status.ip[1] = 168U;
    s_status.ip[2] = 1U;
    s_status.ip[3] = 50U;
    s_status.mask[0] = 255U;
    s_status.mask[1] = 255U;
    s_status.mask[2] = 255U;
    s_status.mask[3] = 0U;

    (void)memset(&attr, 0, sizeof(attr));
    attr.name = "EthLink";
    attr.stack_size = 4096U;
    attr.priority = osPriorityNormal;
    s_link_thread = osThreadNew(ethernet_link_thread, &gnetif, &attr);
    if (s_link_thread == NULL) {
        s_status.init_rc = 8U;
        return;
    }

    if (xTaskCreate(net_server_task, "net", NET_TASK_STACK_WORDS, NULL,
                    NET_TASK_PRIO, &s_net_task) != pdPASS) {
        s_status.init_rc = 9U;
        return;
    }

    s_status.init_rc = 0U;
}

void net_get_status(net_status_t *out)
{
    if (out == NULL) {
        return;
    }
    *out = s_status;
    out->link_changes = g_net_link_changes;
    out->connected = g_net_connected;
    out->srv_ready = g_net_srv_ready;
    out->tx_ok = g_net_tx_ok;
    out->tx_err = g_net_tx_err;
    out->tx_timeout = g_net_tx_timeout;
    out->conn_total = g_net_conn_total;
    out->conn_closed = g_net_conn_closed;
    out->accept_err = g_net_accept_err;
    out->tx_drop = g_net_tx_drop;
    out->tx_bytes = g_net_tx_bytes;
    out->rx_bytes = g_net_rx_bytes;
    out->eth_rx_drop = g_eth_rx_drop;
    out->link_speed_mbps = (uint8_t)g_eth_link_speed_mbps;
    out->full_duplex = (uint8_t)g_eth_link_full_duplex;
}

uint8_t net_is_connected(void)
{
    return g_net_connected;
}

uint8_t net_send_frame(const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    net_tx_msg_t msg;
    volatile uint8_t result = 0U;

    if ((data == NULL) || (len == 0U) || (g_net_connected == 0U) ||
        (s_q_net_frame == NULL) || (s_net_tx_done == NULL)) {
        return 1U;
    }

    msg.data = data;
    msg.len = len;
    msg.result = &result;

    if (xQueueSend(s_q_net_frame, &msg, pdMS_TO_TICKS(100)) != pdPASS) {
        g_net_tx_drop++;
        g_net_tx_err++;
        return 1U;
    }
    if (xSemaphoreTake(s_net_tx_done, pdMS_TO_TICKS(timeout_ms)) != pdTRUE) {
        g_net_tx_timeout++;
        return 1U;
    }
    return (result != 0U) ? 0U : 1U;
}
