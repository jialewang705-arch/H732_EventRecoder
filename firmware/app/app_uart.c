/**
 * @file    app_uart.c
 * @brief   M2：USART3 RX 中断（裸寄存器）+ 非阻塞 TX（TXE/TC 中断驱动）+ 发送互斥。
 *
 * RX：RXNE 中断读 RDR → 投 g_q_uart_rx → 通知 cmd 任务。
 * TX：T5 起不再用 HAL 阻塞发送帧；export 任务持 g_uart_tx_mutex 后调用
 *     app_uart_send_async()，在本 ISR 里按 TXE 逐字节写 TDR，最后用 TC 中断
 *     give g_uart_tx_done。健康日志仍走阻塞 HAL_UART_Transmit，但用同一把互斥锁
 *     串行化，避免日志与 23 KB 帧交错。
 */
#include "app_uart.h"
#include "app_rtos_internal.h"

#include "main.h"

extern UART_HandleTypeDef huart3;

static const uint8_t *s_tx_buf = 0;
static uint16_t s_tx_len = 0U;
static volatile uint16_t s_tx_idx = 0U;
static volatile uint8_t s_tx_active = 0U;
static volatile uint8_t s_test_stall_tc = 0U;
volatile uint32_t g_uart_test_stall_req = 0U;
volatile uint32_t g_uart_test_stall_hits = 0U;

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

void app_uart_log(const uint8_t *buf, uint16_t len)
{
    BaseType_t have_lock = pdFALSE;

    if ((buf == 0) || (len == 0U)) {
        return;
    }

    /* 调度器启动后必须与帧导出串行化；调度器未启动（初始化错误路径）则直接发 */
    if ((g_uart_tx_mutex != NULL) &&
        (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)) {
        have_lock = xSemaphoreTake(g_uart_tx_mutex, pdMS_TO_TICKS(200));
        if (have_lock != pdTRUE) {
            g_uart_log_drops++;
            return; /* 拿不到锁就丢弃这条日志，避免阻塞采集/导出 */
        }
    }

    (void)HAL_UART_Transmit(&huart3, (const uint8_t *)buf, len, 100U);

    if (have_lock == pdTRUE) {
        (void)xSemaphoreGive(g_uart_tx_mutex);
    }
}

uint32_t app_uart_send_async(const uint8_t *buf, uint16_t len)
{
    if ((buf == 0) || (len == 0U) || (s_tx_active != 0U)) {
        return 1U;
    }

    s_tx_buf = buf;
    s_tx_len = len;
    s_tx_idx = 0U;
    s_tx_active = 1U;

    __HAL_UART_DISABLE_IT(&huart3, UART_IT_TC);
    __HAL_UART_ENABLE_IT(&huart3, UART_IT_TXE);
    return 0U;
}

void app_uart_abort_tx(void)
{
    __HAL_UART_DISABLE_IT(&huart3, UART_IT_TXE);
    __HAL_UART_DISABLE_IT(&huart3, UART_IT_TC);
    s_tx_active = 0U;
    s_tx_buf = 0;
    s_tx_len = 0U;
    s_tx_idx = 0U;
}

void app_uart_test_stall_tc_once(void)
{
    s_test_stall_tc = 1U;
    g_uart_test_stall_req++;
}

void USART3_IRQHandler(void)
{
    BaseType_t woken = pdFALSE;
    uint32_t sr = huart3.Instance->ISR;
    uint8_t byte;

    /* ---- RX ---- */
    if ((sr & USART_ISR_RXNE_RXFNE) != 0U) {
        byte = (uint8_t)huart3.Instance->RDR;
        g_uart_rx_bytes++;
        if (xQueueSendFromISR(g_q_uart_rx, &byte, &woken) != pdPASS) {
            g_uart_rx_drops++;
        } else {
            UBaseType_t n = uxQueueMessagesWaitingFromISR(g_q_uart_rx);
            if ((uint32_t)n > g_q_uart_max) {
                g_q_uart_max = (uint32_t)n;
            }
        }
        vTaskNotifyGiveFromISR(g_task_cmd, &woken);
    }

    /* ---- TX（T5：非阻塞逐字节） ---- */
    if ((s_tx_active != 0U) && ((sr & USART_ISR_TXE_TXFNF) != 0U)) {
        if (s_tx_idx < s_tx_len) {
            huart3.Instance->TDR = s_tx_buf[s_tx_idx];
            s_tx_idx++;
        }
        if (s_tx_idx >= s_tx_len) {
            __HAL_UART_DISABLE_IT(&huart3, UART_IT_TXE);
            __HAL_UART_ENABLE_IT(&huart3, UART_IT_TC);
        }
    }

    if ((s_tx_active != 0U) && ((sr & USART_ISR_TC) != 0U) && (s_tx_idx >= s_tx_len)) {
        __HAL_UART_DISABLE_IT(&huart3, UART_IT_TC);
        s_tx_active = 0U;
        s_tx_buf = 0;
        s_tx_len = 0U;
        s_tx_idx = 0U;
        if (s_test_stall_tc != 0U) {
            /* M2-A5 注入：完整发完但不 give 完成信号，让 export 走 4 s 超时路径 */
            s_test_stall_tc = 0U;
            g_uart_test_stall_hits++;
        } else {
            (void)xSemaphoreGiveFromISR(g_uart_tx_done, &woken);
        }
    }

    /* ---- 错误 ---- */
    if ((sr & USART_ISR_ORE) != 0U) {
        (void)huart3.Instance->ISR;
        (void)huart3.Instance->RDR;
        g_uart_errors++;
    }

    portYIELD_FROM_ISR(woken);
}
