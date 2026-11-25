/**
 * @file    app_rtos_internal.h
 * @brief   M2 任务/队列的内部共享定义（不对外暴露）。
 *
 * T1 只搭骨架：任务创建、队列/通知、健康打印；T2 起把 M1 数据通路接进来。
 */
#ifndef APP_RTOS_INTERNAL_H
#define APP_RTOS_INTERNAL_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* ---- 任务配置（word 为 4 B；优先级数值越大越高） ---- */
#define APP_TASK_ACQ_STACK     512U
#define APP_TASK_CMD_STACK     384U
#define APP_TASK_WINDOW_STACK  512U
#define APP_TASK_EXPORT_STACK  512U
#define APP_TASK_HEALTH_STACK  384U

#define APP_TASK_ACQ_PRIO      6U
#define APP_TASK_CMD_PRIO      5U
#define APP_TASK_WINDOW_PRIO   4U
#define APP_TASK_EXPORT_PRIO   3U
#define APP_TASK_HEALTH_PRIO   1U

/* ---- 队列深度 ---- */
#define APP_Q_TRIGGER_DEPTH    4U
#define APP_Q_UART_RX_DEPTH    32U
#define APP_Q_EXPORT_DEPTH     2U
#define APP_Q_SAMPLE_DEPTH     16U

/* ---- 消息类型（T2/T3/T4 会扩展） ---- */
typedef struct
{
    uint8_t reason; /* 预留：按键/UART 等触发来源 */
} app_trigger_msg_t;

typedef struct
{
    uint8_t slot; /* 窗口缓冲槽位（双缓冲），T4 使用 */
} app_export_msg_t;

/* ---- 队列句柄（app_rtos.c 创建） ---- */
extern QueueHandle_t g_q_trigger;
extern QueueHandle_t g_q_uart_rx;
extern QueueHandle_t g_q_export;
extern QueueHandle_t g_q_sample_ts; /* TIM6 ISR -> acq task 的时间戳队列 */

/* ---- 统计（T2 起） ---- */
extern volatile uint32_t g_acq_ts_drops;    /* ISR 入队失败（队列满）计数 */
extern volatile uint32_t g_trigger_queued;  /* cmd 任务成功投入 trigger 队列 */
extern volatile uint32_t g_trigger_rx;      /* window 任务消费的触发数 */
extern volatile uint32_t g_trigger_drops;   /* trigger 队列满丢弃 */
extern volatile uint32_t g_uart_rx_bytes;   /* USART3 RX 中断收到的字节数 */
extern volatile uint32_t g_uart_rx_drops;   /* uart_rx 队列满丢弃 */
extern volatile uint32_t g_uart_errors;     /* USART3 ORE 等错误 */

/* ---- 任务句柄（用于栈高水位查询） ---- */
extern TaskHandle_t g_task_acq;
extern TaskHandle_t g_task_cmd;
extern TaskHandle_t g_task_window;
extern TaskHandle_t g_task_export;
extern TaskHandle_t g_task_health;

/* ---- 任务存活计数（健康任务打印，证明调度在跑） ---- */
extern volatile uint32_t g_acq_loops;
extern volatile uint32_t g_cmd_loops;
extern volatile uint32_t g_window_loops;
extern volatile uint32_t g_export_loops;

/* ---- 任务入口 ---- */
void task_acq(void *arg);
void task_cmd(void *arg);
void task_window(void *arg);
void task_export(void *arg);
void task_health(void *arg);

/* ---- 共享的 UART 日志（只有健康任务调用，避免串口竞争） ---- */
void app_rtos_log_str(const char *s);
void app_rtos_log_u32(uint32_t v);
void app_rtos_log_u64(uint64_t v);

#endif /* APP_RTOS_INTERNAL_H */
