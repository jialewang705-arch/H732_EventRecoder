/**
 * @file    frame.h
 * @brief   M1 事件窗口帧：固定头（44 B）+ N×24 B 样本 + CRC32（4 B），全部小端。
 *
 * 设计约束（docs/PROTOCOL_M1.md）：
 *  - 显式按字节序列化，禁止 memcpy C 结构体（填充/对齐/端序不可控）；
 *  - 接收端先校验长度再访问字段；magic/version/type 不对直接丢弃；
 *  - CRC-32/MPEG-2 覆盖 frame[0 .. frame_len-5]（不含末尾 CRC 本身）。
 */
#ifndef FRAME_H
#define FRAME_H

#include <stdint.h>

#include "event_record.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FRAME_MAGIC0 0x45u /* 'E' */
#define FRAME_MAGIC1 0x52u /* 'R' */
#define FRAME_VERSION 0x01u
#define FRAME_VERSION_V1 0x01u
#define FRAME_VERSION_V2 0x02u
#define FRAME_TYPE_EVENT_WINDOW 0x01u

#define FRAME_HEADER_SIZE 44u
#define FRAME_META_SIZE 16u
#define FRAME_SAMPLE_SIZE 24u
#define FRAME_CRC_SIZE 4u

/* flags 位定义 */
#define FRAME_FLAG_PRE_TRUNCATED (1u << 0)
#define FRAME_FLAG_SYNTHETIC (1u << 1)
#define FRAME_FLAG_POST_LOST (1u << 2)
#define FRAME_FLAG_TRIG_BUTTON (1u << 3)
#define FRAME_FLAG_TRIG_UART (1u << 4)
#define FRAME_FLAG_REAL_IMU (1u << 5)

/* v2 sensor meta（44 B 头之后、样本之前，16 B，全小端） */
typedef struct
{
    uint16_t sensor_id;       /* 1 = LSM6DSV16X */
    uint16_t accel_fs_g_x100; /* 400 = ±4 g */
    uint16_t gyro_fs_dps;     /* 500 = ±500 dps */
    uint16_t odr_hz;          /* 240 */
    uint16_t flags2;          /* bit0 FIFO_READ，预留 */
    uint16_t fifo_watermark;  /* 0 = DRDY 模式 */
    uint32_t reserved;
} frame_sensor_meta_t;

/** 帧头（主机侧解析用；编码/解码函数负责小端字节序）。 */
typedef struct
{
    uint8_t version;
    uint8_t msg_type;
    uint8_t trigger_reason; /* APP_M1_TRIG_*，0=未知 */
    uint8_t reserved0;
    uint32_t boot_id;
    uint32_t event_id;
    uint16_t sample_rate_hz;
    uint16_t pre_ms;
    uint16_t post_ms;
    uint16_t sample_count;
    uint32_t seq_first;
    uint64_t ts_first_us;
    uint16_t flags;
    uint32_t payload_len; /* = sample_count * 24 */
    uint32_t frame_len;   /* = 44 + payload_len + 4 */
} frame_header_t;

/** @brief 计算整帧长度（含头/样本/CRC）。 */
static inline uint32_t frame_total_len(uint16_t sample_count)
{
    return FRAME_HEADER_SIZE + ((uint32_t)sample_count * FRAME_SAMPLE_SIZE) + FRAME_CRC_SIZE;
}

/** @brief v2 整帧长度（44 B 头 + 16 B meta + 样本 + CRC）。 */
static inline uint32_t frame_v2_total_len(uint16_t sample_count)
{
    return FRAME_HEADER_SIZE + FRAME_META_SIZE +
           ((uint32_t)sample_count * FRAME_SAMPLE_SIZE) + FRAME_CRC_SIZE;
}

/** @brief 编码 16 B sensor meta。 */
uint32_t frame_meta_encode(const frame_sensor_meta_t *meta, uint8_t *out, uint32_t out_len);

/** @brief 编码帧头，返回写入字节数（应为 FRAME_HEADER_SIZE）。 */
uint32_t frame_header_encode(const frame_header_t *hdr, uint8_t *out, uint32_t out_len);

/**
 * @brief 解码帧头。
 * @retval 0 成功；1 长度不足；2 magic 不对；3 版本/类型不支持
 */
uint32_t frame_header_decode(const uint8_t *in, uint32_t in_len, frame_header_t *hdr);

/** @brief 编码一条样本（24 B 小端），返回写入字节数。 */
uint32_t frame_sample_encode(const event_record_t *rec, uint8_t *out, uint32_t out_len);

/** @brief 解码一条样本；返回 0 成功，1 长度不足。 */
uint32_t frame_sample_decode(const uint8_t *in, uint32_t in_len, event_record_t *rec);

#ifdef __cplusplus
}
#endif

#endif /* FRAME_H */
