/**
 * @file    lsm6dsv16x.h
 * @brief   M4-T1/T2：LSM6DSV16X（IMU660RC）HAL I2C 驱动
 *
 * T1：I2C1 初始化、WHO_AM_I、软复位、基础寄存器读写；
 * T2：240 Hz / ±4 g / ±500 dps 配置、原始样本读取、raw→mg/mdps 换算。
 * 不包含：自检、DRDY、FIFO（T3/T4）。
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
#define LSM6DSV16X_REG_CTRL6_C  0x15U
#define LSM6DSV16X_REG_CTRL8_XL 0x17U
#define LSM6DSV16X_REG_CTRL10   0x19U
#define LSM6DSV16X_REG_CTRL4    0x13U
#define LSM6DSV16X_REG_INT1_CTRL 0x0DU

/* 输出寄存器起始：0x22 = OUTX_L_G；连续 12 B = gyro XYZ + accel XYZ */
#define LSM6DSV16X_REG_OUT_GYRO_X_L 0x22U

/* 240 Hz、±4 g、±500 dps 的寄存器值（按 lsm6dsv16x_reg.h 2024 版） */
#define LSM6DSV16X_ODR_240HZ    0x07U
#define LSM6DSV16X_FS_XL_4G     0x01U
#define LSM6DSV16X_FS_G_500DPS  0x02U
#define LSM6DSV16X_FS_G_2000DPS 0x04U
#define LSM6DSV16X_CTRL3_BDU_IF_INC 0x44U

/* 自测（datasheet DS13510 Rev4 p13）：
 *  - 加速度输出变化：50..1700 mg（与量程无关）；
 *  - 陀螺：±2000 dps 时 150..700 dps；
 *  - 自测用 CTRL10 的 ST_XL/ST_G 正号位，静止条件取 |ST - no_ST|。
 */
#define LSM6DSV16X_ST_XL_MIN_MG   50
#define LSM6DSV16X_ST_XL_MAX_MG   1700
#define LSM6DSV16X_ST_G_MIN_MDPS  150000
#define LSM6DSV16X_ST_G_MAX_MDPS  700000
#define LSM6DSV16X_ST_SAMPLES     10U

static inline uint8_t lsm6dsv16x_st_xl_in_range(int32_t mg)
{
    return ((mg >= LSM6DSV16X_ST_XL_MIN_MG) && (mg <= LSM6DSV16X_ST_XL_MAX_MG)) ? 1U : 0U;
}

static inline uint8_t lsm6dsv16x_st_g_in_range(int32_t mdps)
{
    return ((mdps >= LSM6DSV16X_ST_G_MIN_MDPS) && (mdps <= LSM6DSV16X_ST_G_MAX_MDPS)) ? 1U : 0U;
}

/* 灵敏度：±4 g = 0.122 mg/LSB；±500 dps = 17.50 mdps/LSB。
 * 用整数换算避免浮点：mg = raw*122/1000；mdps = raw*175/10。
 */
static inline int32_t lsm6dsv16x_raw_to_mg(int16_t raw)
{
    return ((int32_t)raw * 122) / 1000;
}

static inline int32_t lsm6dsv16x_raw_to_mdps(int16_t raw)
{
    return ((int32_t)raw * 175) / 10;
}

typedef struct
{
    uint32_t i2c_rc;   /**< 0 = I2C1 init OK */
    uint8_t  who;      /**< WHO_AM_I 读回 */
    uint8_t  ctrl1;    /**< CTRL1_XL 读回 */
    uint8_t  ctrl2;    /**< CTRL2_G 读回 */
    uint8_t  ctrl3;    /**< CTRL3_C 读回 */
    uint8_t  ctrl6;    /**< CTRL6_C 读回 */
    uint8_t  ctrl8;    /**< CTRL8_XL 读回 */
    uint8_t  ok;       /**< 1 = 配置/回读通过 */
} lsm6dsv16x_info_t;

typedef struct
{
    int16_t gx;
    int16_t gy;
    int16_t gz;
    int16_t ax;
    int16_t ay;
    int16_t az;
} lsm6dsv16x_raw_t;

typedef struct
{
    int32_t gx_mdps;
    int32_t gy_mdps;
    int32_t gz_mdps;
    int32_t ax_mg;
    int32_t ay_mg;
    int32_t az_mg;
} lsm6dsv16x_units_t;

typedef struct
{
    int32_t ax_mg;  /**< |ST - noST| */
    int32_t ay_mg;
    int32_t az_mg;
    int32_t gx_mdps;
    int32_t gy_mdps;
    int32_t gz_mdps;
    uint8_t xl_pass; /**< 三轴加速度均在 50..1700 mg */
    uint8_t g_pass;  /**< 三轴陀螺均在 150..700 dps（±2000 dps 档） */
    uint8_t pass;
} lsm6dsv16x_selftest_t;

/** @brief T1：初始化 I2C1，读 WHO，复位，配置 BDU/IF_INC，回读。 */
uint32_t lsm6dsv16x_probe(lsm6dsv16x_info_t *out);

/** @brief T2：配置 240 Hz/±4 g/±500 dps 并回读 CTRL1/2/3/6/8。 */
uint32_t lsm6dsv16x_configure_default(lsm6dsv16x_info_t *out);

/** @brief T2：读 12 B 原始样本（gyro XYZ + accel XYZ，小端）。 */
uint32_t lsm6dsv16x_read_raw(lsm6dsv16x_raw_t *raw, uint32_t timeout_ms);

/** @brief T2：读样本并换算成 mdps/mg。 */
uint32_t lsm6dsv16x_read_units(lsm6dsv16x_raw_t *raw, lsm6dsv16x_units_t *units,
                               uint32_t timeout_ms);

/** @brief T3：数据手册自测（正号 ST，静止）；结束后恢复 240Hz/±4g/±500dps。 */
uint32_t lsm6dsv16x_selftest(lsm6dsv16x_selftest_t *out);

/** @brief T3：失败注入（错 WHO/无设备 NACK/错配置回读）；用于验证错误检测。 */
uint32_t lsm6dsv16x_failure_injection(uint32_t *wrong_who_rc,
                                      uint32_t *nack_rc,
                                      uint32_t *bad_cfg_rc);

/** @brief T4：使能/关闭 INT1 上的 DRDY_XL + DRDY_G（INT1_CTRL=0x03/0x00）。 */
uint32_t lsm6dsv16x_enable_drdy_int1(uint8_t enable);

/** @brief T4：DRDY 脉冲模式（CTRL4.drdy_pulsed=1，脉宽约 75 us）。 */
uint32_t lsm6dsv16x_set_drdy_pulsed(uint8_t enable);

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
