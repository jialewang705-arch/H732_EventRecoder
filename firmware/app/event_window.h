/**
 * @file    event_window.h
 * @brief   M1 事件窗口状态机（纯 C，无 HAL）：捕获“触发前 N 条 + 触发后 M 条”。
 *
 * 状态：ARMED → COLLECT_POST → READY →（ack）→ ARMED
 *  - 触发瞬间从环形缓存按序号拷贝 pre 样本（最多 pre_samples 条；早期不足则置 pre_truncated）；
 *  - 之后每次 poll 从环里按序号追补 post 样本，凑满 post_samples 后进入 READY；
 *  - 窗口缓冲由调用者提供（目标上 960 条 = 23 KiB），导出与协议在 T5 处理。
 *
 * 并发约定：只在主循环调用；环形缓存由 TIM6 ISR 单生产者写入。
 * 读取期间环不会覆盖正在拷贝的序号（容量 4096 >> pre+post=960，且拷贝在 µs 级完成）。
 */
#ifndef EVENT_WINDOW_H
#define EVENT_WINDOW_H

#include <stdint.h>

#include "event_record.h"
#include "ring_buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EVENT_WINDOW_PRE_SAMPLES 480u  /* 2 s @ 240 Hz */
#define EVENT_WINDOW_POST_SAMPLES 480u /* 2 s @ 240 Hz */
#define EVENT_WINDOW_TOTAL_SAMPLES (EVENT_WINDOW_PRE_SAMPLES + EVENT_WINDOW_POST_SAMPLES)

typedef enum
{
    EVENT_WINDOW_STATE_ARMED = 0,
    EVENT_WINDOW_STATE_COLLECT_POST = 1,
    EVENT_WINDOW_STATE_READY = 2
} event_window_state_t;

typedef struct
{
    event_window_state_t state;
    event_record_t *storage; /* 大小 >= pre_samples + post_samples */
    uint32_t pre_samples;
    uint32_t post_samples;
    uint32_t pre_count;     /* 实际拷到的 pre 条数 */
    uint32_t post_count;    /* 实际追到的 post 条数 */
    uint32_t seq_first;     /* 窗口第一条记录的 sample_seq */
    uint32_t seq_last;      /* 窗口最后一条记录的 sample_seq */
    uint64_t trigger_ts_us;
    uint64_t ready_ts_us;
    uint32_t pre_truncated; /* 1 = 触发时环内不足 pre 条 */
    uint32_t post_lost;     /* 追 post 时因覆盖读不到的条数（正常应为 0） */
    uint32_t trigger_count; /* 成功触发次数 */
    uint32_t ignored_count; /* 非 ARMED 状态被忽略的触发请求数 */
} event_window_t;

/** @brief 初始化。返回 0 成功；1 参数非法。 */
uint32_t event_window_init(event_window_t *window, event_record_t *storage,
                           uint32_t pre_samples, uint32_t post_samples);

/**
 * @brief 触发一次捕获。
 * @retval 1 接受；0 忽略（当前不在 ARMED 状态）
 */
uint32_t event_window_trigger(event_window_t *window, ring_buffer_t *ring, uint64_t now_us);

/**
 * @brief 推进状态机（主循环调用）。
 * @retval 1 本次调用使窗口进入 READY；0 其他
 */
uint32_t event_window_poll(event_window_t *window, ring_buffer_t *ring, uint64_t now_us);

/** @brief 导出完成后的确认：READY → ARMED，允许下一次触发。 */
void event_window_ack(event_window_t *window);

/** @brief 当前窗口内已收集的记录数（pre_count + post_count）。 */
uint32_t event_window_count(const event_window_t *window);

#ifdef __cplusplus
}
#endif

#endif /* EVENT_WINDOW_H */
