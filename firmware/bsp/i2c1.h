/**
 * @file    i2c1.h
 * @brief   M4-T1：I2C1（PB8=SCL / PB9=SDA）HAL 初始化，供 LSM6DSV16X 驱动使用
 *
 * 引脚/连接（实测 T0B-RC 通过）：
 *   RC SCL/SPC -> PB8 / CN7-2
 *   RC SDA/SDI -> PB9 / CN7-4
 *   RC CS      -> 3V3
 *   RC SA0     -> GND（地址 0x6A）
 */
#ifndef I2C1_H
#define I2C1_H

#include <stdint.h>

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

extern I2C_HandleTypeDef hi2c1;

/**
 * @brief 初始化 I2C1（100 kHz 起步；T2 再评估 400 kHz）。
 * @retval 0 成功；非 0 HAL 失败
 */
uint32_t i2c1_init(void);

/** @brief 当前 I2C1 句柄。 */
I2C_HandleTypeDef *i2c1_handle(void);

#ifdef __cplusplus
}
#endif

#endif /* I2C1_H */
