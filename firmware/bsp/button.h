/**
 * @file    button.h
 * @brief   板载用户按键 B1（PC13，低有效）：EXTI 下降沿 + 主循环去抖。
 *
 * 头文件不包含 HAL，便于主机侧引用类型/宏；实现在 button.c（直接寄存器配置）。
 */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 去抖窗口（微秒）：小于此间隔的重复按下视为抖动。 */
#define BUTTON_DEBOUNCE_US 50000ULL

/** @brief EXTI 中断钩子（M2：在 ISR 里通知 cmd 任务；钩子必须短小、可调用 FromISR API）。 */
typedef void (*button_irq_hook_t)(void);

/** @brief 注册 EXTI 中断钩子（传 NULL 取消）。 */
void button_set_irq_hook(button_irq_hook_t hook);

/**
 * @brief 配置 PC13 为上拉输入 + EXTI 下降沿中断（NVIC 优先级 7）。
 * @note  重复调用安全（幂等）。
 */
void button_init(void);

/**
 * @brief 取一次“已消抖的新按下”事件。
 * @param now_us 当前时间（用于去抖）
 * @retval 1 有新按下；0 没有
 */
uint32_t button_take_press(uint64_t now_us);

/** @brief 原始按下中断次数（含抖动，用于诊断）。 */
uint32_t button_press_count(void);

/** @brief 按键当前是否处于按下状态（历史接口：PC13 低电平有效）。 */
uint32_t button_is_down(void);

/** @brief PC13 电平（1=高）。用于焊桥/按键映射诊断。 */
uint32_t button_pc13_level(void);

/** @brief PA0 电平（1=高）。用于焊桥/按键映射诊断。 */
uint32_t button_pa0_level(void);

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_H */
