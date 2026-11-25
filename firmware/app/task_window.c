/**
 * @file    task_window.c
 * @brief   M2-T3：窗口任务骨架——消费触发消息并计数（T4 接窗口状态机/双缓冲）。
 */
#include "app_rtos_internal.h"

void task_window(void *arg)
{
    app_trigger_msg_t msg;
    (void)arg;
    for (;;) {
        if (xQueueReceive(g_q_trigger, &msg, pdMS_TO_TICKS(1000)) == pdPASS) {
            (void)msg;
            g_trigger_rx++;
        }
        g_window_loops++;
    }
}
