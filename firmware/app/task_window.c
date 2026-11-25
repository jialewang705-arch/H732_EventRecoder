/**
 * @file    task_window.c
 * @brief   M2-T4：窗口任务——触发后按 M1 事件窗口状态机取 960 条，双缓冲交给导出任务。
 *
 * 流程：
 *   trigger 队列 → 取一个空闲槽位（g_q_free_slots）→ event_window_trigger()
 *   → 每 5 ms event_window_poll() 直到 READY → 填写 app_export_msg_t
 *   → 投 g_q_export（深度 2）→ event_window_ack()（槽位仍算占用，直到 export 归还）
 *
 * 双缓冲：两个槽位各自有 960 条缓冲；export 未归还的槽位不会被复用。
 */
#include "app_rtos_internal.h"

#include "app_m1.h"
#include "event_window.h"
#include "timebase.h"

static event_window_t s_win[APP_WINDOW_SLOTS];
static event_record_t s_storage[APP_WINDOW_SLOTS][EVENT_WINDOW_TOTAL_SAMPLES];
static uint8_t s_win_initialized = 0U;

static void window_init_once(void)
{
    uint8_t i;

    if (s_win_initialized != 0U) {
        return;
    }
    for (i = 0U; i < APP_WINDOW_SLOTS; i++) {
        (void)event_window_init(&s_win[i], s_storage[i],
                                EVENT_WINDOW_PRE_SAMPLES, EVENT_WINDOW_POST_SAMPLES);
    }
    s_win_initialized = 1U;
}

void task_window(void *arg)
{
    app_trigger_msg_t trig;
    app_export_msg_t exp;
    uint8_t slot;

    (void)arg;
    window_init_once();

    for (;;) {
        if (xQueueReceive(g_q_trigger, &trig, pdMS_TO_TICKS(1000)) != pdPASS) {
            g_window_loops++;
            continue;
        }
        {
            UBaseType_t n = uxQueueMessagesWaiting(g_q_trigger);
            if ((uint32_t)n > g_q_trigger_max) {
                g_q_trigger_max = (uint32_t)n;
            }
        }
        g_trigger_rx++;

        /* 没有空闲槽位（export 还没归还）→ 丢弃本次触发 */
        if (xQueueReceive(g_q_free_slots, &slot, 0) != pdPASS) {
            g_window_drop++;
            g_window_loops++;
            continue;
        }

        if (event_window_trigger(&s_win[slot], app_m1_ring(), timebase_now_us()) == 0U) {
            (void)xQueueSend(g_q_free_slots, &slot, 0);
            g_window_drop++;
            g_window_loops++;
            continue;
        }

        /* 追 post 窗口：每 5 ms 推进一次状态机，直到 READY（约 2 s） */
        while (event_window_poll(&s_win[slot], app_m1_ring(), timebase_now_us()) == 0U) {
            vTaskDelay(pdMS_TO_TICKS(5));
        }

        exp.slot = slot;
        exp.reason = trig.reason;
        exp.count = event_window_count(&s_win[slot]);
        exp.seq_first = s_win[slot].seq_first;
        exp.seq_last = s_win[slot].seq_last;
        exp.pre_truncated = (uint8_t)s_win[slot].pre_truncated;
        exp.post_lost = (uint8_t)s_win[slot].post_lost;
        exp.records = s_storage[slot];
        g_window_ready++;

        if (xQueueSend(g_q_export, &exp, 0) != pdPASS) {
            /* 导出队列满：丢窗口，归还槽位 */
            g_window_drop++;
            (void)xQueueSend(g_q_free_slots, &slot, 0);
        }

        event_window_ack(&s_win[slot]);
        g_window_loops++;
    }
}
