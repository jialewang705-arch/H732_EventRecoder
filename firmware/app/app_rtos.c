/**
 * @file    app_rtos.c
 * @brief   M2-T1：FreeRTOS 任务/队列骨架的创建与启动。
 */
#include "app_rtos.h"
#include "app_rtos_internal.h"

#include <string.h>

#include "main.h"
#include "app_m1.h"
#include "app_uart.h"
#include "button.h"
#include "tim6_sample.h"

extern UART_HandleTypeDef huart3;

QueueHandle_t g_q_trigger = NULL;
QueueHandle_t g_q_uart_rx = NULL;
QueueHandle_t g_q_export = NULL;
QueueHandle_t g_q_sample_ts = NULL;

volatile uint32_t g_acq_ts_drops = 0U;
volatile uint32_t g_trigger_queued = 0U;
volatile uint32_t g_trigger_rx = 0U;
volatile uint32_t g_trigger_drops = 0U;
volatile uint32_t g_uart_rx_bytes = 0U;
volatile uint32_t g_uart_rx_drops = 0U;
volatile uint32_t g_uart_errors = 0U;

static void app_button_isr_hook(void);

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
    g_q_sample_ts = xQueueCreate(APP_Q_SAMPLE_DEPTH, sizeof(uint64_t));
    if ((g_q_trigger == NULL) || (g_q_uart_rx == NULL) ||
        (g_q_export == NULL) || (g_q_sample_ts == NULL)) {
        rtos_fatal("queue");
    }

    /* M1 的环/窗口静态缓冲在 RTOS 下也要初始化（T2 起由 acq 任务生产样本） */
    app_m1_init();

    create_task(task_acq, "acq", APP_TASK_ACQ_STACK, APP_TASK_ACQ_PRIO, &g_task_acq);
    create_task(task_cmd, "cmd", APP_TASK_CMD_STACK, APP_TASK_CMD_PRIO, &g_task_cmd);
    create_task(task_window, "win", APP_TASK_WINDOW_STACK, APP_TASK_WINDOW_PRIO, &g_task_window);
    create_task(task_export, "exp", APP_TASK_EXPORT_STACK, APP_TASK_EXPORT_PRIO, &g_task_export);
    create_task(task_health, "hlth", APP_TASK_HEALTH_STACK, APP_TASK_HEALTH_PRIO, &g_task_health);

    /* T3：按键 EXTI 钩子 -> 通知 cmd 任务；按键仍走 B1 高有效配置 */
    button_init();
    button_set_irq_hook(app_button_isr_hook);
}

/* 按键 EXTI 钩子：只通知 cmd 任务（去抖/触发在任务里做） */
static void app_button_isr_hook(void)
{
    BaseType_t woken = pdFALSE;

    vTaskNotifyGiveFromISR(g_task_cmd, &woken);
    portYIELD_FROM_ISR(woken);
}

/* TIM6 ISR 回调：只把时间戳送入队列并让更高优先级任务就绪（ISR 保持极短） */
static void app_rtos_sample_isr(uint64_t ts_us)
{
    BaseType_t woken = pdFALSE;

    if (xQueueSendFromISR(g_q_sample_ts, &ts_us, &woken) != pdPASS) {
        g_acq_ts_drops++;
    }
    portYIELD_FROM_ISR(woken);
}

void app_rtos_start(void)
{
    uint32_t rc = tim6_sample_start(app_rtos_sample_isr);
    if (rc != 0U) {
        app_rtos_log_str("RTOS INIT FAIL: tim6_sample_start rc=");
        app_rtos_log_u32(rc);
        app_rtos_log_str("\r\n");
        for (;;) { }
    }

    app_uart_rx_init();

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
