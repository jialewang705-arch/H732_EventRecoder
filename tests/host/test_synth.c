/*
 * test_synth.c - M1-T3 host tests: deterministic synthetic source + TIM6 divider math.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "event_record.h"
#include "synth_source.h"
#include "tim6_sample.h"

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

static void check_sample(uint32_t seq, uint64_t ts)
{
    event_record_t r;
    memset(&r, 0, sizeof(r));
    synth_source_fill(seq, ts, &r);
    if ((r.sample_seq != seq) || (r.ts_us != ts) ||
        (r.ax != (int16_t)(seq & 0x7FFFU)) ||
        (r.ay != (int16_t)((seq * 31U) & 0x7FFFU)) ||
        (r.az != (int16_t)((seq * 47U) & 0x7FFFU)) ||
        (r.gx != (int16_t)((seq * 61U) & 0x7FFFU)) ||
        (r.gy != (int16_t)((seq * 73U) & 0x7FFFU)) ||
        (r.gz != (int16_t)((seq * 89U) & 0x7FFFU))) {
        fprintf(stderr, "FAIL synth pattern at seq=%lu\n", (unsigned long)seq);
        failures++;
    } else {
        printf("ok   synth pattern seq=%lu\n", (unsigned long)seq);
    }
}

int main(void)
{
    uint32_t psc = 0U;
    uint32_t arr = 0U;
    uint32_t rc;
    double actual_rate;

    /* 合成样本：确定性 + 时间戳透传 */
    check_sample(1U, 1000ULL);
    check_sample(2U, 2000ULL);
    check_sample(240U, 240000ULL);
    check_sample(4097U, 4097000ULL);
    check_sample(32768U, 32768000ULL);

    /* TIM6 分频：96 MHz 定时器时钟、240 Hz */
    rc = tim6_sample_calc(96000000U, 240U, &psc, &arr);
    CHECK("tim6 calc rc==0", rc == 0U);
    CHECK("tim6 psc==95", psc == 95U);
    CHECK("tim6 arr==4166", arr == 4166U);
    actual_rate = 1000000.0 / (double)(arr + 1U);
    CHECK("tim6 actual rate within 1%", (actual_rate > 237.6) && (actual_rate < 242.4));
    printf("     tim6 psc=%lu arr=%lu actual_rate=%.2f Hz\n",
           (unsigned long)psc, (unsigned long)arr, actual_rate);

    /* 非法参数 */
    CHECK("tim6 calc rejects low clock", tim6_sample_calc(500000U, 240U, &psc, &arr) != 0U);
    CHECK("tim6 calc rejects rate 0", tim6_sample_calc(96000000U, 0U, &psc, &arr) != 0U);
    CHECK("tim6 calc rejects null", tim6_sample_calc(96000000U, 240U, 0, &arr) != 0U);

    if (failures != 0) {
        fprintf(stderr, "SYNTH TESTS FAILED (%d)\n", failures);
        return 1;
    }
    printf("SYNTH TESTS PASSED\n");
    return 0;
}
