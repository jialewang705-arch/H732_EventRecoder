/**
 * @file    m4_drdy.h
 * @brief   M4-T4：LSM6DSV16X INT1/DRDY → PE11/EXTI11 → 时间戳队列/任务/时间戳环
 *
 * 引脚：RC INT1 -> PE11 / CN10-6 (D5)。
 * 说明：本模块用于 T4 验证 DRDY 节拍/时间戳/队列；T6 再把真实样本接入 M1 ring。
 */
#ifndef M4_DRDY_H
#define M4_DRDY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint8_t  running;
    uint32_t seq;          /**< ISR 次数（DRDY 边沿数） */
    uint32_t queued;       /**< 成功入队 */
    uint32_t q_drops;      /**< 队列满/失败 */
    uint32_t drained;      /**< 任务取走 */
    uint32_t ring_written; /**< 写入时间戳环次数 */
    uint32_t ring_capacity;
    uint32_t q_max;
    uint32_t published;    /**< T6：真实样本写入 M1 ring 次数 */
    uint32_t read_errors;  /**< T6：DRDY 后读 I2C 失败次数 */
    uint64_t first_ts_us;
    uint64_t last_ts_us;
    uint32_t min_dt_us;
    uint32_t max_dt_us;
} m4_drdy_stats_t;

/** @brief 初始化 GPIO/EXTI/队列/任务（在调度器启动前调用）。 */
uint32_t m4_drdy_init(void);

/** @brief 配置传感器 INT1 DRDY，清零统计并开始接收。 */
uint32_t m4_drdy_start(void);

/** @brief 停止接收（关闭传感器 INT1 路由），保留统计。 */
void m4_drdy_stop(void);

/** @brief T6：DRDY 后读取真实样本并写入 M1 ring（0=仅时间戳诊断）。 */
uint32_t m4_drdy_set_publish(uint8_t enable);

/** @brief T6：当前是否在向 M1 ring 发布真实样本。 */
uint8_t m4_drdy_publishing(void);

/** @brief 取统计快照。 */
void m4_drdy_get_stats(m4_drdy_stats_t *out);

/** @brief T4 调试：读 INT1_CTRL、PE11 电平、EXTI11 pending。 */
void m4_drdy_debug(uint8_t *int1_ctrl, uint8_t *pe11_level, uint8_t *exti_pending);

#ifdef __cplusplus
}
#endif

#endif /* M4_DRDY_H */
