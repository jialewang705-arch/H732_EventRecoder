/**
 * @file    sensor_probe.h
 * @brief   M4-T0B 临时诊断：PB8/PB9 软件 I2C 扫描 + WHO_AM_I 读取（RB 用）
 *
 * 仅用于“模块是否在线/地址/WHO_AM_I”探测；正式驱动在 M4-T1 用 HAL I2C 重写。
 */
#ifndef SENSOR_PROBE_H
#define SENSOR_PROBE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 运行一次 RB（LSM6DSRTR）探测并打印到 USART3；阻塞几 ms。 */
void sensor_probe_run(void);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_PROBE_H */
