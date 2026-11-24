/**
 * @file    event_window.c
 * @brief   M1 事件窗口状态机实现（纯 C，无 HAL）。
 */
#include "event_window.h"

uint32_t event_window_init(event_window_t *window, event_record_t *storage,
                           uint32_t pre_samples, uint32_t post_samples)
{
    if ((window == 0) || (storage == 0) || (pre_samples == 0U) || (post_samples == 0U)) {
        return 1U;
    }
    window->state = EVENT_WINDOW_STATE_ARMED;
    window->storage = storage;
    window->pre_samples = pre_samples;
    window->post_samples = post_samples;
    window->pre_count = 0U;
    window->post_count = 0U;
    window->seq_first = 0U;
    window->seq_last = 0U;
    window->trigger_ts_us = 0ULL;
    window->ready_ts_us = 0ULL;
    window->pre_truncated = 0U;
    window->post_lost = 0U;
    window->trigger_count = 0U;
    window->ignored_count = 0U;
    return 0U;
}

uint32_t event_window_trigger(event_window_t *window, ring_buffer_t *ring, uint64_t now_us)
{
    uint32_t newest;
    uint32_t oldest;
    uint32_t want_start;
    uint32_t start;
    uint32_t seq;
    uint32_t idx = 0U;
    event_record_t rec;

    if ((window == 0) || (ring == 0)) {
        return 0U;
    }
    if (window->state != EVENT_WINDOW_STATE_ARMED) {
        window->ignored_count++;
        return 0U;
    }

    window->trigger_count++;
    window->trigger_ts_us = now_us;
    window->pre_count = 0U;
    window->post_count = 0U;
    window->pre_truncated = 0U;
    window->post_lost = 0U;
    window->seq_first = 0U;
    window->seq_last = 0U;
    window->ready_ts_us = 0ULL;

    newest = ring_buffer_produced(ring);
    if (newest == 0U) {
        /* 还没有任何样本：pre 为空、只等 post */
        window->pre_truncated = 1U;
        window->state = EVENT_WINDOW_STATE_COLLECT_POST;
        return 1U;
    }

    oldest = ring_buffer_oldest_seq(ring);
    want_start = (newest > window->pre_samples) ? (newest - window->pre_samples + 1U) : 1U;
    if (newest < window->pre_samples) {
        window->pre_truncated = 1U; /* 开机不足 2 s：pre 历史本来就不够 */
    }
    if ((oldest != 0U) && (want_start < oldest)) {
        window->pre_truncated = 1U;
        start = oldest;
    } else {
        start = want_start;
    }

    for (seq = start; seq <= newest; seq++) {
        if (ring_buffer_get_by_seq(ring, seq, &rec) != 1U) {
            window->pre_truncated = 1U;
            continue;
        }
        window->storage[idx] = rec;
        if (idx == 0U) {
            window->seq_first = rec.sample_seq;
        }
        idx++;
    }
    window->pre_count = idx;
    if (idx == 0U) {
        window->pre_truncated = 1U;
    }
    window->seq_last = newest;
    window->state = EVENT_WINDOW_STATE_COLLECT_POST;
    return 1U;
}

uint32_t event_window_poll(event_window_t *window, ring_buffer_t *ring, uint64_t now_us)
{
    uint32_t newest;
    uint32_t next_seq;
    event_record_t rec;

    if ((window == 0) || (ring == 0)) {
        return 0U;
    }
    if (window->state != EVENT_WINDOW_STATE_COLLECT_POST) {
        return 0U;
    }

    newest = ring_buffer_produced(ring);
    while ((window->post_count < window->post_samples) && (window->seq_last < newest)) {
        next_seq = window->seq_last + 1U;
        if (ring_buffer_get_by_seq(ring, next_seq, &rec) != 1U) {
            /* 正常不应发生（容量远大于窗口）；记录下来继续追 */
            window->post_lost++;
            window->seq_last = next_seq;
            continue;
        }
        window->storage[window->pre_count + window->post_count] = rec;
        window->post_count++;
        window->seq_last = next_seq;
    }

    if (window->post_count >= window->post_samples) {
        window->state = EVENT_WINDOW_STATE_READY;
        window->ready_ts_us = now_us;
        return 1U;
    }
    return 0U;
}

void event_window_ack(event_window_t *window)
{
    if (window == 0) {
        return;
    }
    if (window->state == EVENT_WINDOW_STATE_READY) {
        window->state = EVENT_WINDOW_STATE_ARMED;
    }
}

uint32_t event_window_count(const event_window_t *window)
{
    if (window == 0) {
        return 0U;
    }
    return window->pre_count + window->post_count;
}
