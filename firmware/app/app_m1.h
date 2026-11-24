/**
 * @file    app_m1.h
 * @brief   M1 应用层（软件数据源 + 有限事件窗口）公共接口。
 *
 * 设计约束（见 docs/M1_PLAN.md）：
 *  - 本文件与 app_m1.c 为纯 C，不包含 HAL 头文件，便于在主机（MinGW gcc）单测；
 *  - 目标侧 HAL 相关接线放在 app_m1_port_*.c / main.c USER CODE 中（后续任务加入）；
 *  - 事件窗口与协议参数在这里集中定义，避免散落魔法数字。
 */
#ifndef APP_M1_H
#define APP_M1_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** M1 应用层版本（0x00010000 = 0.1.0），随里程碑内变更手动递增。 */
#define APP_M1_VERSION 0x00010000u

/** 合成数据源标称采样率（Hz）；实际速率需以时间戳统计为准。 */
#define APP_M1_SYNTH_RATE_HZ 240u

/** 事件窗口：触发前保留时长（ms）。 */
#define APP_M1_PRE_MS 2000u

/** 事件窗口：触发后采集时长（ms）。 */
#define APP_M1_POST_MS 2000u

/** 环形缓存容量（条）；96 KiB / 24 B = 4096。 */
#define APP_M1_RING_CAPACITY 4096u

/**
 * @brief 初始化 M1 应用层（仅初始化软件状态，不配置 HAL 外设）。
 * @note  在 main() 的外设初始化完成之后调用。
 */
void app_m1_init(void);

/**
 * @brief M1 应用层周期轮询（主循环每次调用）。
 * @note  M1 阶段为单线程：这里处理触发判定/窗口状态机/导出等，必须保持非阻塞。
 */
void app_m1_poll(void);

/** @brief 返回 APP_M1_VERSION，供启动自检与主机测试使用。 */
uint32_t app_m1_version(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_M1_H */
