/**
 * @file    task_health.c
 * @brief   M2-T3：健康监测任务（每秒打印采集/触发/队列/栈水位/堆）。
 *
 * 只有健康任务写串口（避免多个任务争用 UART）；T6 再扩展 CPU 占用/看门狗等。
 */
#include "app_rtos_internal.h"

#include "main.h"
#include "app_m1.h"
#include "button.h"

void task_health(void *arg)
{
    TickType_t last_wake;
    uint32_t led = 0U;
    app_m1_src_stats_t src;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;) {
        led ^= 1U;
        HAL_GPIO_WritePin(LD1_GREEN_GPIO_Port, LD1_GREEN_Pin,
                          (led != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        app_m1_get_src_stats(&src);

        app_rtos_log_str("HEALTH t=");
        app_rtos_log_u32((uint32_t)xTaskGetTickCount());
        app_rtos_log_str(" hal=");
        app_rtos_log_u32((uint32_t)HAL_GetTick());
        app_rtos_log_str(" heap=");
        app_rtos_log_u32((uint32_t)xPortGetFreeHeapSize());
        app_rtos_log_str(" min=");
        app_rtos_log_u32((uint32_t)xPortGetMinimumEverFreeHeapSize());

        app_rtos_log_str(" | ring p=");
        app_rtos_log_u32(src.produced);
        app_rtos_log_str(" ovw=");
        app_rtos_log_u32(src.overwritten);
        app_rtos_log_str(" isr=");
        app_rtos_log_u32(src.isr_count);

        app_rtos_log_str(" | trig q=");
        app_rtos_log_u32(g_trigger_queued);
        app_rtos_log_str(" rx=");
        app_rtos_log_u32(g_trigger_rx);
        app_rtos_log_str(" drop=");
        app_rtos_log_u32(g_trigger_drops);

        app_rtos_log_str(" uart b=");
        app_rtos_log_u32(g_uart_rx_bytes);
        app_rtos_log_str(" drop=");
        app_rtos_log_u32(g_uart_rx_drops);
        app_rtos_log_str(" err=");
        app_rtos_log_u32(g_uart_errors);
        app_rtos_log_str(" btn=");
        app_rtos_log_u32(button_press_count());

        app_rtos_log_str(" | win rd=");
        app_rtos_log_u32(g_window_ready);
        app_rtos_log_str(" ok=");
        app_rtos_log_u32(g_window_ok);
        app_rtos_log_str(" bad=");
        app_rtos_log_u32(g_window_bad);
        app_rtos_log_str(" drop=");
        app_rtos_log_u32(g_window_drop);
        app_rtos_log_str(" exp=");
        app_rtos_log_u32(g_export_done);
        app_rtos_log_str(" ok=");
        app_rtos_log_u32(g_export_ok);
        app_rtos_log_str(" to=");
        app_rtos_log_u32(g_export_timeout);
        app_rtos_log_str(" err=");
        app_rtos_log_u32(g_export_err);
        app_rtos_log_str(" logdrop=");
        app_rtos_log_u32(g_uart_log_drops);
        app_rtos_log_str(" last=");
        app_rtos_log_u32(g_last_win_first);
        app_rtos_log_str("-");
        app_rtos_log_u32(g_last_win_last);

        app_rtos_log_str(" | acq=");
        app_rtos_log_u32(g_acq_loops);
        app_rtos_log_str("(");
        app_rtos_log_u32((uint32_t)uxTaskGetStackHighWaterMark(g_task_acq));
        app_rtos_log_str(") cmd=");
        app_rtos_log_u32(g_cmd_loops);
        app_rtos_log_str("(");
        app_rtos_log_u32((uint32_t)uxTaskGetStackHighWaterMark(g_task_cmd));
        app_rtos_log_str(") win=");
        app_rtos_log_u32(g_window_loops);
        app_rtos_log_str("(");
        app_rtos_log_u32((uint32_t)uxTaskGetStackHighWaterMark(g_task_window));
        app_rtos_log_str(") exp=");
        app_rtos_log_u32(g_export_loops);
        app_rtos_log_str("(");
        app_rtos_log_u32((uint32_t)uxTaskGetStackHighWaterMark(g_task_export));
        app_rtos_log_str(")");

        app_rtos_log_str(" | q smp=");
        app_rtos_log_u32((uint32_t)uxQueueMessagesWaiting(g_q_sample_ts));
        app_rtos_log_u32((uint32_t)uxQueueSpacesAvailable(g_q_sample_ts));
        app_rtos_log_str(" uartq=");
        app_rtos_log_u32((uint32_t)uxQueueMessagesWaiting(g_q_uart_rx));
        app_rtos_log_u32((uint32_t)uxQueueSpacesAvailable(g_q_uart_rx));
        app_rtos_log_str(" free=");
        app_rtos_log_u32((uint32_t)uxQueueMessagesWaiting(g_q_free_slots));
        app_rtos_log_u32((uint32_t)uxQueueSpacesAvailable(g_q_free_slots));
        app_rtos_log_str(" led=");
        app_rtos_log_u32(led);
        app_rtos_log_str("\r\n");

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1000U));
    }
}
