/**
 * @file    task_export.c
 * @brief   M2-T4：导出任务骨架——校验窗口完整性并归还槽位（T5 改为 DMA 组帧发送）。
 *
 * T4 目前只做：
 *   - 校验窗口 960 条、seq 连续、post_lost=0；
 *   - 记录 g_window_ok/bad、最近窗口 seq 范围；
 *   - 模拟 20 ms 处理时间后把槽位归还 g_q_free_slots。
 * T5 会把这段换成“组 23,088 B 帧 + UART DMA + 超时/确认”。
 */
#include "app_rtos_internal.h"

#include "event_window.h"

void task_export(void *arg)
{
    app_export_msg_t msg;

    (void)arg;
    for (;;) {
        if (xQueueReceive(g_q_export, &msg, pdMS_TO_TICKS(1000)) == pdPASS) {
            if ((msg.count == EVENT_WINDOW_TOTAL_SAMPLES) &&
                (msg.post_lost == 0U) &&
                ((msg.seq_last - msg.seq_first) == (EVENT_WINDOW_TOTAL_SAMPLES - 1U))) {
                g_window_ok++;
            } else {
                g_window_bad++;
            }
            g_last_win_first = msg.seq_first;
            g_last_win_last = msg.seq_last;
            g_export_done++;

            /* T4 占位：模拟导出耗时；T5 换成真正的非阻塞发送 */
            vTaskDelay(pdMS_TO_TICKS(20));

            (void)xQueueSend(g_q_free_slots, &msg.slot, 0);
        }
        g_export_loops++;
    }
}
