/**
 * @file    sys_now.c
 * @brief   M3：lwIP 的 sys_now() 实现（lwIP 在 NO_SYS=0 下也引用它做超时基准）。
 */
#include "main.h"

uint32_t sys_now(void)
{
    return HAL_GetTick();
}
