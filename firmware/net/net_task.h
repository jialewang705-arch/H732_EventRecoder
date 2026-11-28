/**
 * @file    net_task.h
 * @brief   M3-T1a：lwIP 启动与 netif（静态 IP）最小入口。
 */
#ifndef NET_TASK_H
#define NET_TASK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint8_t ip[4];
    uint8_t mask[4];
    uint8_t gw[4];
    uint8_t link_up;
    uint8_t connected;   /* TCP client accepted */
    uint8_t srv_ready;   /* TCP server listening */
    uint8_t link_speed_mbps;
    uint8_t full_duplex;
    uint32_t link_changes;
    uint32_t init_rc;    /* 0 = netif_add 成功 */
    uint32_t conn_total;
    uint32_t conn_closed;
    uint32_t accept_err;
    uint32_t tx_ok;
    uint32_t tx_err;
    uint32_t tx_timeout;
    uint32_t tx_drop;
    uint32_t tx_bytes;
    uint32_t rx_bytes;
    uint32_t eth_rx_drop;
} net_status_t;

/** @brief 初始化 lwIP（tcpip_init）+ netif（静态 IP 192.168.1.50/24）+ link/server 线程。 */
void net_init(void);

/** @brief 读取当前 netif/服务器状态（只读快照）。 */
void net_get_status(net_status_t *out);

/** @brief 是否有 TCP 客户端连接。 */
uint8_t net_is_connected(void);

/**
 * @brief 通过 TCP 发送一帧（export 任务调用；会等待 net 任务完成/超时）。
 * @param data/len 帧数据（调用期间有效）
 * @param timeout_ms 等待网络发送完成的超时
 * @retval 0 成功；1 未连接/队列满/发送失败/超时
 */
uint8_t net_send_frame(const uint8_t *data, uint16_t len, uint32_t timeout_ms);

/** @brief 通知 netif 状态变化（link 回调内部使用；外部只读）。 */
extern volatile uint32_t g_net_link_changes;

#ifdef __cplusplus
}
#endif

#endif /* NET_TASK_H */
