/*
 * test_lsm6dsv16x_units.c - M4-T2 host tests for raw -> mg/mdps conversion.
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
    CHECK("accel 0", lsm6dsv16x_raw_to_mg(0) == 0);
    CHECK("accel +10000 -> 1220 mg", lsm6dsv16x_raw_to_mg(10000) == 1220);
    CHECK("accel -10000 -> -1220 mg", lsm6dsv16x_raw_to_mg(-10000) == -1220);
    CHECK("accel +8192 -> 999 mg", lsm6dsv16x_raw_to_mg(8192) == 999);
    CHECK("gyro 0", lsm6dsv16x_raw_to_mdps(0) == 0);
    CHECK("gyro +1000 -> 17500 mdps", lsm6dsv16x_raw_to_mdps(1000) == 17500);
    CHECK("gyro -1000 -> -17500 mdps", lsm6dsv16x_raw_to_mdps(-1000) == -17500);
    CHECK("gyro +32767 -> 573422 mdps", lsm6dsv16x_raw_to_mdps(32767) == 573422);

    if (failures != 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("LSM6DSV16X UNIT TESTS PASSED\n");
    return 0;
}
