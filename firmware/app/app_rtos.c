/**
 * @file    app_rtos.c
 * @brief   M2-T1：FreeRTOS 任务/队列骨架的创建与启动。
 */
#include "app_rtos.h"
#include "app_rtos_internal.h"
#include "m4_drdy.h"

#include <string.h>

#include "main.h"
#include "app_m1.h"
#include "app_uart.h"
#include "button.h"
#include "net_task.h"
#include "tim6_sample.h"

extern UART_HandleTypeDef huart3;

QueueHandle_t g_q_trigger = NULL;
QueueHandle_t g_q_uart_rx = NULL;
QueueHandle_t g_q_export = NULL;
QueueHandle_t g_q_sample_ts = NULL;
QueueHandle_t g_q_free_slots = NULL;

volatile uint32_t g_acq_ts_drops = 0U;
volatile uint32_t g_trigger_queued = 0U;
volatile uint32_t g_trigger_rx = 0U;
volatile uint32_t g_trigger_drops = 0U;
volatile uint32_t g_uart_rx_bytes = 0U;
volatile uint32_t g_uart_rx_drops = 0U;
volatile uint32_t g_uart_errors = 0U;
volatile uint32_t g_window_ready = 0U;
volatile uint32_t g_window_ok = 0U;
volatile uint32_t g_window_bad = 0U;
volatile uint32_t g_window_drop = 0U;
volatile uint32_t g_export_done = 0U;
volatile uint32_t g_export_ok = 0U;
volatile uint32_t g_export_net_ok = 0U;
volatile uint32_t g_export_net_err = 0U;
volatile uint32_t g_export_timeout = 0U;
volatile uint32_t g_export_err = 0U;
volatile uint32_t g_uart_log_drops = 0U;
volatile uint32_t g_last_win_first = 0U;
volatile uint32_t g_last_win_last = 0U;

volatile uint32_t g_q_sample_max = 0U;
volatile uint32_t g_q_trigger_max = 0U;
volatile uint32_t g_q_uart_max = 0U;
volatile uint32_t g_q_export_max = 0U;

/* ---- T6：runtime stats 时基（DWT CYCCNT） ---- */
void rtos_run_time_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    /* Cortex-M7 DWT 默认锁定；不先写 LAR，CTRL/CYCCNT 的写可能被忽略，
     * 导致 CYCCNT 一直为 0、cpu 显示 100%（ISSUE-0007 的统计伪影来源）。 */
    DWT->LAR = 0xC5ACCE55U;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t rtos_run_time_get(void)
{
    return DWT->CYCCNT;
}

SemaphoreHandle_t g_uart_tx_done = NULL;
SemaphoreHandle_t g_uart_tx_mutex = NULL;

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

/* ---- 共享日志（health 任务用；内部通过 app_uart_log 串行化 UART 发送） ---- */
void app_rtos_log_str(const char *s)
{
    app_uart_log((const uint8_t *)s, (uint16_t)strlen(s));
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
    g_q_free_slots = xQueueCreate(APP_Q_FREE_SLOT_DEPTH, sizeof(uint8_t));
    if ((g_q_trigger == NULL) || (g_q_uart_rx == NULL) ||
        (g_q_export == NULL) || (g_q_sample_ts == NULL) || (g_q_free_slots == NULL)) {
        rtos_fatal("queue");
    }

    g_uart_tx_done = xSemaphoreCreateBinary();
    g_uart_tx_mutex = xSemaphoreCreateMutex();
    if ((g_uart_tx_done == NULL) || (g_uart_tx_mutex == NULL)) {
        rtos_fatal("uart sem/mutex");
    }

    /* 两个窗口槽位先全部空闲 */
    {
        uint8_t slot;
        for (slot = 0U; slot < APP_WINDOW_SLOTS; slot++) {
            (void)xQueueSend(g_q_free_slots, &slot, 0);
        }
    }

    /* M1 的环在 RTOS 下也要初始化；窗口缓冲由 window 任务自己管理（双缓冲） */
    app_m1_init_streaming();

    /* M3-T1a：启动 lwIP + netif（ETH/PHY 的 MSP 与收包由 net/ethernetif.c 负责） */
    {
        net_status_t net;

        net_init();
        net_get_status(&net);
        app_rtos_log_str("NET init rc=");
        app_rtos_log_u32(net.init_rc);
        app_rtos_log_str(" ip=");
        app_rtos_log_u32(net.ip[0]);
        app_rtos_log_str(".");
        app_rtos_log_u32(net.ip[1]);
        app_rtos_log_str(".");
        app_rtos_log_u32(net.ip[2]);
        app_rtos_log_str(".");
        app_rtos_log_u32(net.ip[3]);
        app_rtos_log_str(" link=");
        app_rtos_log_u32(net.link_up);
        app_rtos_log_str("\r\n");
    }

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
    UBaseType_t n;

    /* M4-T6：真实源发布时，停止合成样本进入 ring（真实样本由 drdy 任务写入） */
    if (m4_drdy_publishing() != 0U) {
        return;
    }

    if (xQueueSendFromISR(g_q_sample_ts, &ts_us, &woken) != pdPASS) {
        g_acq_ts_drops++;
    } else {
        n = uxQueueMessagesWaitingFromISR(g_q_sample_ts);
        if ((uint32_t)n > g_q_sample_max) {
            g_q_sample_max = (uint32_t)n;
        }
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

    rc = m4_drdy_init();
    if (rc != 0U) {
        app_rtos_log_str("RTOS INIT FAIL: m4_drdy_init rc=");
        app_rtos_log_u32(rc);
        app_rtos_log_str("\r\n");
        for (;;) { }
    }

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
