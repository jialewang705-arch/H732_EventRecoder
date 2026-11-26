/**
 * @file    eth_irq.c
 * @brief   M3：ETH 中断入口（ST ethernetif 使用中断模式 HAL_ETH_Start_IT）。
 */
#include "main.h"
#include "stm32h7xx_hal_eth.h"

extern ETH_HandleTypeDef EthHandle;

void ETH_IRQHandler(void)
{
    HAL_ETH_IRQHandler(&EthHandle);
}
