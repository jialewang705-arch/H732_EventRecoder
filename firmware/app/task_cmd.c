/**
 * @file    task_cmd.c
 * @brief   M2-T1：命令/触发任务骨架（T3 接入 USART3 RX 中断与按键中断）。
 */
#include "app_rtos_internal.h"

void task_cmd(void *arg)
{
    uint8_t byte;
    (void)arg;
    for (;;) {
        /* T3：UART RX 中断把字节投入 g_q_uart_rx；按键中断置事件后也在这里处理 */
        (void)xQueueReceive(g_q_uart_rx, &byte, pdMS_TO_TICKS(1000));
        g_cmd_loops++;
    }
}
