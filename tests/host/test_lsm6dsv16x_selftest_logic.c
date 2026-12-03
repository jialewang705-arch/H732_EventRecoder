/*
 * test_lsm6dsv16x_selftest_logic.c - M4-T3 host tests for ST limits.
 */
#include <stdint.h>
#include <stdio.h>

#include "lsm6dsv16x.h"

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

int main(void)
{
    CHECK("xl 49 fail", lsm6dsv16x_st_xl_in_range(49) == 0U);
    CHECK("xl 50 pass", lsm6dsv16x_st_xl_in_range(50) == 1U);
    CHECK("xl 1700 pass", lsm6dsv16x_st_xl_in_range(1700) == 1U);
    CHECK("xl 1701 fail", lsm6dsv16x_st_xl_in_range(1701) == 0U);
    CHECK("xl negative fail", lsm6dsv16x_st_xl_in_range(-100) == 0U);

    CHECK("g 149999 fail", lsm6dsv16x_st_g_in_range(149999) == 0U);
    CHECK("g 150000 pass", lsm6dsv16x_st_g_in_range(150000) == 1U);
    CHECK("g 700000 pass", lsm6dsv16x_st_g_in_range(700000) == 1U);
    CHECK("g 700001 fail", lsm6dsv16x_st_g_in_range(700001) == 0U);

    if (failures != 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("LSM6DSV16X SELFTEST LOGIC TESTS PASSED\n");
    return 0;
}
