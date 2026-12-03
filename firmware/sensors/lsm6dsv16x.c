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

#define CTRL10_ST_XL_POS 0x01U
#define CTRL10_ST_G_POS  0x04U
#define CTRL10_ST_BOTH   (CTRL10_ST_XL_POS | CTRL10_ST_G_POS)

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

static int32_t iabs32(int32_t v)
{
    return (v < 0) ? -v : v;
}

static uint32_t read_average(lsm6dsv16x_raw_t *avg, uint8_t n)
{
    int32_t sgx = 0;
    int32_t sgy = 0;
    int32_t sgz = 0;
    int32_t sax = 0;
    int32_t say = 0;
    int32_t saz = 0;
    uint8_t i;
    uint32_t rc;

    if ((avg == 0) || (n == 0U)) {
        return 1U;
    }
    for (i = 0U; i < n; i++) {
        lsm6dsv16x_raw_t one;
        rc = lsm6dsv16x_read_raw(&one, 50U);
        if (rc != 0U) {
            return rc;
        }
        sgx += one.gx;
        sgy += one.gy;
        sgz += one.gz;
        sax += one.ax;
        say += one.ay;
        saz += one.az;
        HAL_Delay(5U);
    }
    avg->gx = (int16_t)(sgx / (int32_t)n);
    avg->gy = (int16_t)(sgy / (int32_t)n);
    avg->gz = (int16_t)(sgz / (int32_t)n);
    avg->ax = (int16_t)(sax / (int32_t)n);
    avg->ay = (int16_t)(say / (int32_t)n);
    avg->az = (int16_t)(saz / (int32_t)n);
    return 0U;
}

uint32_t lsm6dsv16x_selftest(lsm6dsv16x_selftest_t *out)
{
    uint32_t rc;
    uint8_t ctrl6;
    lsm6dsv16x_raw_t no_st;
    lsm6dsv16x_raw_t st;
    int32_t d_gx;
    int32_t d_gy;
    int32_t d_gz;
    int32_t d_ax;
    int32_t d_ay;
    int32_t d_az;

    if (out == 0) {
        return 1U;
    }
    out->ax_mg = 0;
    out->ay_mg = 0;
    out->az_mg = 0;
    out->gx_mdps = 0;
    out->gy_mdps = 0;
    out->gz_mdps = 0;
    out->xl_pass = 0U;
    out->g_pass = 0U;
    out->pass = 0U;

    /* 自测在静止、指定配置下进行：240 Hz，±4 g，陀螺临时 ±2000 dps */
    rc = lsm6dsv16x_configure_default(0);
    if (rc != 0U) {
        return 2U;
    }
    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL6_C, &ctrl6, 1U, 50U);
    if (rc != 0U) {
        return 3U;
    }
    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL6_C,
                       (uint8_t)((ctrl6 & 0xF0U) | LSM6DSV16X_FS_G_2000DPS), 50U);
    if (rc != 0U) {
        return 4U;
    }
    HAL_Delay(100U);

    rc = read_average(&no_st, LSM6DSV16X_ST_SAMPLES);
    if (rc != 0U) {
        (void)lsm6dsv16x_configure_default(0);
        return 5U;
    }

    /* 正号自测：ST_XL=01, ST_G=01 */
    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL10, (uint8_t)CTRL10_ST_BOTH, 50U);
    if (rc != 0U) {
        (void)lsm_write_raw(LSM6DSV16X_REG_CTRL10, 0U, 50U);
        (void)lsm6dsv16x_configure_default(0);
        return 6U;
    }
    HAL_Delay(100U);
    rc = read_average(&st, LSM6DSV16X_ST_SAMPLES);
    (void)lsm_write_raw(LSM6DSV16X_REG_CTRL10, 0U, 50U);
    if (rc != 0U) {
        (void)lsm6dsv16x_configure_default(0);
        return 7U;
    }

    d_gx = iabs32((int32_t)st.gx - (int32_t)no_st.gx);
    d_gy = iabs32((int32_t)st.gy - (int32_t)no_st.gy);
    d_gz = iabs32((int32_t)st.gz - (int32_t)no_st.gz);
    d_ax = iabs32((int32_t)st.ax - (int32_t)no_st.ax);
    d_ay = iabs32((int32_t)st.ay - (int32_t)no_st.ay);
    d_az = iabs32((int32_t)st.az - (int32_t)no_st.az);

    /* ±4 g：0.122 mg/LSB；±2000 dps：70 mdps/LSB */
    out->ax_mg = (d_ax * 122) / 1000;
    out->ay_mg = (d_ay * 122) / 1000;
    out->az_mg = (d_az * 122) / 1000;
    out->gx_mdps = d_gx * 70;
    out->gy_mdps = d_gy * 70;
    out->gz_mdps = d_gz * 70;

    out->xl_pass = (uint8_t)(lsm6dsv16x_st_xl_in_range(out->ax_mg) &&
                             lsm6dsv16x_st_xl_in_range(out->ay_mg) &&
                             lsm6dsv16x_st_xl_in_range(out->az_mg));
    out->g_pass = (uint8_t)(lsm6dsv16x_st_g_in_range(out->gx_mdps) &&
                            lsm6dsv16x_st_g_in_range(out->gy_mdps) &&
                            lsm6dsv16x_st_g_in_range(out->gz_mdps));
    out->pass = (uint8_t)(out->xl_pass && out->g_pass);

    /* 恢复产品配置 240 Hz/±4 g/±500 dps */
    (void)lsm6dsv16x_configure_default(0);
    return 0U;
}

uint32_t lsm6dsv16x_failure_injection(uint32_t *wrong_who_rc,
                                      uint32_t *nack_rc,
                                      uint32_t *bad_cfg_rc)
{
    uint8_t who = 0U;
    uint8_t ctrl1 = 0U;
    uint32_t rc;
    uint32_t w = 1U;
    uint32_t n = 1U;
    uint32_t c = 1U;

    /* 1) 错 WHO：把期望值故意改成 0x00，必须检测到不一致 */
    rc = lsm_read_raw(LSM6DSV16X_REG_WHO_AM_I, &who, 1U, 50U);
    if ((rc == 0U) && (who != 0x00U)) {
        w = 0U; /* 检测到了错误 */
    }

    /* 2) 无设备 NACK：访问不存在的 0x6B，必须返回错误 */
    {
        uint8_t dummy = 0U;
        HAL_StatusTypeDef st = HAL_I2C_Mem_Read(i2c1_handle(),
                                                (uint16_t)(0x6B << 1),
                                                LSM6DSV16X_REG_WHO_AM_I,
                                                I2C_MEMADD_SIZE_8BIT,
                                                &dummy, 1U, 20U);
        if (st != HAL_OK) {
            n = 0U; /* 检测到 NACK/错误 */
        }
    }

    /* 3) 错配置：故意写 CTRL1=0，再按期望 0x07 回读，必须检测到不一致 */
    rc = lsm_write_raw(LSM6DSV16X_REG_CTRL1_XL, 0x00U, 50U);
    if (rc == 0U) {
        rc = lsm_read_raw(LSM6DSV16X_REG_CTRL1_XL, &ctrl1, 1U, 50U);
        if ((rc == 0U) && (ctrl1 != LSM6DSV16X_ODR_240HZ)) {
            c = 0U; /* 检测到配置不一致 */
        }
    }

    (void)lsm6dsv16x_configure_default(0);

    if (wrong_who_rc != 0) { *wrong_who_rc = w; }
    if (nack_rc != 0) { *nack_rc = n; }
    if (bad_cfg_rc != 0) { *bad_cfg_rc = c; }
    return (uint32_t)(w | n | c);
}

uint32_t lsm6dsv16x_enable_drdy_int1(uint8_t enable)
{
    uint8_t v = (enable != 0U) ? 0x03U : 0x00U; /* drdy_xl | drdy_g */
    return lsm_write_raw(LSM6DSV16X_REG_INT1_CTRL, v, 50U);
}

uint32_t lsm6dsv16x_set_drdy_pulsed(uint8_t enable)
{
    uint8_t ctrl4 = 0U;
    uint32_t rc;

    rc = lsm_read_raw(LSM6DSV16X_REG_CTRL4, &ctrl4, 1U, 50U);
    if (rc != 0U) {
        return rc;
    }
    if (enable != 0U) {
        ctrl4 |= 0x02U; /* drdy_pulsed */
    } else {
        ctrl4 &= (uint8_t)~0x02U;
    }
    return lsm_write_raw(LSM6DSV16X_REG_CTRL4, ctrl4, 50U);
}
