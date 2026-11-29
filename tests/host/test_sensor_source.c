/*
 * test_sensor_source.c - M4-T0A host tests: source abstraction stays on synthetic.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "event_record.h"
#include "sensor_source.h"
#include "synth_source.h"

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
    event_record_t a;
    event_record_t b;
    uint32_t rc;

    rc = sensor_source_init();
    CHECK("init rc==0", rc == 0U);
    CHECK("default synthetic", sensor_source_active() == SENSOR_SOURCE_SYNTHETIC);
    CHECK("name synthetic", strcmp(sensor_source_name(SENSOR_SOURCE_SYNTHETIC), "synthetic") == 0);

    rc = sensor_source_select(SENSOR_SOURCE_LSM6DSV16X);
    CHECK("IMU not implemented rc==2", rc == 2U);
    CHECK("still synthetic", sensor_source_active() == SENSOR_SOURCE_SYNTHETIC);

    rc = sensor_source_select((sensor_source_id_t)99);
    CHECK("bad id rc==1", rc == 1U);

    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    CHECK("fill synthetic rc==0", sensor_source_fill(7U, 7000ULL, &a) == 0U);
    synth_source_fill(7U, 7000ULL, &b);
    CHECK("ts same", a.ts_us == b.ts_us);
    CHECK("seq same", a.sample_seq == b.sample_seq);
    CHECK("accel same", (a.ax == b.ax) && (a.ay == b.ay) && (a.az == b.az));
    CHECK("gyro same", (a.gx == b.gx) && (a.gy == b.gy) && (a.gz == b.gz));
    CHECK("null out rejected", sensor_source_fill(8U, 8000ULL, 0) != 0U);

    if (failures != 0) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("SENSOR SOURCE TESTS PASSED\n");
    return 0;
}
