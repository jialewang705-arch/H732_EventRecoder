/**
 * @file    button.c
 * @brief   B1（USER 蓝色按键）驱动：**高电平有效**，PC13 / PA0 两路焊桥映射。
 *
 * 硬件依据（MB1364 原理图 page 3 "USER BUTTON" + 2026-11-25 诊断）：
 *   - B1 一端接 VDD，另一端为 WAKEUP_KEY 网络；R64 100k 下拉到 GND；
 *   - WAKEUP_KEY 经 R74 330R 到节点（C68 100nF 到 GND），该节点经 SB51 接 PC13；
 *   - PA0 经 SB58（DNF，未贴）也可接同一节点；
 *   - 因此按键**按下 = PC13/PA0 高电平**，EXTI 应使用**上升沿**。
 *
 * 2026-11-25 之前的固件把按键当成“低有效 + 内部上拉 + 下降沿”，
 * 而外部 100k 下拉与内部上拉分压后 PC13 静止时已是高电平，按下仍为高，
 * 所以永远检测不到边沿（ISSUE-0006 的真正原因，非硬件损坏）。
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
static button_irq_hook_t s_irq_hook = 0;

void button_set_irq_hook(button_irq_hook_t hook)
{
    s_irq_hook = hook;
}

static void button_common_isr(uint32_t line_mask)
{
    if ((EXTI->PR1 & line_mask) != 0U) {
        EXTI->PR1 = line_mask; /* 写 1 清挂起 */
        s_press_events++;
        s_pending = 1U;
        if (s_irq_hook != 0) {
            s_irq_hook(); /* M2：通知 cmd 任务（钩子内调用 FreeRTOS FromISR API） */
        }
    }
}

void button_init(void)
{
    /* --- PC13：输入 + 内部下拉（外部已有 100k 下拉，双保险），EXTI13 上升沿 --- */
    GPIOC->MODER = (GPIOC->MODER & ~(3UL << 26)) | (0UL << 26);
    GPIOC->PUPDR = (GPIOC->PUPDR & ~(3UL << 26)) | (2UL << 26); /* 10 = pull-down */
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    SYSCFG->EXTICR[3] = (SYSCFG->EXTICR[3] & ~SYSCFG_EXTICR4_EXTI13) | SYSCFG_EXTICR4_EXTI13_PC;
    EXTI->IMR1 |= BUTTON_LINE_PC13;
    EXTI->RTSR1 |= BUTTON_LINE_PC13;
    EXTI->FTSR1 &= ~BUTTON_LINE_PC13;
    EXTI->PR1 = BUTTON_LINE_PC13;
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 7U, 0U);
    HAL_NVIC_ClearPendingIRQ(EXTI15_10_IRQn);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

    /* --- PA0：输入 + 内部下拉，EXTI0 上升沿（SB58 贴装时的备用路径） --- */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIOA->MODER = (GPIOA->MODER & ~(3UL << 0)) | (0UL << 0);
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(3UL << 0)) | (2UL << 0);
    SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~(0xFUL << 0)) | (0UL << 0); /* PA0 */
    EXTI->IMR1 |= BUTTON_LINE_PA0;
    EXTI->RTSR1 |= BUTTON_LINE_PA0;
    EXTI->FTSR1 &= ~BUTTON_LINE_PA0;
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
    return ((GPIOC->IDR & BUTTON_LINE_PC13) != 0U) ? 1U : 0U;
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
    /* M4-T4：PE11/EXTI11 与 PC13 共用 EXTI15_10 向量，交给 HAL 回调分发 */
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_11);
}

void EXTI0_IRQHandler(void)
{
    button_common_isr(BUTTON_LINE_PA0);
}
