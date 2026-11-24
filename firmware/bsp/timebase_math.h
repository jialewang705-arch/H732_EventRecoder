/**
 * @file    timebase_math.h
 * @brief   M1 时间戳组合的纯逻辑（无 HAL，可在主机单测）。
 *
 * TIM2 为 32 位 1 MHz 自由运行计数器；溢出中断维护高位计数 hi。
 * 读取时用“读 hi → 读 CNT → 再读 hi”的顺序，若 hi 变化则重读 CNT，
 * 避免在回绕边界读到“旧 hi + 新 CNT”的错误组合。
 */
#ifndef TIMEBASE_MATH_H
#define TIMEBASE_MATH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 由高位计数与 32 位计数器合成 64 位微秒时间戳。 */
static inline uint64_t timebase_compose(uint32_t hi, uint32_t cnt)
{
    return ((uint64_t)hi << 32) | (uint64_t)cnt;
}

/**
 * @brief 处理回绕竞争的解析：hi 在两次读取之间发生变化时，使用第二次采样的组合。
 * @param hi_a  第一次读到的 hi
 * @param cnt_a 第一次读到的 CNT
 * @param hi_b  第二次读到的 hi
 * @param cnt_b hi 变化后重读的 CNT
 */
static inline uint64_t timebase_resolve(uint32_t hi_a, uint32_t cnt_a,
                                        uint32_t hi_b, uint32_t cnt_b)
{
    return (hi_a == hi_b) ? timebase_compose(hi_a, cnt_a)
                          : timebase_compose(hi_b, cnt_b);
}

#ifdef __cplusplus
}
#endif

#endif /* TIMEBASE_MATH_H */
