/**
 * @file    task_window.c
 * @brief   M2-T1：事件窗口任务骨架（T4 接入状态机与双缓冲）。
 */
#include "app_rtos_internal.h"

void task_window(void *arg)
{
    app_trigger_msg_t msg;
    (void)arg;
    for (;;) {
        /* T4：收到触发后运行窗口状态机，READY 时把槽位投入 g_q_export */
        if (xQueueReceive(g_q_trigger, &msg, pdMS_TO_TICKS(1000)) == pdPASS) {
            (void)msg;
        }
        g_window_loops++;
    }
}
