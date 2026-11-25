/**
 * @file    task_acq.c
 * @brief   M2-T1：采集任务骨架（T2 接入 TIM6 通知 + synth + 环缓存）。
 */
#include "app_rtos_internal.h"

void task_acq(void *arg)
{
    (void)arg;
    for (;;) {
        /* T2：这里改为等待 TIM6 的 xTaskNotifyGiveFromISR，然后取时间戳→synth→ring_push */
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
        g_acq_loops++;
    }
}
