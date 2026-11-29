/**
 * @file    sensor_source.c
 * @brief   M4-T0A：采样源抽象实现（synthetic 默认；IMU 占位未实现）
 *
 * 设计约束：
 *  - 不改变 M1 合成源输出；
 *  - T0A 不访问任何传感器硬件；
 *  - IMU 选择返回“未实现”，而不是静默回退/伪造数据。
 */
#include "sensor_source.h"

#include "synth_source.h"

static sensor_source_id_t s_active = SENSOR_SOURCE_SYNTHETIC;
static uint32_t s_fill_errors = 0U;

uint32_t sensor_source_init(void)
{
    s_active = SENSOR_SOURCE_SYNTHETIC;
    s_fill_errors = 0U;
    return 0U;
}

uint32_t sensor_source_select(sensor_source_id_t id)
{
    if (id == SENSOR_SOURCE_SYNTHETIC) {
        s_active = id;
        return 0U;
    }
    if (id == SENSOR_SOURCE_LSM6DSV16X) {
        /* T0A：驱动/WHO_AM_I/自检尚未实现，禁止切到真实源。 */
        return 2U;
    }
    return 1U;
}

sensor_source_id_t sensor_source_active(void)
{
    return s_active;
}

uint32_t sensor_source_fill(uint32_t seq, uint64_t ts_us, event_record_t *out)
{
    if (out == 0) {
        s_fill_errors++;
        return 1U;
    }
    if (s_active == SENSOR_SOURCE_SYNTHETIC) {
        synth_source_fill(seq, ts_us, out);
        return 0U;
    }
    s_fill_errors++;
    return 2U;
}

const char *sensor_source_name(sensor_source_id_t id)
{
    switch (id) {
        case SENSOR_SOURCE_SYNTHETIC: return "synthetic";
        case SENSOR_SOURCE_LSM6DSV16X: return "lsm6dsv16x";
        default: return "?";
    }
}
