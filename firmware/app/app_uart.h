/**
 * @file    app_uart.h
 * @brief   M2-T3：USART3 接收中断（RXNE）初始化。
 */
#ifndef APP_UART_H
#define APP_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 使能 USART3 RX 中断（RXNE），中断里只投队列 + 通知 cmd 任务。 */
void app_uart_rx_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_UART_H */
