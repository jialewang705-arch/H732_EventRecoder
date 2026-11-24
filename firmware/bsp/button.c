/**
 * @file    button.c
 * @brief   B1（USER 蓝色按键）：同时支持两种焊桥映射（PC13 / PA0），下降沿 EXTI + 主循环去抖。
 *
 * UM2407（MB1364）说明：
 *   - 默认 SB51 ON / SB58 OFF → B1 接 PC13（tamper 支持）；
 *   - 或者 SB58 ON / SB51 OFF → B1 接 PA0（wake-up 支持）；
 *   - 两者都 OFF → 按键不与 MCU 相连。
 * 本板实物焊桥状态未逐脚确认（2026-11-24 实测 PC13 按下无电平变化），因此固件**同时配置两路**：
 * 哪一路真的接了按键，哪一路就能触发。两路都配置不会互相干扰（线 0 与线 13 独立）。
 *
 * 其余与 ADR-0007 一致：直接寄存器配置 GPIO/SYSCFG/EXTI/NVIC，不依赖 CubeMX 的 NVIC 编码。
 */
#include "button.h"

#include "main.h"

#define BUTTON_LINE_PC13 ((uint32_t)1U << 13)
#define BUTTON_LINE_PA0 ((uint32_t)1U << 0)

static volatile uint32_t s_press_events = 0U;
static volatile uint8_t s_pending = 0U;
static uint64_t s_last_accept_us = 0ULL;

static void button_common_isr(uint32_t line_mask)
{
    if ((EXTI->PR1 & line_mask) != 0U) {
        EXTI->PR1 = line_mask; /* 写 1 清挂起 */
        s_press_events++;
        s_pending = 1U;
    }
}

void button_init(void)
{
    /* --- PC13：输入 + 上拉，EXTI13 下降沿 --- */
    GPIOC->MODER = (GPIOC->MODER & ~(3UL << 26)) | (0UL << 26);
    GPIOC->PUPDR = (GPIOC->PUPDR & ~(3UL << 26)) | (1UL << 26);
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    SYSCFG->EXTICR[3] = (SYSCFG->EXTICR[3] & ~SYSCFG_EXTICR4_EXTI13) | SYSCFG_EXTICR4_EXTI13_PC;
    EXTI->IMR1 |= BUTTON_LINE_PC13;
    EXTI->RTSR1 &= ~BUTTON_LINE_PC13;
    EXTI->FTSR1 |= BUTTON_LINE_PC13;
    EXTI->PR1 = BUTTON_LINE_PC13;
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 7U, 0U);
    HAL_NVIC_ClearPendingIRQ(EXTI15_10_IRQn);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

    /* --- PA0：输入 + 上拉，EXTI0 下降沿（另一种焊桥映射的备用路径） --- */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIOA->MODER = (GPIOA->MODER & ~(3UL << 0)) | (0UL << 0);
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(3UL << 0)) | (1UL << 0);
    SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~(0xFUL << 0)) | (0UL << 0); /* PA0 */
    EXTI->IMR1 |= BUTTON_LINE_PA0;
    EXTI->RTSR1 &= ~BUTTON_LINE_PA0;
    EXTI->FTSR1 |= BUTTON_LINE_PA0;
    EXTI->PR1 = BUTTON_LINE_PA0;
    HAL_NVIC_SetPriority(EXTI0_IRQn, 7U, 0U);
    HAL_NVIC_ClearPendingIRQ(EXTI0_IRQn);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

uint32_t button_take_press(uint64_t now_us)
{
    if (s_pending == 0U) {
        return 0U;
    }
    s_pending = 0U;
    if ((now_us - s_last_accept_us) < BUTTON_DEBOUNCE_US) {
        return 0U;
    }
    s_last_accept_us = now_us;
    return 1U;
}

uint32_t button_press_count(void)
{
    return s_press_events;
}

uint32_t button_is_down(void)
{
    return ((GPIOC->IDR & BUTTON_LINE_PC13) == 0U) ? 1U : 0U;
}

uint32_t button_pc13_level(void)
{
    return ((GPIOC->IDR & BUTTON_LINE_PC13) != 0U) ? 1U : 0U;
}

uint32_t button_pa0_level(void)
{
    return ((GPIOA->IDR & BUTTON_LINE_PA0) != 0U) ? 1U : 0U;
}

/* 中断只置标志/计数，去抖与业务处理放主循环 */
void EXTI15_10_IRQHandler(void)
{
    button_common_isr(BUTTON_LINE_PC13);
}

void EXTI0_IRQHandler(void)
{
    button_common_isr(BUTTON_LINE_PA0);
}
