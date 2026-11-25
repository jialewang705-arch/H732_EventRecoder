/**
 * @file    task_export.c
 * @brief   M2-T1：导出任务骨架（T5 改为 DMA 非阻塞发送）。
 */
#include "app_rtos_internal.h"

void task_export(void *arg)
{
    app_export_msg_t msg;
    (void)arg;
    for (;;) {
        /* T5：收到窗口槽位后组帧，用 UART DMA + 信号量/超时发送 */
        if (xQueueReceive(g_q_export, &msg, pdMS_TO_TICKS(1000)) == pdPASS) {
            (void)msg;
        }
        g_export_loops++;
    }
}
