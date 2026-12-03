/**
 * @file    i2c1.c
 * @brief   M4-T1：I2C1 400k/100k 配置（PB8/PB9，AF4，开漏）
 *
 * 说明：
 *  - 先以 100 kHz 验证 WHO/寄存器；T2 再切 400 kHz（timing 另行验证）。
 *  - I2C1 内核时钟显式选 D2PCLK1（48 MHz），timing 按 48 MHz 计算。
 *  - 模块自带上拉；MCU 侧仍配置内部弱上拉，避免悬空。
 */
#include "i2c1.h"

I2C_HandleTypeDef hi2c1;

/* 100 kHz @ 48 MHz:
 * PRESC=15 -> 333.3 ns; SCLH=14/SCLL=14 -> 5 us + 5 us;
 * SCLDEL=4 -> 1.67 us; SDADEL=2 -> 1 us.
 * Timing = PRESC<<28 | SCLDEL<<20 | SDADEL<<16 | SCLH<<8 | SCLL
 *        = 0xF0420E0E
 */
#define I2C1_TIMING_100K 0xF0420E0EU

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef gpio = {0};
    RCC_PeriphCLKInitTypeDef periph = {0};

    if (hi2c->Instance != I2C1) {
        return;
    }

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();

    periph.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
    periph.I2c123ClockSelection = RCC_I2C1CLKSOURCE_D2PCLK1;
    (void)HAL_RCCEx_PeriphCLKConfig(&periph);

    /* PB8 = I2C1_SCL, PB9 = I2C1_SDA, AF4, open-drain */
    gpio.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    gpio.Mode = GPIO_MODE_AF_OD;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &gpio);
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance != I2C1) {
        return;
    }
    __HAL_RCC_I2C1_CLK_DISABLE();
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_8 | GPIO_PIN_9);
}

uint32_t i2c1_init(void)
{
    hi2c1.Instance = I2C1;
    hi2c1.Init.Timing = I2C1_TIMING_100K;
    hi2c1.Init.OwnAddress1 = 0U;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0U;
    hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    return (HAL_I2C_Init(&hi2c1) == HAL_OK) ? 0U : 1U;
}

I2C_HandleTypeDef *i2c1_handle(void)
{
    return &hi2c1;
}
