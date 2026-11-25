/**
 * @file    app_rtos.c
 * @brief   M2-T1：FreeRTOS 任务/队列骨架的创建与启动。
 */
#include "app_rtos.h"
#include "app_rtos_internal.h"

#include <string.h>

#include "main.h"

extern UART_HandleTypeDef huart3;

QueueHandle_t g_q_trigger = NULL;
QueueHandle_t g_q_uart_rx = NULL;
QueueHandle_t g_q_export = NULL;

TaskHandle_t g_task_acq = NULL;
TaskHandle_t g_task_cmd = NULL;
TaskHandle_t g_task_window = NULL;
TaskHandle_t g_task_export = NULL;
TaskHandle_t g_task_health = NULL;

volatile uint32_t g_acq_loops = 0U;
volatile uint32_t g_cmd_loops = 0U;
volatile uint32_t g_window_loops = 0U;
volatile uint32_t g_export_loops = 0U;

/* ---- 共享日志（只有健康任务/初始化错误路径调用） ---- */
void app_rtos_log_str(const char *s)
{
    (void)HAL_UART_Transmit(&huart3, (const uint8_t *)s, (uint16_t)strlen(s), 100U);
}

void app_rtos_log_u32(uint32_t v)
{
    char buf[11];
    uint32_t pos = sizeof(buf) - 1U;
    buf[pos] = '\0';
    do {
        buf[--pos] = (char)('0' + (v % 10U));
        v /= 10U;
    } while (v != 0U);
    app_rtos_log_str(&buf[pos]);
}

void app_rtos_log_u64(uint64_t v)
{
    char buf[21];
    uint32_t pos = sizeof(buf) - 1U;
    buf[pos] = '\0';
    do {
        buf[--pos] = (char)('0' + (uint32_t)(v % 10U));
        v /= 10U;
    } while (v != 0U);
    app_rtos_log_str(&buf[pos]);
}

static void rtos_fatal(const char *what)
{
    app_rtos_log_str("RTOS INIT FAIL: ");
    app_rtos_log_str(what);
    app_rtos_log_str("\r\n");
    for (;;) { }
}

static void create_task(TaskFunction_t fn, const char *name, uint16_t stack_words,
                        UBaseType_t prio, TaskHandle_t *out)
{
    BaseType_t rc = xTaskCreate(fn, name, stack_words, NULL, prio, out);
    if (rc != pdPASS) {
        rtos_fatal(name);
    }
}

void app_rtos_init(void)
{
    g_q_trigger = xQueueCreate(APP_Q_TRIGGER_DEPTH, sizeof(app_trigger_msg_t));
    g_q_uart_rx = xQueueCreate(APP_Q_UART_RX_DEPTH, sizeof(uint8_t));
    g_q_export = xQueueCreate(APP_Q_EXPORT_DEPTH, sizeof(app_export_msg_t));
    if ((g_q_trigger == NULL) || (g_q_uart_rx == NULL) || (g_q_export == NULL)) {
        rtos_fatal("queue");
    }

    create_task(task_acq, "acq", APP_TASK_ACQ_STACK, APP_TASK_ACQ_PRIO, &g_task_acq);
    create_task(task_cmd, "cmd", APP_TASK_CMD_STACK, APP_TASK_CMD_PRIO, &g_task_cmd);
    create_task(task_window, "win", APP_TASK_WINDOW_STACK, APP_TASK_WINDOW_PRIO, &g_task_window);
    create_task(task_export, "exp", APP_TASK_EXPORT_STACK, APP_TASK_EXPORT_PRIO, &g_task_export);
    create_task(task_health, "hlth", APP_TASK_HEALTH_STACK, APP_TASK_HEALTH_PRIO, &g_task_health);
}

void app_rtos_start(void)
{
    vTaskStartScheduler();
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
