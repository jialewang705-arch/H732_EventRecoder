/**
 * @file    synth_source.c
 * @brief   M1 合成数据源实现（确定性、无状态）。
 */
#include "synth_source.h"

void synth_source_fill(uint32_t seq, uint64_t ts_us, event_record_t *out)
{
    if (out == 0) {
        return;
    }
    out->ts_us = ts_us;
    out->sample_seq = seq;
    /* 六个通道使用不同质数做线性同余模式，便于主机复算与发现错位；
       ax 直接等于 seq 的低 15 位，方便人工/脚本看连续性。 */
    out->ax = (int16_t)(seq & 0x7FFFU);
    out->ay = (int16_t)((seq * 31U) & 0x7FFFU);
    out->az = (int16_t)((seq * 47U) & 0x7FFFU);
    out->gx = (int16_t)((seq * 61U) & 0x7FFFU);
    out->gy = (int16_t)((seq * 73U) & 0x7FFFU);
    out->gz = (int16_t)((seq * 89U) & 0x7FFFU);
}
