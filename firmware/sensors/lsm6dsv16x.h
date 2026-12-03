/**
 * @file    lsm6dsv16x.h
 * @brief   M4-T1：LSM6DSV16X（IMU660RC）正式 HAL I2C 驱动骨架
 *
 * 范围（T1）：I2C1 初始化、WHO_AM_I、软复位、基础寄存器读写；
 * 不包含：ODR/量程最终冻结、自检、DRDY、FIFO、真实源切换（T2–T4）。
 */
#ifndef LSM6DSV16X_H
#define LSM6DSV16X_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LSM6DSV16X_I2C_ADDR7   0x6AU
#define LSM6DSV16X_WHO_AM_I    0x70U

#define LSM6DSV16X_REG_WHO_AM_I 0x0FU
#define LSM6DSV16X_REG_CTRL1_XL 0x10U
#define LSM6DSV16X_REG_CTRL2_G  0x11U
#define LSM6DSV16X_REG_CTRL3_C  0x12U

typedef struct
{
    uint32_t i2c_rc;   /**< 0 = I2C1 init OK */
    uint8_t  who;      /**< WHO_AM_I 读回 */
    uint8_t  ctrl1;    /**< CTRL1_XL 读回 */
    uint8_t  ctrl2;    /**< CTRL2_G 读回 */
    uint8_t  ctrl3;    /**< CTRL3_C 读回 */
    uint8_t  ok;       /**< 1 = WHO 匹配且寄存器读写通过 */
} lsm6dsv16x_info_t;

/** @brief T1：初始化 I2C1，读 WHO，复位，配置 BDU/IF_INC，回读。 */
uint32_t lsm6dsv16x_probe(lsm6dsv16x_info_t *out);

/** @brief 读寄存器（HAL I2C 阻塞）。 */
uint32_t lsm6dsv16x_read_reg(uint8_t reg, uint8_t *buf, uint16_t len, uint32_t timeout_ms);

/** @brief 写一个寄存器。 */
uint32_t lsm6dsv16x_write_reg(uint8_t reg, uint8_t val, uint32_t timeout_ms);

/** @brief 软复位（CTRL3_C.SW_RESET）。 */
uint32_t lsm6dsv16x_reset(uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* LSM6DSV16X_H */
