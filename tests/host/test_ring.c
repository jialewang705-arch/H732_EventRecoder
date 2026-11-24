/*
 * test_ring.c - M1-T2 host unit tests for the fixed-capacity ring buffer.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "event_record.h"
#include "ring_buffer.h"

static int failures = 0;

#define CHECK(name, cond)                                        \
    do {                                                         \
        if (!(cond)) {                                           \
            fprintf(stderr, "FAIL %s\n", name);                  \
            failures++;                                          \
        } else {                                                 \
            printf("ok   %s\n", name);                           \
        }                                                        \
    } while (0)

static void make_rec(event_record_t *r, uint32_t seq)
{
    memset(r, 0, sizeof(*r));
    r->ts_us = (uint64_t)seq * 1000ULL;
    r->ax = (int16_t)(seq & 0x7FFFU);
    r->gz = (int16_t)((seq * 13U) & 0x7FFFU);
}

int main(void)
{
    static event_record_t storage[8];
    ring_buffer_t ring;
    event_record_t rec;
    event_record_t out;
    uint32_t i;

    /* 1) 参数校验 */
    CHECK("init rejects capacity 0", ring_buffer_init(&ring, storage, 0U) != 0U);
    CHECK("init rejects capacity 3", ring_buffer_init(&ring, storage, 3U) != 0U);
    CHECK("init accepts capacity 8", ring_buffer_init(&ring, storage, 8U) == 0U);
    CHECK("size of event_record_t == 24", sizeof(event_record_t) == 24U);

    /* 2) 空环读取 */
    CHECK("empty: count==0", ring_buffer_count(&ring) == 0U);
    CHECK("empty: oldest==0", ring_buffer_oldest_seq(&ring) == 0U);
    CHECK("empty: get(1) fails", ring_buffer_get_by_seq(&ring, 1U, &out) == 0U);

    /* 3) 未满：顺序读取 */
    for (i = 1U; i <= 5U; i++) {
        make_rec(&rec, i);
        CHECK("push not overwrite", ring_buffer_push(&ring, &rec) == 0U);
    }
    CHECK("count==5", ring_buffer_count(&ring) == 5U);
    CHECK("produced==5", ring_buffer_produced(&ring) == 5U);
    CHECK("overwritten==0", ring_buffer_overwritten(&ring) == 0U);
    CHECK("max_used==5", ring_buffer_max_used(&ring) == 5U);
    CHECK("oldest==1", ring_buffer_oldest_seq(&ring) == 1U);
    CHECK("newest==5", ring_buffer_newest_seq(&ring) == 5U);
    CHECK("get(1) ok", ring_buffer_get_by_seq(&ring, 1U, &out) == 1U);
    CHECK("get(1) seq", out.sample_seq == 1U);
    CHECK("get(1) ts", out.ts_us == 1000ULL);
    CHECK("get(6) fails (future)", ring_buffer_get_by_seq(&ring, 6U, &out) == 0U);
    CHECK("get(0) fails", ring_buffer_get_by_seq(&ring, 0U, &out) == 0U);

    /* 4) 填满：第 9 次 push 开始覆盖最旧 */
    for (i = 6U; i <= 8U; i++) {
        make_rec(&rec, i);
        CHECK("push to full not overwrite yet", ring_buffer_push(&ring, &rec) == 0U);
    }
    CHECK("full: count==8", ring_buffer_count(&ring) == 8U);
    CHECK("full: max_used==8", ring_buffer_max_used(&ring) == 8U);
    make_rec(&rec, 9U);
    CHECK("9th push overwrites", ring_buffer_push(&ring, &rec) == 1U);
    CHECK("after overwrite: overwritten==1", ring_buffer_overwritten(&ring) == 1U);
    CHECK("after overwrite: count==8", ring_buffer_count(&ring) == 8U);
    CHECK("after overwrite: oldest==2", ring_buffer_oldest_seq(&ring) == 2U);
    CHECK("after overwrite: get(1) fails", ring_buffer_get_by_seq(&ring, 1U, &out) == 0U);
    CHECK("after overwrite: get(2) ok", ring_buffer_get_by_seq(&ring, 2U, &out) == 1U);
    CHECK("after overwrite: get(9) ok", ring_buffer_get_by_seq(&ring, 9U, &out) == 1U);
    CHECK("after overwrite: get(9) ts", out.ts_us == 9000ULL);

    /* 5) 大量覆盖：produced/overwritten/oldest 关系一致 */
    for (i = 10U; i <= 108U; i++) {
        make_rec(&rec, i);
        if (i > 9U) {
            CHECK("continues overwriting", ring_buffer_push(&ring, &rec) == 1U);
        }
    }
    CHECK("after 108: produced==108", ring_buffer_produced(&ring) == 108U);
    CHECK("after 108: overwritten==100", ring_buffer_overwritten(&ring) == 100U);
    CHECK("after 108: oldest==101", ring_buffer_oldest_seq(&ring) == 101U);
    CHECK("after 108: get(100) fails", ring_buffer_get_by_seq(&ring, 100U, &out) == 0U);
    CHECK("after 108: get(101) ok", ring_buffer_get_by_seq(&ring, 101U, &out) == 1U);
    CHECK("after 108: get(108) ok", ring_buffer_get_by_seq(&ring, 108U, &out) == 1U);
    CHECK("after 108: get(108) ax", out.ax == (int16_t)(108 & 0x7FFFU));

    /* 6) 读计数（消费者统计） */
    CHECK("reads counted", ring_buffer_reads(&ring) > 0U);

    if (failures != 0) {
        fprintf(stderr, "RING TESTS FAILED (%d)\n", failures);
        return 1;
    }
    printf("RING TESTS PASSED\n");
    return 0;
}
