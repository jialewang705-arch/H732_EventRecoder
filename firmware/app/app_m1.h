/**
 * @file    app_m1.h
 * @brief   M1 应用层（软件数据源 + 有限事件窗口）公共接口。
 *
 * 设计约束（见 docs/M1_PLAN.md）：
 *  - 本文件与 app_m1.c 为纯 C，不包含 HAL 头文件，便于在主机（MinGW gcc）单测；
 *  - 目标侧 HAL 相关接线放在 app_m1_port_*.c / main.c USER CODE 中（后续任务加入）；
 *  - 事件窗口与协议参数在这里集中定义，避免散落魔法数字。
 */
#ifndef APP_M1_H
#define APP_M1_H

#include <stdint.h>

#include "event_record.h"
#include "ring_buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

/** M1 应用层版本（0x00010002 = 0.1.2）；随里程碑内变更手动递增。 */
#define APP_M1_VERSION 0x00010002u

/** 合成数据源标称采样率（Hz）；实际速率需以时间戳统计为准。 */
#define APP_M1_SYNTH_RATE_HZ 240u

/** 事件窗口：触发前保留时长（ms）。 */
#define APP_M1_PRE_MS 2000u

/** 事件窗口：触发后采集时长（ms）。 */
#define APP_M1_POST_MS 2000u

/** 事件窗口触发前/后的记录数（按标称速率换算）。 */
#define APP_M1_PRE_SAMPLES ((APP_M1_PRE_MS * APP_M1_SYNTH_RATE_HZ) / 1000u)
#define APP_M1_POST_SAMPLES ((APP_M1_POST_MS * APP_M1_SYNTH_RATE_HZ) / 1000u)

/** 环形缓存容量（条）；96 KiB / 24 B = 4096。必须是 2 的幂。 */
#define APP_M1_RING_CAPACITY 4096u

/** 启动时是否运行 T2 的环形缓存自检（T3 起默认关闭，避免污染真实采样）。 */
#define APP_M1_BOOT_RING_SELFTEST 0u

/** 采样源运行统计（供串口周期打印与验收）。 */
typedef struct
{
    uint32_t produced;    /**< 环累计写入条数（= 最新 seq） */
    uint32_t overwritten; /**< 满覆盖次数 */
    uint32_t count;       /**< 环内当前有效条数 */
    uint32_t max_used;    /**< 高水位 */
    uint32_t isr_count;   /**< TIM6 采样中断次数 */
    uint32_t source_rc;   /**< 采样源启动返回码（0=成功） */
} app_m1_src_stats_t;

/** 触发来源（用于日志/协议 flags）。 */
#define APP_M1_TRIG_NONE 0u
#define APP_M1_TRIG_BUTTON 1u
#define APP_M1_TRIG_UART 2u

/** app_m1_poll() 返回的事件标志。 */
#define APP_M1_EVT_WINDOW_READY 0x00000001u

/** 事件窗口摘要（T4 串口打印；T5 改为二进制帧）。 */
typedef struct
{
    uint32_t state;          /**< event_window_state_t */
    uint32_t pre_count;
    uint32_t post_count;
    uint32_t total_count;
    uint32_t seq_first;
    uint32_t seq_last;
    uint64_t trigger_ts_us;
    uint64_t ready_ts_us;
    uint32_t pre_truncated;
    uint32_t post_lost;
    uint32_t trigger_count;
    uint32_t ignored_count;
    uint32_t last_trigger_reason; /**< APP_M1_TRIG_* */
} app_m1_window_info_t;

/**
 * @brief 请求一次窗口触发（按键/UART 等来源；主循环下一次 poll 生效）。
 * @param reason APP_M1_TRIG_*（仅用于记录）
 */
void app_m1_request_trigger(uint32_t reason);

/**
 * @brief 主循环轮询：处理待触发请求并推进窗口状态机。
 * @param now_us 当前时间戳（微秒，主循环传入）
 * @retval 事件标志位（APP_M1_EVT_*）
 */
uint32_t app_m1_poll(uint64_t now_us);

/** @brief 取窗口摘要（READY 时使用）。 */
void app_m1_get_window(app_m1_window_info_t *out);

/** @brief 确认窗口已处理完毕：READY → ARMED，允许下一次触发。 */
void app_m1_ack_window(void);

/**
 * @brief 取窗口记录缓冲（READY 时有效；共 app_m1_get_window()->total_count 条）。
 * @note  返回内部静态缓冲，调用方只读；导出（T5）从这里取 960 条记录。
 */
const event_record_t *app_m1_window_records(void);

/**
 * @brief 启动合成采样源（TIM6 240 Hz → 环缓存）。
 * @retval 0 成功；非 0 失败（与 tim6_sample_start 返回码一致，另含环未初始化=3）
 */
uint32_t app_m1_start_source(void);

/** @brief 读取采样源/环统计（可在主循环任意时刻调用）。 */
void app_m1_get_src_stats(app_m1_src_stats_t *out);

/**
 * @brief M2：在任务上下文生产一条合成样本（取时间戳→synth→ring_push）。
 * @param ts_us 样本时间戳（通常由 TIM6 ISR 捕获后经队列传过来）
 */
void app_m1_produce_sample(uint64_t ts_us);


/** 环形缓存自检结果（T2 板上诊断用；失败字段清零/置 ok=0）。 */
typedef struct
{
    uint32_t capacity;
    uint32_t produced;
    uint32_t overwritten;
    uint32_t count;
    uint32_t max_used;
    uint32_t oldest_seq;
    uint32_t newest_seq;
    uint32_t ok; /**< 1 = 自检全部通过 */
} app_m1_ring_selftest_t;

/**
 * @brief 初始化 M1 应用层（仅初始化软件状态，不配置 HAL 外设）。
 * @note  在 main() 的外设初始化完成之后调用。
 */
void app_m1_init(void);

/**
 * @brief M2：只初始化环形缓存（不创建 M1 的单窗口缓冲；窗口由 RTOS window 任务管理）。
 */
void app_m1_init_streaming(void);

/**
 * @brief M2：取得环形缓存句柄（window 任务用；只读访问约定见 ring_buffer.h）。
 */
ring_buffer_t *app_m1_ring(void);

/** @brief 返回 APP_M1_VERSION，供启动自检与主机测试使用。 */
uint32_t app_m1_version(void);

/**
 * @brief 环形缓存自检：灌入 5000 条递增记录，验证覆盖/按序号读取/统计。
 * @param[out] out 结果（可为 NULL）
 * @retval 1 全部通过；0 有失败（细节在 out->ok/字段里）
 * @note  会写入 5000 条记录（含 904 次覆盖），仅用于 T2 板上诊断；T3 起可关闭。
 */
uint32_t app_m1_ring_selftest(app_m1_ring_selftest_t *out);

#ifdef __cplusplus
}
#endif

#endif /* APP_M1_H */
