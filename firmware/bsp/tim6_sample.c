/**
 * @file    tim6_sample.c
 * @brief   TIM6 240 Hz 采样节拍（直接寄存器配置，HAL 仅用于时钟/NVIC 宏）。
 */
#include "tim6_sample.h"

#include "main.h"
#include "timebase.h"

static tim6_sample_cb_t s_cb = 0;
static volatile uint32_t s_isr_count = 0U;
static uint32_t s_timer_clock_hz = 0U;
static uint32_t s_psc = 0U;
static uint32_t s_arr = 0U;
static uint8_t s_started = 0U;

uint32_t tim6_sample_isr_count(void)
{
    return s_isr_count;
}

uint32_t tim6_sample_timer_clock_hz(void)
{
    return s_timer_clock_hz;
}

uint32_t tim6_sample_arr_value(void)
{
    return s_arr;
}

uint32_t tim6_sample_psc_value(void)
{
    return s_psc;
}

uint32_t tim6_sample_start(tim6_sample_cb_t cb)
{
    uint32_t pclk1;
    uint32_t hclk;
    uint32_t timclk;
    uint32_t psc;
    uint32_t arr;

    if (cb == 0) {
        return 1U;
    }
    if (s_started != 0U) {
        return 2U;
    }

    __HAL_RCC_TIM6_CLK_ENABLE();

    pclk1 = HAL_RCC_GetPCLK1Freq();
    hclk = HAL_RCC_GetHCLKFreq();
    timclk = (pclk1 == hclk) ? pclk1 : (pclk1 * 2U);
    if (tim6_sample_calc(timclk, TIM6_SAMPLE_RATE_HZ, &psc, &arr) != 0U) {
        return 1U;
    }

    s_cb = cb;
    s_isr_count = 0U;
    s_timer_clock_hz = timclk;
    s_psc = psc;
    s_arr = arr;

    TIM6->CR1 = 0U;
    TIM6->PSC = psc;
    TIM6->ARR = arr;
    TIM6->EGR = TIM_EGR_UG;   /* 立即装载 PSC/ARR */
    TIM6->SR = 0U;            /* 清更新标志 */
    TIM6->DIER = TIM_DIER_UIE;

    HAL_NVIC_SetPriority(TIM6_DAC_IRQn, 6U, 0U);
    HAL_NVIC_ClearPendingIRQ(TIM6_DAC_IRQn);
    HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);

    TIM6->CR1 = TIM_CR1_CEN;
    s_started = 1U;
    return 0U;
}

void tim6_sample_stop(void)
{
    TIM6->CR1 = 0U;
    TIM6->DIER = 0U;
    HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);
    s_started = 0U;
    s_cb = 0;
}

/* TIM6 更新中断（与 DAC 共享向量；本工程不使用 DAC） */
void TIM6_DAC_IRQHandler(void)
{
    if ((TIM6->SR & TIM_SR_UIF) != 0U) {
        TIM6->SR = (uint32_t)~TIM_SR_UIF;
        s_isr_count++;
        if (s_cb != 0) {
            s_cb(timebase_now_us());
        }
    }
}
