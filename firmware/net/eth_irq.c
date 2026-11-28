/**
 * @file    eth_irq.c
 * @brief   M3：ETH 中断入口（ST ethernetif 使用中断模式 HAL_ETH_Start_IT）。
 */
#include "main.h"
#include "stm32h7xx_hal_eth.h"

extern ETH_HandleTypeDef EthHandle;
volatile uint32_t g_eth_irq_count = 0U;

void ETH_IRQHandler(void)
{
    g_eth_irq_count++;
    HAL_ETH_IRQHandler(&EthHandle);
}
