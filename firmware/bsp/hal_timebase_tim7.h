/**
 * @file    hal_timebase_tim7.h
 * @brief   M2：FreeRTOS 接管 SysTick 后，HAL 时基改用 TIM7（1 ms）。
 *
 * HAL 的 `HAL_InitTick` 是 weak 函数，这里提供强定义；`HAL_Init` 与
 * `HAL_RCC_ClockConfig`（时钟变化时）都会调用它，因此每次按当前 PCLK1 重新配置。
 */
#ifndef HAL_TIMEBASE_TIM7_H
#define HAL_TIMEBASE_TIM7_H

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 初始化 TIM7 为 1 ms 更新中断（供 HAL_GetTick/HAL_Delay 使用）。 */
void hal_timebase_tim7_init(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_TIMEBASE_TIM7_H */
