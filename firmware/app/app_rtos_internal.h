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
#include "event_record.h"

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
#define APP_Q_FREE_SLOT_DEPTH  2U

/* ---- 窗口缓冲槽位 ---- */
#define APP_WINDOW_SLOTS       2U

/* ---- 消息类型（T2/T3/T4 会扩展） ---- */
typedef struct
{
    uint8_t reason; /* 预留：按键/UART 等触发来源 */
} app_trigger_msg_t;

typedef struct
{
    uint8_t slot; /* 窗口缓冲槽位（0..APP_WINDOW_SLOTS-1） */
    uint8_t reason;
    uint8_t pre_truncated;
    uint8_t post_lost;
    uint32_t count;
    uint32_t seq_first;
    uint32_t seq_last;
    const event_record_t *records; /* 槽位内 960 条记录（槽位占用期间有效） */
} app_export_msg_t;

/* ---- 队列句柄（app_rtos.c 创建） ---- */
extern QueueHandle_t g_q_trigger;
extern QueueHandle_t g_q_uart_rx;
extern QueueHandle_t g_q_export;
extern QueueHandle_t g_q_sample_ts; /* TIM6 ISR -> acq task 的时间戳队列 */
extern QueueHandle_t g_q_free_slots; /* window 槽位空闲令牌（T4） */
extern SemaphoreHandle_t g_uart_tx_done;  /* UART 异步发送完成（T5） */
extern SemaphoreHandle_t g_uart_tx_mutex; /* UART 发送互斥：health 日志 vs 帧导出 */

/* ---- 统计（T2 起） ---- */
extern volatile uint32_t g_acq_ts_drops;    /* ISR 入队失败（队列满）计数 */
extern volatile uint32_t g_trigger_queued;  /* cmd 任务成功投入 trigger 队列 */
extern volatile uint32_t g_trigger_rx;      /* window 任务消费的触发数 */
extern volatile uint32_t g_trigger_drops;   /* trigger 队列满丢弃 */
extern volatile uint32_t g_uart_rx_bytes;   /* USART3 RX 中断收到的字节数 */
extern volatile uint32_t g_uart_rx_drops;   /* uart_rx 队列满丢弃 */
extern volatile uint32_t g_uart_errors;     /* USART3 ORE 等错误 */
extern volatile uint32_t g_window_ready;    /* window 任务产出的 READY 窗口数 */
extern volatile uint32_t g_window_ok;       /* export 校验通过（960 条/seq 连续） */
extern volatile uint32_t g_window_bad;      /* export 校验失败 */
extern volatile uint32_t g_window_drop;     /* 无空闲槽位/入队失败丢弃的触发 */
extern volatile uint32_t g_export_done;     /* export 任务处理完的窗口数 */
extern volatile uint32_t g_export_ok;       /* 帧发送完成（UART/TCP 成功） */
extern volatile uint32_t g_export_net_ok;   /* TCP 发送成功 */
extern volatile uint32_t g_export_net_err;  /* TCP 发送失败/超时 */
extern volatile uint32_t g_export_timeout;  /* 发送等待超时/互斥获取失败 */
extern volatile uint32_t g_export_err;      /* 组帧/启动发送失败 */
extern volatile uint32_t g_uart_log_drops;  /* 健康日志因等不到发送锁被丢弃 */
extern volatile uint32_t g_last_win_first;  /* 最近一次窗口首 seq */
extern volatile uint32_t g_last_win_last;   /* 最近一次窗口末 seq */

/* ---- 队列高水位（T6，任务上下文采样） ---- */
extern volatile uint32_t g_q_sample_max;
extern volatile uint32_t g_q_trigger_max;
extern volatile uint32_t g_q_uart_max;
extern volatile uint32_t g_q_export_max;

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
