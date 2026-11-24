/**
 * @file    ring_buffer.c
 * @brief   M1 固定容量环形缓存实现（纯 C，无 HAL）。
 */
#include "ring_buffer.h"

static uint32_t is_power_of_two(uint32_t v)
{
    return (v >= 2U) && ((v & (v - 1U)) == 0U);
}

static uint32_t used_count(const ring_buffer_t *ring)
{
    return (ring->produced < ring->capacity) ? ring->produced : ring->capacity;
}

uint32_t ring_buffer_init(ring_buffer_t *ring, event_record_t *storage, uint32_t capacity)
{
    if ((ring == 0) || (storage == 0) || !is_power_of_two(capacity)) {
        return 1U;
    }
    ring->slots = storage;
    ring->capacity = capacity;
    ring->mask = capacity - 1U;
    ring->produced = 0U;
    ring->overwritten = 0U;
    ring->reads = 0U;
    ring->max_used = 0U;
    return 0U;
}

uint32_t ring_buffer_push(ring_buffer_t *ring, const event_record_t *rec)
{
    uint32_t seq;
    uint32_t used;
    uint32_t result = 0U;

    if ((ring == 0) || (rec == 0) || (ring->slots == 0)) {
        return 2U;
    }
    if (ring->produced >= ring->capacity) {
        ring->overwritten++;
        result = 1U;
    }
    seq = ring->produced + 1U;
    ring->slots[(seq - 1U) & ring->mask] = *rec;
    ring->slots[(seq - 1U) & ring->mask].sample_seq = seq;
    ring->produced = seq;

    used = used_count(ring);
    if (used > ring->max_used) {
        ring->max_used = used;
    }
    return result;
}

uint32_t ring_buffer_get_by_seq(ring_buffer_t *ring, uint32_t seq, event_record_t *out)
{
    uint32_t newest;

    if ((ring == 0) || (out == 0) || (ring->slots == 0) || (seq == 0U)) {
        return 0U;
    }
    newest = ring->produced;
    if (seq > newest) {
        return 0U;
    }
    if ((newest - seq) >= ring->capacity) {
        return 0U; /* 已被覆盖 */
    }
    *out = ring->slots[(seq - 1U) & ring->mask];
    ring->reads++;
    return 1U;
}

uint32_t ring_buffer_count(const ring_buffer_t *ring)
{
    return (ring == 0) ? 0U : used_count(ring);
}

uint32_t ring_buffer_capacity(const ring_buffer_t *ring)
{
    return (ring == 0) ? 0U : ring->capacity;
}

uint32_t ring_buffer_produced(const ring_buffer_t *ring)
{
    return (ring == 0) ? 0U : ring->produced;
}

uint32_t ring_buffer_overwritten(const ring_buffer_t *ring)
{
    return (ring == 0) ? 0U : ring->overwritten;
}

uint32_t ring_buffer_reads(const ring_buffer_t *ring)
{
    return (ring == 0) ? 0U : ring->reads;
}

uint32_t ring_buffer_max_used(const ring_buffer_t *ring)
{
    return (ring == 0) ? 0U : ring->max_used;
}

uint32_t ring_buffer_oldest_seq(const ring_buffer_t *ring)
{
    uint32_t newest;
    uint32_t count;

    if (ring == 0) {
        return 0U;
    }
    newest = ring->produced;
    count = used_count(ring);
    if (count == 0U) {
        return 0U;
    }
    return (newest - count) + 1U;
}

uint32_t ring_buffer_newest_seq(const ring_buffer_t *ring)
{
    return (ring == 0) ? 0U : ring->produced;
}
