/**
 * @file    task_health.c
 * @brief   M2-T1：健康监测任务（每秒打印 heap/栈水位/队列/任务存活计数）。
 *
 * 只有健康任务写串口（避免多个任务争用 UART）；T6 会扩展 CPU 占用/看门狗等。
 */
#include "app_rtos_internal.h"

#include "main.h"

void task_health(void *arg)
{
    TickType_t last_wake;
    uint32_t led = 0U;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;) {
        led ^= 1U;
        HAL_GPIO_WritePin(LD1_GREEN_GPIO_Port, LD1_GREEN_Pin,
                          (led != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        app_rtos_log_str("HEALTH t=");
        app_rtos_log_u32((uint32_t)xTaskGetTickCount());
        app_rtos_log_str(" hal=");
        app_rtos_log_u32((uint32_t)HAL_GetTick());
        app_rtos_log_str(" heap=");
        app_rtos_log_u32((uint32_t)xPortGetFreeHeapSize());
        app_rtos_log_str(" min=");
        app_rtos_log_u32((uint32_t)xPortGetMinimumEverFreeHeapSize());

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

        app_rtos_log_str(" | q trig=");
        app_rtos_log_u32((uint32_t)uxQueueMessagesWaiting(g_q_trigger));
        app_rtos_log_u32((uint32_t)uxQueueSpacesAvailable(g_q_trigger));
        app_rtos_log_str(" uart=");
        app_rtos_log_u32((uint32_t)uxQueueMessagesWaiting(g_q_uart_rx));
        app_rtos_log_u32((uint32_t)uxQueueSpacesAvailable(g_q_uart_rx));
        app_rtos_log_str(" exp=");
        app_rtos_log_u32((uint32_t)uxQueueMessagesWaiting(g_q_export));
        app_rtos_log_u32((uint32_t)uxQueueSpacesAvailable(g_q_export));
        app_rtos_log_str(" led=");
        app_rtos_log_u32(led);
        app_rtos_log_str("\r\n");

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1000U));
    }
}
