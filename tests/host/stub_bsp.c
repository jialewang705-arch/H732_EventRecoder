/*
 * stub_bsp.c - host-side stubs for HAL-dependent BSP functions used by app_m1.c.
 *
 * Only for building app_m1.c under MinGW; the real implementations live in
 * firmware/bsp/tim6_sample.c and are exercised on target.
 */
#include <stdint.h>

#include "tim6_sample.h"

uint32_t tim6_sample_start(tim6_sample_cb_t cb)
{
    (void)cb;
    return 0U;
}

void tim6_sample_stop(void)
{
}

uint32_t tim6_sample_isr_count(void)
{
    return 0U;
}

uint32_t tim6_sample_timer_clock_hz(void)
{
    return 96000000U;
}

uint32_t tim6_sample_arr_value(void)
{
    return 4166U;
}

uint32_t tim6_sample_psc_value(void)
{
    return 95U;
}
