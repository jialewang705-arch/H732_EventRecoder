/**
 * @file    app_uart.c
 * @brief   M2-T3：USART3 RX 中断（裸寄存器）+ 命令字节入队。
 *
 * 只用 RXNE 中断接收；发送仍由健康任务的 HAL_UART_Transmit 轮询完成。
 * ISR 原则：读 RDR → 投 g_q_uart_rx → 通知 cmd 任务；错误（ORE）清标志并计数。
 */
#include "app_uart.h"
#include "app_rtos_internal.h"

#include "main.h"

extern UART_HandleTypeDef huart3;

void app_uart_rx_init(void)
{
    /* 清掉可能残留的 ORE，再打开 RXNE 中断 */
    (void)huart3.Instance->ISR;
    (void)huart3.Instance->RDR;

    __HAL_UART_ENABLE_IT(&huart3, UART_IT_RXNE);

    /* 优先级 6：数值 >= configMAX_SYSCALL_INTERRUPT_PRIORITY(5)，可调用 FromISR API */
    HAL_NVIC_SetPriority(USART3_IRQn, 6U, 0U);
    HAL_NVIC_EnableIRQ(USART3_IRQn);
}

void USART3_IRQHandler(void)
{
    BaseType_t woken = pdFALSE;
    uint32_t sr = huart3.Instance->ISR;
    uint8_t byte;

    if ((sr & USART_ISR_RXNE_RXFNE) != 0U) {
        byte = (uint8_t)huart3.Instance->RDR;
        g_uart_rx_bytes++;
        if (xQueueSendFromISR(g_q_uart_rx, &byte, &woken) != pdPASS) {
            g_uart_rx_drops++;
        }
        vTaskNotifyGiveFromISR(g_task_cmd, &woken);
    }

    if ((sr & USART_ISR_ORE) != 0U) {
        (void)huart3.Instance->ISR;
        (void)huart3.Instance->RDR;
        g_uart_errors++;
    }

    portYIELD_FROM_ISR(woken);
}
