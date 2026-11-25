/**
 * @file    app_rtos.c
 * @brief   M2-T0：FreeRTOS 接入的最小可运行版本。
 *
 * 目标（T0 验收）：
 *  - FreeRTOS V10.3.1 + GCC/ARM_CM4F port 在 AC6 下编译/链接通过；
 *  - HAL 时基已切换到 TIM7（见 bsp/hal_timebase_tim7.c），SysTick 归 RTOS；
 *  - 一个最小任务周期性翻转 LD1 并打印 tick/HAL tick/heap/栈水位，证明调度器在跑。
 *
 * T1 起再逐步创建采集/命令/窗口/导出/健康任务，并把 M1 数据通路迁移进来。
 */
#include "app_rtos.h"

#include <string.h>

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

extern UART_HandleTypeDef huart3;

#define T0_TASK_STACK_WORDS 256U
#define T0_TASK_PRIORITY    3U
#define T0_PERIOD_MS        1000U

static void t0_log_str(const char *s)
{
    (void)HAL_UART_Transmit(&huart3, (const uint8_t *)s, (uint16_t)strlen(s), 100U);
}

static void t0_log_u32(uint32_t v)
{
    char buf[11];
    uint32_t pos = sizeof(buf) - 1U;
    buf[pos] = '\0';
    do {
        buf[--pos] = (char)('0' + (v % 10U));
        v /= 10U;
    } while (v != 0U);
    t0_log_str(&buf[pos]);
}

static void t0_task(void *arg)
{
    TickType_t last_wake;
    uint32_t led = 0U;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;) {
        led ^= 1U;
        HAL_GPIO_WritePin(LD1_GREEN_GPIO_Port, LD1_GREEN_Pin,
                          (led != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        t0_log_str("RTOS t0 tick=");
        t0_log_u32((uint32_t)xTaskGetTickCount());
        t0_log_str(" hal=");
        t0_log_u32((uint32_t)HAL_GetTick());
        t0_log_str(" heap=");
        t0_log_u32((uint32_t)xPortGetFreeHeapSize());
        t0_log_str(" min=");
        t0_log_u32((uint32_t)xPortGetMinimumEverFreeHeapSize());
        t0_log_str(" hwm=");
        t0_log_u32((uint32_t)uxTaskGetStackHighWaterMark(NULL));
        t0_log_str(" led=");
        t0_log_u32(led);
        t0_log_str("\r\n");

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(T0_PERIOD_MS));
    }
}

void app_rtos_init(void)
{
    BaseType_t rc;

    rc = xTaskCreate(t0_task, "t0", T0_TASK_STACK_WORDS, NULL,
                     T0_TASK_PRIORITY, NULL);
    if (rc != pdPASS) {
        t0_log_str("RTOS INIT FAIL: xTaskCreate\r\n");
        for (;;) { }
    }
}

void app_rtos_start(void)
{
    vTaskStartScheduler();
    /* 只有堆不足等异常才会返回 */
    for (;;) { }
}

/* ---- FreeRTOS 钩子（configCHECK_FOR_STACK_OVERFLOW=2） ---- */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    for (;;) { }
}

void vApplicationMallocFailedHook(void)
{
    for (;;) { }
}
