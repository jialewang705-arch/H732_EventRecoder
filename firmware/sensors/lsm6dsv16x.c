/**
 * @file    lsm6dsv16x.c
 * @brief   M4-T1/T2：LSM6DSV16X HAL I2C 驱动（WHO/复位/240Hz/±4g/±500dps/读样本）
 *
 * 依据 ST lsm6dsv16x_reg.h（2024）：
 *  - CTRL1(0x10) odr_xl[3:0]（低半字节），240 Hz = 0x07；
 *  - CTRL2(0x11) odr_g[3:0]，240 Hz = 0x07；
 *  - CTRL6(0x15) fs_g[3:0]：500 dps = 0x02；
 *  - CTRL8(0x17) fs_xl[1:0]：4 g = 0x01；
 *  - CTRL3(0x12) BDU=bit6、IF_INC=bit2；
 *  - 输出 0x22 起 12 B：gyro X/Y/Z + accel X/Y/Z，小端。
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
    HAL_Delay(20U);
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
        out->ctrl6 = 0U;
        out->ctrl8 = 0U;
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

uint32_t lsm6dsv16x_configure_default(lsm6dsv16x_info_t *out)
{
    uint32_t rc;
    uint8_t who = 0U;
    uint8_t ctrl1 = 0U;
    uint8_t ctrl2 = 0U;
    uint8_t ctrl3 = 0U;
    uint8_t ctrl6 = 0U;
    uint8_t ctrl8 = 0U;
    uint8_t ctrl6_w;
    uint8_t ctrl8_w;

    if (out != 0) {
        out->i2c_rc = 0xFFFFFFFFu;
        out->who = 0U;
        out->ctrl1 = 0U;
        out->ctrl2 = 0U;
        out->ctrl3 = 0U;
        out->ctrl6 = 0U;
        out->ctrl8 = 0U;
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
    if ((rc != 0U) || (who != LSM6DSV16X_WHO_AM_I)) {
        return 2U;
    }

    /* 保留 CTRL6/CTRL8 其它位，只改 FS */
    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL6_C, &ctrl6, 1U, 50U);
    if (rc != 0U) {
        return 3U;
    }
    ctrl6_w = (uint8_t)((ctrl6 & 0xF0U) | LSM6DSV16X_FS_G_500DPS);
    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL6_C, ctrl6_w, 50U);
    if (rc != 0U) {
        return 4U;
    }

    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL8_XL, &ctrl8, 1U, 50U);
    if (rc != 0U) {
        return 5U;
    }
    ctrl8_w = (uint8_t)((ctrl8 & 0xFCU) | LSM6DSV16X_FS_XL_4G);
    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL8_XL, ctrl8_w, 50U);
    if (rc != 0U) {
        return 6U;
    }

    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL1_XL, LSM6DSV16X_ODR_240HZ, 50U);
    if (rc != 0U) {
        return 7U;
    }
    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL2_G, LSM6DSV16X_ODR_240HZ, 50U);
    if (rc != 0U) {
        return 8U;
    }
    HAL_Delay(100U); /* 等 ODR 稳定 + 第一组样本 */

    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL1_XL, &ctrl1, 1U, 50U);
    if (rc != 0U) {
        return 9U;
    }
    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL2_G, &ctrl2, 1U, 50U);
    if (rc != 0U) {
        return 10U;
    }
    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL3_C, &ctrl3, 1U, 50U);
    if (rc != 0U) {
        return 11U;
    }
    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL6_C, &ctrl6, 1U, 50U);
    if (rc != 0U) {
        return 12U;
    }
    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL8_XL, &ctrl8, 1U, 50U);
    if (rc != 0U) {
        return 13U;
    }

    if (out != 0) {
        out->who = who;
        out->ctrl1 = ctrl1;
        out->ctrl2 = ctrl2;
        out->ctrl3 = ctrl3;
        out->ctrl6 = ctrl6;
        out->ctrl8 = ctrl8;
    }

    if ((ctrl1 != LSM6DSV16X_ODR_240HZ) ||
        (ctrl2 != LSM6DSV16X_ODR_240HZ) ||
        ((ctrl3 & (CTRL3_BDU | CTRL3_IF_INC)) != (CTRL3_BDU | CTRL3_IF_INC)) ||
        ((ctrl6 & 0x0FU) != LSM6DSV16X_FS_G_500DPS) ||
        ((ctrl8 & 0x03U) != LSM6DSV16X_FS_XL_4G)) {
        return 14U;
    }

    if (out != 0) {
        out->ok = 1U;
    }
    return 0U;
}

uint32_t lsm6dsv16x_read_raw(lsm6dsv16x_raw_t *raw, uint32_t timeout_ms)
{
    uint8_t b[12];
    uint32_t rc;

    if (raw == 0) {
        return 1U;
    }
    rc = lsm_read_raw(LSM6DSV16X_REG_OUT_GYRO_X_L, b, sizeof(b), timeout_ms);
    if (rc != 0U) {
        return rc;
    }
    raw->gx = (int16_t)((uint16_t)b[0] | ((uint16_t)b[1] << 8));
    raw->gy = (int16_t)((uint16_t)b[2] | ((uint16_t)b[3] << 8));
    raw->gz = (int16_t)((uint16_t)b[4] | ((uint16_t)b[5] << 8));
    raw->ax = (int16_t)((uint16_t)b[6] | ((uint16_t)b[7] << 8));
    raw->ay = (int16_t)((uint16_t)b[8] | ((uint16_t)b[9] << 8));
    raw->az = (int16_t)((uint16_t)b[10] | ((uint16_t)b[11] << 8));
    return 0U;
}

uint32_t lsm6dsv16x_read_units(lsm6dsv16x_raw_t *raw, lsm6dsv16x_units_t *units,
                               uint32_t timeout_ms)
{
    uint32_t rc;

    if ((raw == 0) || (units == 0)) {
        return 1U;
    }
    rc = lsm6dsv16x_read_raw(raw, timeout_ms);
    if (rc != 0U) {
        return rc;
    }
    units->gx_mdps = lsm6dsv16x_raw_to_mdps(raw->gx);
    units->gy_mdps = lsm6dsv16x_raw_to_mdps(raw->gy);
    units->gz_mdps = lsm6dsv16x_raw_to_mdps(raw->gz);
    units->ax_mg = lsm6dsv16x_raw_to_mg(raw->ax);
    units->ay_mg = lsm6dsv16x_raw_to_mg(raw->ay);
    units->az_mg = lsm6dsv16x_raw_to_mg(raw->az);
    return 0U;
}
