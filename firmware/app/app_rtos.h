/**
 * @file    app_rtos.h
 * @brief   M2：FreeRTOS 初始化与启动（T0 最小任务版）。
 */
#ifndef APP_RTOS_H
#define APP_RTOS_H

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 创建 M2 任务/队列（T0 只创建心跳任务）。在启动调度器前调用。 */
void app_rtos_init(void);

/** @brief 启动 FreeRTOS 调度器（正常情况下不返回）。 */
void app_rtos_start(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_RTOS_H */
