/**
 * @file    event_record.h
 * @brief   M1 事件记录（24 字节），环形缓存与后续协议共用。
 *
 * 字段顺序按 8 字节对齐安排：ts_us(8) + sample_seq(4) + 6×int16(12) = 24 B。
 * 不要直接 memcpy 该结构体到协议帧（端序/填充），协议层显式序列化。
 */
#ifndef EVENT_RECORD_H
#define EVENT_RECORD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint64_t ts_us;      /**< TIM2 扩展后的微秒时间戳 */
    uint32_t sample_seq; /**< 从 1 开始单调递增；环形缓存负责赋值 */
    int16_t ax;          /**< 合成/传感器 X 轴加速度原始值 */
    int16_t ay;          /**< Y 轴 */
    int16_t az;          /**< Z 轴 */
    int16_t gx;          /**< X 轴角速度原始值 */
    int16_t gy;          /**< Y 轴 */
    int16_t gz;          /**< Z 轴 */
} event_record_t;

/* 编译期尺寸检查：不符合 24 B 时故意触发编译错误（负数组长度） */
typedef char event_record_size_must_be_24[(sizeof(event_record_t) == 24U) ? 1 : -1];

#ifdef __cplusplus
}
#endif

#endif /* EVENT_RECORD_H */
