/**
 * @file    sensor_source.h
 * @brief   M4-T0A：采样源抽象（synthetic 默认；真实 IMU 由后续 T1 接入）
 *
 * 目标：把“样本从哪来”从 app_m1 的合成实现里解耦，保持 M1/M2/M3 现有窗口/帧路径不变。
 * T0A 只实现 synthetic 源；IMU660RC/LSM6DSV16X 的真实实现留到 M4-T1。
 *
 * 当前行为必须与 M1 一致：active=SYNTHETIC 时 fill 的结果与 synth_source_fill 完全相同。
 */
#ifndef SENSOR_SOURCE_H
#define SENSOR_SOURCE_H

#include <stdint.h>

#include "event_record.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    SENSOR_SOURCE_SYNTHETIC = 0, /* TIM6 240 Hz 合成源；M1/M2 回归用 */
    SENSOR_SOURCE_LSM6DSV16X = 1 /* IMU660RC/LSM6DSV16XTR；M4-T1 实现 */
} sensor_source_id_t;

/**
 * @brief 初始化采样源（当前只支持 synthetic；幂等）。
 * @retval 0 成功
 */
uint32_t sensor_source_init(void);

/**
 * @brief 选择采样源。
 * @retval 0 成功；2 该源尚未实现（T0A 的 IMU）；其他 非 0 失败
 * @note  真实 IMU 只有在 WHO_AM_I/自检通过后才允许切；T0A 始终保留 synthetic。
 */
uint32_t sensor_source_select(sensor_source_id_t id);

/** @brief 当前采样源。 */
sensor_source_id_t sensor_source_active(void);

/**
 * @brief 生成一条样本（T0A：仅 synthetic）。
 * @param seq 样本序号（与 ring 的 produced+1 对齐）
 * @param ts_us 采样时间戳（µm）
 * @param[out] out 样本
 * @retval 0 成功；非 0 不支持/参数错误
 */
uint32_t sensor_source_fill(uint32_t seq, uint64_t ts_us, event_record_t *out);

/** @brief 源名称（日志/health 用）。 */
const char *sensor_source_name(sensor_source_id_t id);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_SOURCE_H */
