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
#include "ethernetif.h"
#include "cmsis_os.h"

struct netif gnetif;

static net_status_t s_status;
static osThreadId_t s_link_thread = NULL;

volatile uint32_t g_net_link_changes = 0U;

static void net_link_callback(struct netif *netif)
{
    if (netif_is_link_up(netif)) {
        s_status.link_up = 1U;
    } else {
        s_status.link_up = 0U;
    }
    g_net_link_changes++;
}

void net_init(void)
{
    ip_addr_t ip;
    ip_addr_t mask;
    ip_addr_t gw;
    err_t rc;
    osThreadAttr_t attr;

    (void)memset(&s_status, 0, sizeof(s_status));
    s_status.init_rc = 1U;

    /* lwIP 的堆（LWIP_RAM_HEAP_POINTER）在 D2 SRAM1；先开时钟 */
    __HAL_RCC_D2SRAM1_CLK_ENABLE();

    tcpip_init(NULL, NULL);

    IP_ADDR4(&ip, 192U, 168U, 1U, 50U);
    IP_ADDR4(&mask, 255U, 255U, 255U, 0U);
    IP_ADDR4(&gw, 0U, 0U, 0U, 0U);

    rc = ERR_OK;
    if (netif_add(&gnetif, &ip, &mask, &gw, NULL, ethernetif_init, tcpip_input) == NULL) {
        rc = ERR_IF;
    }
    s_status.init_rc = (uint32_t)rc;
    if (rc != ERR_OK) {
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
    attr.stack_size = 2048U;
    attr.priority = osPriorityNormal;
    s_link_thread = osThreadNew(ethernet_link_thread, &gnetif, &attr);
    if (s_link_thread == NULL) {
        s_status.init_rc = 2U;
    }
}

void net_get_status(net_status_t *out)
{
    if (out == NULL) {
        return;
    }
    *out = s_status;
    out->link_changes = g_net_link_changes;
}
