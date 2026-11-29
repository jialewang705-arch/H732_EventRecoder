/**
 * @file    app_m1.c
 * @brief   M1 应用层：合成采样源 → 环形缓存 → 事件窗口（T4）。
 *
 * 纯 C（除 tim6_sample 启动调用外不依赖 HAL），可在主机单测；
 * TIM6 的 ISR 只做“取时间戳 → 生成样本 → ring_push”，保持中断短小。
 * 窗口状态机只在主循环推进；触发请求（按键/UART）先置待处理标志，下一次 poll 生效。
 */
#include "app_m1.h"
#include "event_record.h"
#include "event_window.h"
#include "ring_buffer.h"
#include "sensor_source.h"
#include "tim6_sample.h"

/* 96 KiB 环形缓存存储：目标上位于 .bss（AXI SRAM）。 */
static event_record_t s_ring_storage[APP_M1_RING_CAPACITY];
static ring_buffer_t s_ring;
static uint32_t s_ring_ready = 0U;
static uint32_t s_source_rc = 0xFFFFFFFFu;

/* 事件窗口缓冲：960 条 × 24 B = 23,040 B。 */
static event_record_t s_window_storage[EVENT_WINDOW_TOTAL_SAMPLES];
static event_window_t s_window;

/* 触发请求（主循环上下文消费；ISR 不直接调用） */
static volatile uint8_t s_trigger_pending = 0U;
static volatile uint8_t s_trigger_reason = APP_M1_TRIG_NONE;
static uint32_t s_last_trigger_reason = APP_M1_TRIG_NONE;

/* 采样中断上下文：生成样本并压入环缓存（不打印、不阻塞）。 */
static void app_m1_on_sample(uint64_t ts_us)
{
    app_m1_produce_sample(ts_us);
}

void app_m1_produce_sample(uint64_t ts_us)
{
    event_record_t rec;
    uint32_t next_seq;

    next_seq = ring_buffer_produced(&s_ring) + 1U;
    if (sensor_source_fill(next_seq, ts_us, &rec) != 0U) {
        return;
    }
    (void)ring_buffer_push(&s_ring, &rec);
}

static void fill_test_record(event_record_t *rec, uint32_t seq)
{
    rec->ts_us = (uint64_t)seq * 1000ULL;
    rec->sample_seq = 0U;
    rec->ax = (int16_t)(seq & 0x7FFFU);
    rec->ay = (int16_t)((seq * 3U) & 0x7FFFU);
    rec->az = (int16_t)((seq * 5U) & 0x7FFFU);
    rec->gx = (int16_t)((seq * 7U) & 0x7FFFU);
    rec->gy = (int16_t)((seq * 11U) & 0x7FFFU);
    rec->gz = (int16_t)((seq * 13U) & 0x7FFFU);
}

void app_m1_init(void)
{
    (void)sensor_source_init();
    s_ring_ready = (ring_buffer_init(&s_ring, s_ring_storage, APP_M1_RING_CAPACITY) == 0U) ? 1U : 0U;
    (void)event_window_init(&s_window, s_window_storage,
                            EVENT_WINDOW_PRE_SAMPLES, EVENT_WINDOW_POST_SAMPLES);
    s_trigger_pending = 0U;
    s_trigger_reason = APP_M1_TRIG_NONE;
    s_last_trigger_reason = APP_M1_TRIG_NONE;
}

void app_m1_init_streaming(void)
{
    (void)sensor_source_init();
    s_ring_ready = (ring_buffer_init(&s_ring, s_ring_storage, APP_M1_RING_CAPACITY) == 0U) ? 1U : 0U;
    s_trigger_pending = 0U;
    s_trigger_reason = APP_M1_TRIG_NONE;
    s_last_trigger_reason = APP_M1_TRIG_NONE;
}

ring_buffer_t *app_m1_ring(void)
{
    return &s_ring;
}

uint32_t app_m1_version(void)
{
    return APP_M1_VERSION;
}

void app_m1_request_trigger(uint32_t reason)
{
    /* 只保留最后一个待处理请求；窗口忙时的忽略由 event_window 统计 */
    s_trigger_reason = (uint8_t)reason;
    s_trigger_pending = 1U;
}

uint32_t app_m1_poll(uint64_t now_us)
{
    uint32_t flags = 0U;

    if (s_trigger_pending != 0U) {
        uint32_t reason = s_trigger_reason;
        s_trigger_pending = 0U;
        if (event_window_trigger(&s_window, &s_ring, now_us) != 0U) {
            s_last_trigger_reason = reason;
        }
    }

    if (event_window_poll(&s_window, &s_ring, now_us) != 0U) {
        flags |= APP_M1_EVT_WINDOW_READY;
    }
    return flags;
}

void app_m1_get_window(app_m1_window_info_t *out)
{
    if (out == 0) {
        return;
    }
    out->state = (uint32_t)s_window.state;
    out->pre_count = s_window.pre_count;
    out->post_count = s_window.post_count;
    out->total_count = event_window_count(&s_window);
    out->seq_first = s_window.seq_first;
    out->seq_last = s_window.seq_last;
    out->trigger_ts_us = s_window.trigger_ts_us;
    out->ready_ts_us = s_window.ready_ts_us;
    out->pre_truncated = s_window.pre_truncated;
    out->post_lost = s_window.post_lost;
    out->trigger_count = s_window.trigger_count;
    out->ignored_count = s_window.ignored_count;
    out->last_trigger_reason = s_last_trigger_reason;
}

void app_m1_ack_window(void)
{
    event_window_ack(&s_window);
}

const event_record_t *app_m1_window_records(void)
{
    return s_window_storage;
}

uint32_t app_m1_start_source(void)
{
    if (s_ring_ready == 0U) {
        s_source_rc = 3U;
        return s_source_rc;
    }
    s_source_rc = tim6_sample_start(app_m1_on_sample);
    return s_source_rc;
}

void app_m1_get_src_stats(app_m1_src_stats_t *out)
{
    if (out == 0) {
        return;
    }
    out->produced = ring_buffer_produced(&s_ring);
    out->overwritten = ring_buffer_overwritten(&s_ring);
    out->count = ring_buffer_count(&s_ring);
    out->max_used = ring_buffer_max_used(&s_ring);
    out->isr_count = tim6_sample_isr_count();
    out->source_rc = s_source_rc;
}

uint32_t app_m1_ring_selftest(app_m1_ring_selftest_t *out)
{
    static const app_m1_ring_selftest_t k_zero = {0U};
    event_record_t rec;
    event_record_t readback;
    uint32_t i;
    uint32_t ok = 1U;
    const uint32_t pushes = 5000U;
    const uint32_t expected_overwritten = pushes - APP_M1_RING_CAPACITY;
    const uint32_t expected_oldest = expected_overwritten + 1U;

    if (out != 0) {
        *out = k_zero;
    }
    if (s_ring_ready == 0U) {
        return 0U;
    }

    for (i = 1U; i <= pushes; i++) {
        fill_test_record(&rec, i);
        (void)ring_buffer_push(&s_ring, &rec);
    }

    if (ring_buffer_produced(&s_ring) != pushes) { ok = 0U; }
    if (ring_buffer_overwritten(&s_ring) != expected_overwritten) { ok = 0U; }
    if (ring_buffer_count(&s_ring) != APP_M1_RING_CAPACITY) { ok = 0U; }
    if (ring_buffer_max_used(&s_ring) != APP_M1_RING_CAPACITY) { ok = 0U; }
    if (ring_buffer_oldest_seq(&s_ring) != expected_oldest) { ok = 0U; }
    if (ring_buffer_newest_seq(&s_ring) != pushes) { ok = 0U; }

    if (ring_buffer_get_by_seq(&s_ring, expected_oldest - 1U, &readback) != 0U) { ok = 0U; }
    if (ring_buffer_get_by_seq(&s_ring, expected_oldest, &readback) != 1U) {
        ok = 0U;
    } else if ((readback.sample_seq != expected_oldest) ||
               (readback.ts_us != (uint64_t)expected_oldest * 1000ULL)) {
        ok = 0U;
    }
    if (ring_buffer_get_by_seq(&s_ring, pushes, &readback) != 1U) {
        ok = 0U;
    } else if ((readback.sample_seq != pushes) ||
               (readback.ts_us != (uint64_t)pushes * 1000ULL)) {
        ok = 0U;
    }

    if (out != 0) {
        out->capacity = ring_buffer_capacity(&s_ring);
        out->produced = ring_buffer_produced(&s_ring);
        out->overwritten = ring_buffer_overwritten(&s_ring);
        out->count = ring_buffer_count(&s_ring);
        out->max_used = ring_buffer_max_used(&s_ring);
        out->oldest_seq = ring_buffer_oldest_seq(&s_ring);
        out->newest_seq = ring_buffer_newest_seq(&s_ring);
        out->ok = ok;
    }
    return ok;
}
