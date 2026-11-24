/**
 * @file    test_timebase.c
 * @brief   M1-T1 主机单测：时间戳合成/回绕逻辑（纯 C，无 HAL）。
 */
#include <stdio.h>
#include <stdint.h>
#include "timebase_math.h"

static int failures = 0;

static void check_u64(const char *name, uint64_t got, uint64_t want)
{
    if (got != want) {
        fprintf(stderr, "FAIL %s: got=0x%016llX want=0x%016llX\n",
                name, (unsigned long long)got, (unsigned long long)want);
        failures++;
    } else {
        printf("ok   %s = 0x%016llX\n", name, (unsigned long long)got);
    }
}

int main(void)
{
    /* 基本组合 */
    check_u64("compose(0,0)", timebase_compose(0u, 0u), 0ULL);
    check_u64("compose(0,0xFFFFFFFE)", timebase_compose(0u, 0xFFFFFFFEu), 0xFFFFFFFEULL);
    check_u64("compose(1,5)", timebase_compose(1u, 5u), (1ULL << 32) | 5ULL);

    /* 回绕竞争：hi 未变化 -> 用第一次采样 */
    check_u64("resolve-same-hi",
              timebase_resolve(7u, 0xFFFFFFF0u, 7u, 0xFFFFFFF0u),
              (7ULL << 32) | 0xFFFFFFF0ULL);

    /* 回绕竞争：读到 hi 变化，重读的 CNT 很小 -> 用第二次采样，时间戳单调 */
    check_u64("resolve-wrap",
              timebase_resolve(0u, 0xFFFFFFF0u, 1u, 0x00000010u),
              (1ULL << 32) | 0x10ULL);

    /* 模拟跨回绕的连续时间戳单调递增（1 MHz，回绕前后各若干点） */
    {
        uint64_t prev = 0ULL;
        int mono = 1;
        uint32_t hi = 0u;
        uint32_t cnt = 0xFFFFFFF8u; /* 回绕前 8 µs */
        for (int i = 0; i < 32; i++) {
            uint64_t now = timebase_compose(hi, cnt);
            if (i > 0 && now <= prev) {
                mono = 0;
            }
            prev = now;
            if (cnt == 0xFFFFFFFFu) {
                hi++;
                cnt = 0u;
            } else {
                cnt++;
            }
        }
        if (!mono) {
            fprintf(stderr, "FAIL monotonic across wrap\n");
            failures++;
        } else {
            printf("ok   monotonic across wrap (32 samples)\n");
        }
    }

    if (failures != 0) {
        fprintf(stderr, "TIME BASE TESTS FAILED (%d)\n", failures);
        return 1;
    }
    printf("TIME BASE TESTS PASSED\n");
    return 0;
}
