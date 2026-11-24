/**
 * @file    synth_source.h
 * @brief   M1 合成数据源：由序号决定的确定性样本（纯 C，主机可复现）。
 *
 * 设计目的：
 *  - 在真实 IMU（M4）到位前，用可预测的模式驱动“采集→环缓存→窗口→导出”整条链路；
 *  - 样本值只由 sample_seq 决定，主机侧可用同一算法逐条核对，便于发现跳号/错位；
 *  - 时间戳由调用者传入（目标上来自 TIM2 时间基准）。
 * 数据明确标记为 synthetic，不用于声称真实传感器性能。
 */
#ifndef SYNTH_SOURCE_H
#define SYNTH_SOURCE_H

#include <stdint.h>

#include "event_record.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 生成第 seq 条合成样本（seq 从 1 开始）。
 * @param seq    样本序号（>=1）
 * @param ts_us  该样本的时间戳（微秒）
 * @param[out]   out 填充后的记录；sample_seq/ts_us 也会写入（环形缓存会再确认 sample_seq）
 */
void synth_source_fill(uint32_t seq, uint64_t ts_us, event_record_t *out);

#ifdef __cplusplus
}
#endif

#endif /* SYNTH_SOURCE_H */
