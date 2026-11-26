/**
 * @file    app_uart.h
 * @brief   M2：USART3 RX 中断 + 非阻塞 TX（T5）。
 */
#ifndef APP_UART_H
#define APP_UART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 使能 USART3 RX 中断（RXNE），中断里只投队列 + 通知 cmd 任务。 */
void app_uart_rx_init(void);

/**
 * @brief 阻塞式日志发送（带发送互斥，避免与帧导出交错）。
 * @note  只应在任务上下文调用；调度器未启动时直接发送。
 */
void app_uart_log(const uint8_t *buf, uint16_t len);

/**
 * @brief 启动一次非阻塞发送（TXE/TC 中断驱动）。
 * @note  调用者必须已持有 g_uart_tx_mutex；完成后 g_uart_tx_done 被 give。
 * @retval 0 成功启动；1 参数非法/已有发送在进行
 */
uint32_t app_uart_send_async(const uint8_t *buf, uint16_t len);

/** @brief 中止当前异步发送（超时/错误路径），清 TXE/TC 中断。 */
void app_uart_abort_tx(void);

/**
 * @brief 测试钩子：下一次帧发送的 TC 完成中断不 give g_uart_tx_done，用于验证超时/恢复路径。
 * @note  仅用于 M2-A5 故障注入；正常固件里由命令 'X' 触发，TC 中断里自清。
 */
void app_uart_test_stall_tc_once(void);

/** @brief 测试钩子计数（A5 证据：请求次数/真正抑制 TC 完成次数）。 */
extern volatile uint32_t g_uart_test_stall_req;
extern volatile uint32_t g_uart_test_stall_hits;

#ifdef __cplusplus
}
#endif

#endif /* APP_UART_H */
