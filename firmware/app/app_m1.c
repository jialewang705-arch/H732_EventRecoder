/**
 * @file    app_m1.c
 * @brief   M1 应用层骨架（T0 脚手架）。
 *
 * 当前只提供版本与空实现，用于验证：
 *   1) 自定义源码目录能被 Keil 工程（经 tools/sync_keil_sources.ps1 注入）编译；
 *   2) 同一份纯 C 代码能在主机用 MinGW gcc 编译并跑测试。
 * 后续任务（T1/T2/T3/T4/T5）在此文件或新模块中填充具体逻辑。
 */
#include "app_m1.h"

void app_m1_init(void)
{
    /* TODO(M1-T1..T4): 初始化时间基准、环缓存、窗口状态机。 */
}

void app_m1_poll(void)
{
    /* TODO(M1-T4): 触发判定、窗口状态机推进、导出。 */
}

uint32_t app_m1_version(void)
{
    return APP_M1_VERSION;
}
