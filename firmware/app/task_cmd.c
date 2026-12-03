/**
 * @file    task_cmd.c
 * @brief   M2-T3：命令/触发任务——UART 命令与 B1 按键 → trigger 队列。
 *
 * 数据来源：
 *   - USART3 RXNE 中断（app_uart.c）：字节入 g_q_uart_rx，并通知本任务；
 *   - B1 EXTI 钩子（app_rtos.c）：只通知本任务，按键去抖由 button_take_press 完成。
 */
#include "app_rtos_internal.h"

#include "app_uart.h"
#include "button.h"
#include "sensor_probe.h"
#include "timebase.h"

#define APP_TRIGGER_REASON_UART   1U
#define APP_TRIGGER_REASON_BUTTON 2U

static void send_trigger(uint8_t reason)
{
    app_trigger_msg_t msg;

    msg.reason = reason;
    if (xQueueSend(g_q_trigger, &msg, 0) != pdPASS) {
        g_trigger_drops++;
    } else {
        g_trigger_queued++;
    }
}

void task_cmd(void *arg)
{
    uint8_t byte;

    (void)arg;
    for (;;) {
        /* 被 UART 字节或按键中断唤醒；20 ms 兜底用于去抖时间推进 */
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20));

        {
            UBaseType_t n = uxQueueMessagesWaiting(g_q_uart_rx);
            if ((uint32_t)n > g_q_uart_max) {
                g_q_uart_max = (uint32_t)n;
            }
        }

        while (xQueueReceive(g_q_uart_rx, &byte, 0) == pdPASS) {
            if (byte == (uint8_t)'T') {
                send_trigger(APP_TRIGGER_REASON_UART);
            } else if (byte == (uint8_t)'X') {
                /* M2-A5 故障注入：下一次帧发送的完成中断不唤醒 export（验证超时/恢复） */
                app_uart_test_stall_tc_once();
            } else if (byte == (uint8_t)'B') {
                /* M2 调试：软件模拟按键触发（用于 ISSUE-0007 对照，不改物理按键路径） */
                send_trigger(APP_TRIGGER_REASON_BUTTON);
            } else if (byte == (uint8_t)'P') {
                /* M4-T0B：临时 RB I2C/WHO_AM_I 探测 */
                sensor_probe_run();
            }
            /* 其他字节暂忽略 */
        }

        if (button_take_press(timebase_now_us()) != 0U) {
            send_trigger(APP_TRIGGER_REASON_BUTTON);
        }

        g_cmd_loops++;
    }
}
