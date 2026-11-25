/**
 * @file    hal_timebase_tim7.c
 * @brief   HAL 时基（TIM7，1 ms）；SysTick 留给 FreeRTOS。
 *
 * 背景：FreeRTOS 的 GCC/ARM_CM4F port 使用 SysTick 作为调度 tick；
 * HAL 默认也用 SysTick（`HAL_IncTick`），两者会冲突。ST 的常见做法是把 HAL 时基
 * 换到另一个定时器；本项目用 TIM7（basic timer，APB1，96 MHz 定时器时钟）。
 *
 * 实现方式：强定义 `HAL_InitTick`（HAL 里是 weak），由 HAL_Init / HAL_RCC_ClockConfig 调用；
 * TIM7 中断里调用 `HAL_IncTick()`，优先级使用 HAL 传入的 TickPriority（默认 15，最低）。
 */
#include "hal_timebase_tim7.h"

#include "main.h"

/* TIM7 更新中断：只给 HAL 计数，不调用任何 RTOS API */
void TIM7_IRQHandler(void)
{
    if ((TIM7->SR & TIM_SR_UIF) != 0U) {
        TIM7->SR = (uint32_t)~TIM_SR_UIF;
        HAL_IncTick();
    }
}

void hal_timebase_tim7_init(void)
{
    uint32_t pclk1;
    uint32_t hclk;
    uint32_t timclk;

    pclk1 = HAL_RCC_GetPCLK1Freq();
    hclk = HAL_RCC_GetHCLKFreq();
    timclk = (pclk1 == hclk) ? pclk1 : (pclk1 * 2U);
    if (timclk < 1000000U) {
        return;
    }

    __HAL_RCC_TIM7_CLK_ENABLE();
    TIM7->CR1 = 0U;
    TIM7->PSC = (timclk / 1000000U) - 1U; /* 1 MHz */
    TIM7->ARR = 999U;                     /* 1 kHz -> 1 ms */
    TIM7->EGR = TIM_EGR_UG;
    TIM7->SR = 0U;
    TIM7->DIER = TIM_DIER_UIE;
    TIM7->CR1 = TIM_CR1_CEN;
}

/* 强定义覆盖 HAL weak 版本；HAL_Init 与 HAL_RCC_ClockConfig 都会调用 */
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    hal_timebase_tim7_init();

    HAL_NVIC_SetPriority(TIM7_IRQn, (uint32_t)TickPriority, 0U);
    HAL_NVIC_EnableIRQ(TIM7_IRQn);

    uwTickFreq = HAL_TICK_FREQ_DEFAULT; /* 1 kHz */
    return HAL_OK;
}

void HAL_SuspendTick(void)
{
    TIM7->CR1 &= ~TIM_CR1_CEN;
}

void HAL_ResumeTick(void)
{
    TIM7->CR1 |= TIM_CR1_CEN;
}
