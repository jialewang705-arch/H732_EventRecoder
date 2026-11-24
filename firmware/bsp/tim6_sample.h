/**
 * @file    tim6_sample.h
 * @brief   TIM6 240 Hz 采样节拍（直接寄存器配置，不依赖 HAL TIM 模块）。
 *
 * 分层：本模块只负责“定时到点回调”，样本内容与环缓存由 app 层决定。
 * 头文件不包含 HAL，便于主机单测分频计算（tim6_sample_calc）。
 */
#ifndef TIM6_SAMPLE_H
#define TIM6_SAMPLE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 标称采样率（Hz），与 app_m1.h 的 APP_M1_SYNTH_RATE_HZ 保持一致。 */
#define TIM6_SAMPLE_RATE_HZ 240u

/** 采样回调：在 TIM6 更新中断上下文中执行，必须短小、不可阻塞。 */
typedef void (*tim6_sample_cb_t)(uint64_t ts_us);

/**
 * @brief 由定时器输入时钟与目标频率计算 PSC/ARR（纯函数，主机可测）。
 * @param timclk_hz 定时器输入时钟（本板 96 MHz）
 * @param rate_hz   目标频率（本板 240 Hz）
 * @param[out] psc  预分频寄存器值（写入前需减 1 的规则已在此处处理）
 * @param[out] arr  自动重装寄存器值
 * @retval 0 成功；1 参数非法
 * @note  固定把计数器时钟设为 1 MHz（PSC = timclk/1MHz - 1），ARR 按 1 MHz/rate 四舍五入。
 */
static inline uint32_t tim6_sample_calc(uint32_t timclk_hz, uint32_t rate_hz,
                                        uint32_t *psc, uint32_t *arr)
{
    uint32_t p;
    uint32_t ticks;

    if ((timclk_hz < 1000000U) || (rate_hz == 0U) || (psc == 0) || (arr == 0)) {
        return 1U;
    }
    p = (timclk_hz / 1000000U) - 1U;
    ticks = (1000000U + (rate_hz / 2U)) / rate_hz; /* 四舍五入到整 tick */
    if (ticks < 2U) {
        return 1U;
    }
    *psc = p;
    *arr = ticks - 1U;
    return 0U;
}

/**
 * @brief 初始化并启动 TIM6 采样节拍。
 * @param cb 回调（不可为 NULL）
 * @retval 0 成功；1 参数/时钟非法；2 已启动或配置失败
 */
uint32_t tim6_sample_start(tim6_sample_cb_t cb);

/** @brief 停止计数（调试用）。 */
void tim6_sample_stop(void);

/** @brief 已触发的采样中断次数（诊断用）。 */
uint32_t tim6_sample_isr_count(void);

/** @brief 本模块实际使用的定时器输入时钟（Hz）。 */
uint32_t tim6_sample_timer_clock_hz(void);

/** @brief 本模块实际配置的 ARR/PSC（诊断用）。 */
uint32_t tim6_sample_arr_value(void);
uint32_t tim6_sample_psc_value(void);

#ifdef __cplusplus
}
#endif

#endif /* TIM6_SAMPLE_H */
