/**
 * @file    app_m1.c
 * @brief   M1 应用层：合成采样源 → 环形缓存（T3）；窗口状态机在 T4 加入。
 *
 * 纯 C（除 tim6_sample 的启动调用外不依赖 HAL），可在主机单测；
 * TIM6 的 ISR 只做“取时间戳 → 生成样本 → ring_push”，保持中断短小。
 */
#include "app_m1.h"
#include "event_record.h"
#include "ring_buffer.h"
#include "synth_source.h"
#include "tim6_sample.h"

/* 96 KiB 环形缓存存储：目标上位于 .bss（AXI SRAM）；主机测试不会使用这个静态区。 */
static event_record_t s_ring_storage[APP_M1_RING_CAPACITY];
static ring_buffer_t s_ring;
static uint32_t s_ring_ready = 0U;
static uint32_t s_source_rc = 0xFFFFFFFFu;

/* 采样中断上下文：生成样本并压入环缓存（不打印、不阻塞）。 */
static void app_m1_on_sample(uint64_t ts_us)
{
    event_record_t rec;
    uint32_t next_seq;

    next_seq = ring_buffer_produced(&s_ring) + 1U;
    synth_source_fill(next_seq, ts_us, &rec);
    (void)ring_buffer_push(&s_ring, &rec);
}

static void fill_test_record(event_record_t *rec, uint32_t seq)
{
    rec->ts_us = (uint64_t)seq * 1000ULL; /* 每 1 ms 一条，便于人工核对 */
    rec->sample_seq = 0U;                 /* 由环赋值 */
    rec->ax = (int16_t)(seq & 0x7FFFU);
    rec->ay = (int16_t)((seq * 3U) & 0x7FFFU);
    rec->az = (int16_t)((seq * 5U) & 0x7FFFU);
    rec->gx = (int16_t)((seq * 7U) & 0x7FFFU);
    rec->gy = (int16_t)((seq * 11U) & 0x7FFFU);
    rec->gz = (int16_t)((seq * 13U) & 0x7FFFU);
}

void app_m1_init(void)
{
    s_ring_ready = (ring_buffer_init(&s_ring, s_ring_storage, APP_M1_RING_CAPACITY) == 0U) ? 1U : 0U;
}

void app_m1_poll(void)
{
    /* T4 起：按键/串口触发判定、窗口状态机推进、导出。 */
}

uint32_t app_m1_version(void)
{
    return APP_M1_VERSION;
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
    const uint32_t expected_overwritten = pushes - APP_M1_RING_CAPACITY; /* 904 */
    const uint32_t expected_oldest = expected_overwritten + 1U;          /* 905 */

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

    /* 1) 统计 */
    if (ring_buffer_produced(&s_ring) != pushes) { ok = 0U; }
    if (ring_buffer_overwritten(&s_ring) != expected_overwritten) { ok = 0U; }
    if (ring_buffer_count(&s_ring) != APP_M1_RING_CAPACITY) { ok = 0U; }
    if (ring_buffer_max_used(&s_ring) != APP_M1_RING_CAPACITY) { ok = 0U; }
    if (ring_buffer_oldest_seq(&s_ring) != expected_oldest) { ok = 0U; }
    if (ring_buffer_newest_seq(&s_ring) != pushes) { ok = 0U; }

    /* 2) 被覆盖的序号读不到，仍在环内的序号能读到且内容正确 */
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
