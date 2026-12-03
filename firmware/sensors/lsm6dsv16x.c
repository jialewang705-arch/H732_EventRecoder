/**
 * @file    lsm6dsv16x.c
 * @brief   M4-T1：LSM6DSV16X 正式 HAL I2C 基础驱动（WHO/复位/寄存器读写）
 *
 * 注意：
 *  - 地址为 7-bit 0x6A（SA0=GND），HAL 需要 8-bit 写地址 0xD4；
 *  - T1 只做基础访问；ODR/FS 的位定义在 T2 按数据手册冻结后再写；
 *  - 自检/DRDY/FIFO 在 T3/T4。
 */
#include "lsm6dsv16x.h"

#include "i2c1.h"

#define LSM6DSV16X_ADDR8 ((uint16_t)(LSM6DSV16X_I2C_ADDR7 << 1))

#define CTRL3_SW_RESET   0x01U
#define CTRL3_BDU        0x40U
#define CTRL3_IF_INC     0x04U

static uint32_t lsm_write_raw(uint8_t reg, uint8_t val, uint32_t timeout_ms)
{
    HAL_StatusTypeDef st = HAL_I2C_Mem_Write(i2c1_handle(), LSM6DSV16X_ADDR8, reg,
                                             I2C_MEMADD_SIZE_8BIT, &val, 1U,
                                             timeout_ms);
    return (st == HAL_OK) ? 0U : (uint32_t)(st + 1U);
}

static uint32_t lsm_read_raw(uint8_t reg, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    HAL_StatusTypeDef st = HAL_I2C_Mem_Read(i2c1_handle(), LSM6DSV16X_ADDR8, reg,
                                            I2C_MEMADD_SIZE_8BIT, buf, len,
                                            timeout_ms);
    return (st == HAL_OK) ? 0U : (uint32_t)(st + 1U);
}

uint32_t lsm6dsv16x_read_reg(uint8_t reg, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if ((buf == 0) || (len == 0U)) {
        return 1U;
    }
    return lsm_read_raw(reg, buf, len, timeout_ms);
}

uint32_t lsm6dsv16x_write_reg(uint8_t reg, uint8_t val, uint32_t timeout_ms)
{
    return lsm_write_raw(reg, val, timeout_ms);
}

uint32_t lsm6dsv16x_reset(uint32_t timeout_ms)
{
    uint32_t rc;

    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL3_C, CTRL3_SW_RESET, timeout_ms);
    if (rc != 0U) {
        return rc;
    }
    HAL_Delay(20U); /* 数据手册要求复位后等待；T1 先用 20 ms 保守值 */
    return 0U;
}

uint32_t lsm6dsv16x_probe(lsm6dsv16x_info_t *out)
{
    uint32_t rc;
    uint8_t who = 0U;
    uint8_t ctrl3 = 0U;
    uint8_t ctrl1 = 0U;
    uint8_t ctrl2 = 0U;

    if (out != 0) {
        out->i2c_rc = 0xFFFFFFFFu;
        out->who = 0U;
        out->ctrl1 = 0U;
        out->ctrl2 = 0U;
        out->ctrl3 = 0U;
        out->ok = 0U;
    }

    rc = i2c1_init();
    if (out != 0) {
        out->i2c_rc = rc;
    }
    if (rc != 0U) {
        return rc;
    }

    rc = lsm_read_raw(LSM6DSV16X_REG_WHO_AM_I, &who, 1U, 50U);
    if (out != 0) {
        out->who = who;
    }
    if ((rc != 0U) || (who != LSM6DSV16X_WHO_AM_I)) {
        return 2U;
    }

    rc = lsm6dsv16x_reset(50U);
    if (rc != 0U) {
        return 3U;
    }

    /* 复位后重新读 WHO，并设置 BDU + IF_INC（T1 基础配置） */
    rc = lsm_read_raw(LSM6DSV16X_REG_WHO_AM_I, &who, 1U, 50U);
    if ((rc != 0U) || (who != LSM6DSV16X_WHO_AM_I)) {
        return 4U;
    }
    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL3_C, (uint8_t)(CTRL3_BDU | CTRL3_IF_INC), 50U);
    if (rc != 0U) {
        return 5U;
    }
    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL3_C, &ctrl3, 1U, 50U);
    if ((rc != 0U) || ((ctrl3 & (CTRL3_BDU | CTRL3_IF_INC)) != (CTRL3_BDU | CTRL3_IF_INC))) {
        return 6U;
    }
    (void)lsm_read_raw(LSM6DSV16X_REG_CTRL1_XL, &ctrl1, 1U, 50U);
    (void)lsm_read_raw(LSM6DSV16X_REG_CTRL2_G, &ctrl2, 1U, 50U);

    if (out != 0) {
        out->who = who;
        out->ctrl1 = ctrl1;
        out->ctrl2 = ctrl2;
        out->ctrl3 = ctrl3;
        out->ok = 1U;
    }
    return 0U;
}
