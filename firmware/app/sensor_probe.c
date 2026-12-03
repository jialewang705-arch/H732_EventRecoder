/**
 * @file    sensor_probe.c
 * @brief   M4-T0B 临时诊断：PB8/PB9 软件 I2C（100 kHz 级）+ 地址扫描/WHO_AM_I
 *
 * 目的：在正式驱动前验证 RB 模块供电/接线/地址/WHO_AM_I 是否可读。
 * 约束：
 *  - 只使用 PB8(SCL)/PB9(SDA) 开漏 GPIO，不配置 I2C 外设；
 *  - 只读，不写配置寄存器；
 *  - 探测结束后释放总线；不改变 M1/M2/M3 数据路径。
 */
#include "sensor_probe.h"

#include "main.h"
#include "app_uart.h"

#define PROBE_SCL_PIN GPIO_PIN_8
#define PROBE_SDA_PIN GPIO_PIN_9
#define PROBE_PORT    GPIOB

/* LSM6DSR/DSV 系列 WHO_AM_I 寄存器（以数据手册为准；这里只打印原始值） */
#define WHO_AM_I_REG 0x0FU

static void bb_delay(void)
{
    for (volatile uint32_t i = 0U; i < 80U; i++) {
        __NOP();
    }
}

static void scl_hi(void) { HAL_GPIO_WritePin(PROBE_PORT, PROBE_SCL_PIN, GPIO_PIN_SET); }
static void scl_lo(void) { HAL_GPIO_WritePin(PROBE_PORT, PROBE_SCL_PIN, GPIO_PIN_RESET); }
static void sda_hi(void) { HAL_GPIO_WritePin(PROBE_PORT, PROBE_SDA_PIN, GPIO_PIN_SET); }
static void sda_lo(void) { HAL_GPIO_WritePin(PROBE_PORT, PROBE_SDA_PIN, GPIO_PIN_RESET); }
static uint8_t sda_read(void)
{
    return (HAL_GPIO_ReadPin(PROBE_PORT, PROBE_SDA_PIN) == GPIO_PIN_SET) ? 1U : 0U;
}

static uint8_t scl_read(void)
{
    return (HAL_GPIO_ReadPin(PROBE_PORT, PROBE_SCL_PIN) == GPIO_PIN_SET) ? 1U : 0U;
}

static void i2c_start(void)
{
    sda_hi();
    scl_hi();
    bb_delay();
    sda_lo();
    bb_delay();
    scl_lo();
    bb_delay();
}

static void i2c_stop(void)
{
    scl_lo();
    sda_lo();
    bb_delay();
    scl_hi();
    bb_delay();
    sda_hi();
    bb_delay();
}

static uint8_t i2c_write_byte(uint8_t b)
{
    uint8_t ack;
    uint8_t i;

    for (i = 0U; i < 8U; i++) {
        if ((b & 0x80U) != 0U) {
            sda_hi();
        } else {
            sda_lo();
        }
        b = (uint8_t)(b << 1);
        bb_delay();
        scl_hi();
        bb_delay();
        scl_lo();
        bb_delay();
    }

    sda_hi(); /* release for ACK */
    bb_delay();
    scl_hi();
    bb_delay();
    ack = (sda_read() == 0U) ? 1U : 0U;
    scl_lo();
    bb_delay();
    return ack;
}

static uint8_t i2c_read_byte(uint8_t send_ack)
{
    uint8_t b = 0U;
    uint8_t i;

    sda_hi();
    for (i = 0U; i < 8U; i++) {
        b = (uint8_t)(b << 1);
        scl_hi();
        bb_delay();
        if (sda_read() != 0U) {
            b |= 1U;
        }
        scl_lo();
        bb_delay();
    }
    if (send_ack != 0U) {
        sda_lo();
    } else {
        sda_hi();
    }
    bb_delay();
    scl_hi();
    bb_delay();
    scl_lo();
    bb_delay();
    sda_hi();
    return b;
}

static void bus_recover(void)
{
    uint8_t i;

    sda_hi();
    for (i = 0U; i < 9U; i++) {
        scl_hi();
        bb_delay();
        scl_lo();
        bb_delay();
    }
    i2c_stop();
}

static uint8_t i2c_probe_addr(uint8_t addr7)
{
    uint8_t ack;

    i2c_start();
    ack = i2c_write_byte((uint8_t)(addr7 << 1));
    i2c_stop();
    return ack;
}

static uint8_t i2c_read_reg(uint8_t addr7, uint8_t reg, uint8_t *val)
{
    uint8_t ack;

    i2c_start();
    ack = i2c_write_byte((uint8_t)(addr7 << 1));
    if (ack == 0U) {
        i2c_stop();
        return 0U;
    }
    ack = i2c_write_byte(reg);
    if (ack == 0U) {
        i2c_stop();
        return 0U;
    }
    i2c_start(); /* repeated start */
    ack = i2c_write_byte((uint8_t)((addr7 << 1) | 1U));
    if (ack == 0U) {
        i2c_stop();
        return 0U;
    }
    *val = i2c_read_byte(0U); /* NACK */
    i2c_stop();
    return 1U;
}

static void log_str(const char *s)
{
    uint16_t n = 0U;
    while ((s[n] != '\0') && (n < 120U)) {
        n++;
    }
    app_uart_log((const uint8_t *)s, n);
}

static void log_hex8(uint8_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    char b[5];
    b[0] = '0';
    b[1] = 'x';
    b[2] = hex[(v >> 4) & 0x0FU];
    b[3] = hex[v & 0x0FU];
    b[4] = '\0';
    log_str(b);
}

void sensor_probe_run(void)
{
    static const uint8_t addrs[] = {0x6AU, 0x6BU};
    uint8_t i;
    uint8_t found = 0U;
    uint8_t val;
    GPIO_InitTypeDef gpio = {0};

    log_str("\r\n=== M4-T0B RB probe (PB8=SCL, PB9=SDA) ===\r\n");

    gpio.Pin = PROBE_SCL_PIN | PROBE_SDA_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_OD;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(PROBE_PORT, &gpio);
    sda_hi();
    scl_hi();
    bus_recover();
    log_str("bus idle: SCL=");
    log_hex8(scl_read());
    log_str(" SDA=");
    log_hex8(sda_read());
    log_str("\\r\\n");

    for (i = 0x08U; i <= 0x77U; i++) {
        if (i2c_probe_addr(i) != 0U) {
            log_str("ACK ");
            log_hex8(i); /* 7-bit 地址 */
            log_str("\r\n");
            found++;
        }
    }
    if (found == 0U) {
        log_str("scan: no ACK (check 3V3/GND/SCL/SDA/SA0/pull-ups)\r\n");
    } else {
        log_str("scan: ACK count=");
        {
            char b[4];
            b[0] = (char)('0' + (found / 10U));
            b[1] = (char)('0' + (found % 10U));
            b[2] = '\r';
            b[3] = '\n';
            app_uart_log((const uint8_t *)b, 4U);
        }
    }

    for (i = 0U; i < 2U; i++) {
        val = 0U;
        log_str("WHO[0F] @");
        log_hex8(addrs[i]);
        log_str(" = ");
        if (i2c_read_reg(addrs[i], WHO_AM_I_REG, &val) != 0U) {
            log_hex8(val);
            log_str("\r\n");
        } else {
            log_str("read FAIL\r\n");
        }
    }
    log_str("=== end probe ===\r\n");
}
