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
    uint32_t link_changes;
    uint32_t init_rc; /* 0 = netif_add 成功 */
} net_status_t;

/** @brief 初始化 lwIP（tcpip_init）+ netif（静态 IP 192.168.1.50/24）+ link 监测线程。 */
void net_init(void);

/** @brief 读取当前 netif 状态（线程安全：只读快照）。 */
void net_get_status(net_status_t *out);

/** @brief 通知 netif 状态变化（link 回调内部使用；外部只读）。 */
extern volatile uint32_t g_net_link_changes;

#ifdef __cplusplus
}
#endif

#endif /* NET_TASK_H */
