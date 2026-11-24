/*
 * test_window.c - M1-T4 host unit tests for the event window state machine.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "event_record.h"
#include "event_window.h"
#include "ring_buffer.h"

static event_record_t g_ring_storage[4096];
static event_record_t g_win_storage[EVENT_WINDOW_TOTAL_SAMPLES];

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

static void push_seq(ring_buffer_t *ring, uint32_t seq)
{
    event_record_t rec;
    memset(&rec, 0, sizeof(rec));
    rec.ts_us = (uint64_t)seq * 1000ULL;
    rec.ax = (int16_t)(seq & 0x7FFFU);
    (void)ring_buffer_push(ring, &rec);
}

int main(void)
{
    ring_buffer_t ring;
    event_window_t win;

    /* ---------- 正常场景：环内已有 1000 条，触发后窗口 = [521, 1480] ---------- */
    CHECK("ring init 4096", ring_buffer_init(&ring, g_ring_storage, 4096U) == 0U);
    CHECK("window init", event_window_init(&win, g_win_storage,
                                           EVENT_WINDOW_PRE_SAMPLES,
                                           EVENT_WINDOW_POST_SAMPLES) == 0U);
    for (uint32_t i = 1U; i <= 1000U; i++) {
        push_seq(&ring, i);
    }
    CHECK("trigger accepted", event_window_trigger(&win, &ring, 1000000ULL) == 1U);
    CHECK("pre_count==480", win.pre_count == 480U);
    CHECK("state==COLLECT_POST", win.state == EVENT_WINDOW_STATE_COLLECT_POST);
    CHECK("seq_first==521", win.seq_first == 521U);
    CHECK("seq_last==1000", win.seq_last == 1000U);
    CHECK("pre_truncated==0", win.pre_truncated == 0U);

    /* 忙时再次触发应被忽略 */
    CHECK("trigger while busy ignored", event_window_trigger(&win, &ring, 1100000ULL) == 0U);
    CHECK("ignored_count==1", win.ignored_count == 1U);

    /* 补 post 480 条后进入 READY */
    for (uint32_t i = 1001U; i <= 1480U; i++) {
        push_seq(&ring, i);
    }
    CHECK("poll becomes READY", event_window_poll(&win, &ring, 3000000ULL) == 1U);
    CHECK("state==READY", win.state == EVENT_WINDOW_STATE_READY);
    CHECK("post_count==480", win.post_count == 480U);
    CHECK("total==960", event_window_count(&win) == 960U);
    CHECK("seq_last==1480", win.seq_last == 1480U);
    CHECK("storage[0].seq==521", g_win_storage[0].sample_seq == 521U);
    CHECK("storage[959].seq==1480", g_win_storage[959].sample_seq == 1480U);
    CHECK("ready_ts==3000000", win.ready_ts_us == 3000000ULL);

    /* ack 后可再次触发 */
    event_window_ack(&win);
    CHECK("ack -> ARMED", win.state == EVENT_WINDOW_STATE_ARMED);

    /* ---------- 早期场景：只有 100 条历史 -> pre 截断 ---------- */
    {
        static event_record_t small_ring_storage[1024];
        ring_buffer_t small_ring;
        event_window_t early;

        CHECK("small ring init", ring_buffer_init(&small_ring, small_ring_storage, 1024U) == 0U);
        CHECK("early window init", event_window_init(&early, g_win_storage,
                                                     EVENT_WINDOW_PRE_SAMPLES,
                                                     EVENT_WINDOW_POST_SAMPLES) == 0U);
        for (uint32_t i = 1U; i <= 100U; i++) {
            push_seq(&small_ring, i);
        }
        CHECK("early trigger accepted", event_window_trigger(&early, &small_ring, 500000ULL) == 1U);
        CHECK("early pre_count==100", early.pre_count == 100U);
        CHECK("early pre_truncated==1", early.pre_truncated == 1U);
        for (uint32_t i = 101U; i <= 580U; i++) {
            push_seq(&small_ring, i);
        }
        CHECK("early poll READY", event_window_poll(&early, &small_ring, 2500000ULL) == 1U);
        CHECK("early total==580", event_window_count(&early) == 580U);
        CHECK("early first==1", early.seq_first == 1U);
        CHECK("early last==580", early.seq_last == 580U);
    }

    if (failures != 0) {
        fprintf(stderr, "WINDOW TESTS FAILED (%d)\n", failures);
        return 1;
    }
    printf("WINDOW TESTS PASSED\n");
    return 0;
}
