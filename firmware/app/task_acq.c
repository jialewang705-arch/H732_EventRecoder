/**
 * @file    task_acq.c
 * @brief   M2-T2：采集任务——从 TIM6 时间戳队列取时间戳，生成合成样本并压入环缓存。
 */
#include "app_rtos_internal.h"
#include "app_m1.h"

void task_acq(void *arg)
{
    uint64_t ts_us;

    (void)arg;
    for (;;) {
        if (xQueueReceive(g_q_sample_ts, &ts_us, pdMS_TO_TICKS(1000)) == pdPASS) {
            UBaseType_t n = uxQueueMessagesWaiting(g_q_sample_ts);
            if ((uint32_t)n > g_q_sample_max) {
                g_q_sample_max = (uint32_t)n;
            }
            app_m1_produce_sample(ts_us);
            g_acq_loops++;
        }
    }
}
