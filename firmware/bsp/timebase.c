/**
 * @file    timebase.c
 * @brief   TIM2 1 MHz 自由运行时间基准（直接寄存器配置，不依赖 HAL TIM 模块）。
 *
 * 为什么不用 HAL_TIM_*：
 *  - M0 生成的 HAL 配置没有启用 TIM 模块（HAL_TIM_MODULE_ENABLED 被注释）；
 *  - CubeMX 重新生成工程会按已选外设重写 stm32h7xx_hal_conf.h，手开的模块可能被关回去；
 *  - 本时间基准只需要 4 个寄存器，直接配置更简单、可复核，也不引入额外 HAL 代码。
 * 取舍见 records/decisions/ADR-0007_timer_init_in_bsp.md。
 */
#include "timebase.h"
#include "timebase_math.h"

#include "main.h"

static volatile uint32_t s_hi = 0U;
static uint32_t s_timer_clock_hz = 0U;

uint32_t timebase_timer_clock_hz(void)
{
    return s_timer_clock_hz;
}

uint32_t timebase_hi_count(void)
{
    return s_hi;
}

uint64_t timebase_now_us(void)
{
    uint32_t hi_a;
    uint32_t cnt_a;
    uint32_t hi_b;

    hi_a = s_hi;
    cnt_a = TIM2->CNT;
    hi_b = s_hi;
    if (hi_a == hi_b) {
        return timebase_compose(hi_a, cnt_a);
    }
    /* 读取期间发生了溢出：以第二次的 hi 与重读的 CNT 为准 */
    return timebase_resolve(hi_a, cnt_a, hi_b, TIM2->CNT);
}

uint32_t timebase_init(void)
{
    uint32_t pclk1;
    uint32_t hclk;
    uint32_t timclk;
    uint32_t psc;

    __HAL_RCC_TIM2_CLK_ENABLE();

    /* 定时器时钟：APB1 预分频不为 1 时，定时器时钟 = PCLK1 × 2（H7 规则） */
    pclk1 = HAL_RCC_GetPCLK1Freq();
    hclk = HAL_RCC_GetHCLKFreq();
    timclk = (pclk1 == hclk) ? pclk1 : (pclk1 * 2U);
    s_timer_clock_hz = timclk;

    if (timclk < 1000000U) {
        return 1U;
    }
    psc = (timclk / 1000000U) - 1U;

    s_hi = 0U;
    /* 停止计数后配置：1 MHz、向上计数、32 位自由运行 */
    TIM2->CR1 = 0U;
    TIM2->PSC = psc;
    TIM2->ARR = 0xFFFFFFFFU;
    TIM2->EGR = TIM_EGR_UG;        /* 立即装载 PSC/ARR */
    TIM2->SR = 0U;                 /* 清更新标志 */
    TIM2->DIER = TIM_DIER_UIE;     /* 使能更新中断（每 2^32 µs 一次） */

    HAL_NVIC_SetPriority(TIM2_IRQn, 5U, 0U);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
    HAL_NVIC_ClearPendingIRQ(TIM2_IRQn);

    TIM2->CR1 = TIM_CR1_CEN;       /* 启动计数 */

    return 0U;
}

/* TIM2 更新中断：每次 32 位计数器回绕（约 71.6 分钟）进位一次。 */
void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) != 0U) {
        TIM2->SR = (uint32_t)~TIM_SR_UIF; /* 清 UIF（写 0） */
        s_hi++;
    }
}
