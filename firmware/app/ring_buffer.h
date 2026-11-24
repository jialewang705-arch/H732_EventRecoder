/**
 * @file    ring_buffer.h
 * @brief   M1 固定容量环形缓存：单生产者（ISR）/单消费者（主循环），满时覆盖最旧。
 *
 * 设计要点：
 *  - 记录序号由环负责赋值（从 1 开始），调用者的 event_record_t.sample_seq 会被覆盖；
 *  - 容量必须是 2 的幂（用掩码定位槽位），索引 = (seq-1) & (capacity-1)；
 *  - 不分配内存：存储数组由调用者提供（目标上放 AXI SRAM 的静态区，主机测试可用小数组）；
 *  - 统计：produced / overwritten / reads / max_used，供串口诊断与验收使用。
 *  - 并发：32 位对齐读写在本 MCU 上原子；本模块不做临界区，调用方在需要“快照一致”时自行处理。
 */
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>

#include "event_record.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    event_record_t *slots;
    uint32_t capacity;
    uint32_t mask;
    volatile uint32_t produced;    /**< 已写入总数（= 最新记录 seq），从 1 开始计数 */
    volatile uint32_t overwritten; /**< 因满而覆盖最旧的次数 */
    volatile uint32_t reads;       /**< 成功的按序号读取次数 */
    volatile uint32_t max_used;    /**< 高水位（最多同时有效记录数） */
} ring_buffer_t;

/** @brief 初始化；capacity 必须是 2 的幂（>=2）。返回 0 成功，1 参数非法。 */
uint32_t ring_buffer_init(ring_buffer_t *ring, event_record_t *storage, uint32_t capacity);

/**
 * @brief 写入一条记录（生产者侧，ISR 可调用）。
 * @param rec 输入数据；sample_seq 字段会被环覆盖为内部序号。
 * @retval 0 未发生覆盖；1 环已满、覆盖了最旧记录；2 参数非法。
 */
uint32_t ring_buffer_push(ring_buffer_t *ring, const event_record_t *rec);

/**
 * @brief 按序号读取记录（消费者侧）。
 * @retval 1 成功（仍保存在环内）；0 不存在/已被覆盖/参数非法。
 */
uint32_t ring_buffer_get_by_seq(ring_buffer_t *ring, uint32_t seq, event_record_t *out);

/** @brief 当前有效记录数（<= capacity）。 */
uint32_t ring_buffer_count(const ring_buffer_t *ring);

uint32_t ring_buffer_capacity(const ring_buffer_t *ring);
uint32_t ring_buffer_produced(const ring_buffer_t *ring);
uint32_t ring_buffer_overwritten(const ring_buffer_t *ring);
uint32_t ring_buffer_reads(const ring_buffer_t *ring);
uint32_t ring_buffer_max_used(const ring_buffer_t *ring);

/** @brief 环内仍可读取的最旧序号（count==0 时返回 0）。 */
uint32_t ring_buffer_oldest_seq(const ring_buffer_t *ring);

/** @brief 最新序号（produced，空时为 0）。 */
uint32_t ring_buffer_newest_seq(const ring_buffer_t *ring);

#ifdef __cplusplus
}
#endif

#endif /* RING_BUFFER_H */
