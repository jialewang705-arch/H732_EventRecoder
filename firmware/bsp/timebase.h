/**
 * @file    timebase.h
 * @brief   M1 时间基准：TIM2 1 MHz 自由运行 + 溢出扩展为 64 位微秒时间戳。
 *
 * 说明：本模块在 BSP 中用 HAL 直接初始化 TIM2，不依赖 CubeMX 生成的 TIM 配置
 * （理由与取舍见 records/decisions/ADR-0007_*）。
 */
#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化 TIM2（1 MHz 自由运行、更新中断用于溢出扩展）并启动。
 * @retval 0 成功；1 基础定时器初始化失败；2 启动失败。
 */
uint32_t timebase_init(void);

/** @brief 返回当前 64 位微秒时间戳（单调递增，32 位计数器回绕由 hi 扩展）。 */
uint64_t timebase_now_us(void);

/** @brief 返回高位（溢出）计数，主要用于诊断。 */
uint32_t timebase_hi_count(void);

/** @brief 返回 TIM2 实际输入时钟（Hz），用于核对分频。 */
uint32_t timebase_timer_clock_hz(void);

#ifdef __cplusplus
}
#endif

#endif /* TIMEBASE_H */
