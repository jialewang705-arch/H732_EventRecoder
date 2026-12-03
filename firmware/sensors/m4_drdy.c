/**
 * @file    m4_drdy.c
 * @brief   M4-T4：DRDY/EXTI 时间戳采集（PE11，上升沿），队列+任务+时间戳环
 *
 * 约束：
 *  - ISR 只读 TIM2 时间戳、入队、更新统计；不读 I2C；
 *  - 任务只 drain 队列并写诊断时间戳环；T6 再替换为真实样本→M1 ring；
 *  - 队列满/丢样必须计数，不能静默。
 */
#include "m4_drdy.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "main.h"
#include "app_m1.h"
#include "event_record.h"
#include "lsm6dsv16x.h"
#include "ring_buffer.h"
#include "timebase.h"

#define M4_DRDY_Q_DEPTH   64U
#define M4_DRDY_RING_SIZE 256U
#define M4_DRDY_TASK_PRIO 6U
#define M4_DRDY_TASK_STACK 384U

static QueueHandle_t s_q = NULL;
static TaskHandle_t s_task = NULL;
static uint64_t s_ring[M4_DRDY_RING_SIZE];
static volatile uint32_t s_ring_wr = 0U;

static volatile uint8_t s_running = 0U;
static volatile uint8_t s_publish = 0U;
static volatile uint32_t s_seq = 0U;
static volatile uint32_t s_queued = 0U;
static volatile uint32_t s_q_drops = 0U;
static volatile uint32_t s_drained = 0U;
static volatile uint32_t s_published = 0U;
static volatile uint32_t s_read_errors = 0U;
static volatile uint32_t s_q_max = 0U;
static volatile uint64_t s_first_ts = 0U;
static volatile uint64_t s_last_ts = 0U;
static volatile uint32_t s_min_dt = 0xFFFFFFFFU;
static volatile uint32_t s_max_dt = 0U;

static void m4_drdy_task(void *arg)
{
    uint64_t ts;

    (void)arg;
    for (;;) {
        if (xQueueReceive(s_q, &ts, portMAX_DELAY) == pdPASS) {
            s_ring[s_ring_wr % M4_DRDY_RING_SIZE] = ts;
            s_ring_wr++;
            s_drained++;

            if (s_publish != 0U) {
                lsm6dsv16x_raw_t raw;
                if (lsm6dsv16x_read_raw(&raw, 50U) == 0U) {
                    event_record_t rec;
                    rec.ts_us = ts;
                    rec.sample_seq = ring_buffer_produced(app_m1_ring()) + 1U;
                    rec.ax = raw.ax;
                    rec.ay = raw.ay;
                    rec.az = raw.az;
                    rec.gx = raw.gx;
                    rec.gy = raw.gy;
                    rec.gz = raw.gz;
                    (void)ring_buffer_push(app_m1_ring(), &rec);
                    s_published++;
                } else {
                    s_read_errors++;
                }
            }
        }
    }
}

static void m4_drdy_isr(void)
{
    BaseType_t woken = pdFALSE;
    uint64_t ts;
    UBaseType_t n;

    if (s_running == 0U) {
        return;
    }

    ts = timebase_now_us();
    s_seq++;
    if (s_first_ts == 0U) {
        s_first_ts = ts;
    } else {
        uint32_t dt = (uint32_t)(ts - s_last_ts);
        if (dt < s_min_dt) {
            s_min_dt = dt;
        }
        if (dt > s_max_dt) {
            s_max_dt = dt;
        }
    }
    s_last_ts = ts;

    if (xQueueSendFromISR(s_q, &ts, &woken) == pdPASS) {
        s_queued++;
        n = uxQueueMessagesWaitingFromISR(s_q);
        if ((uint32_t)n > s_q_max) {
            s_q_max = (uint32_t)n;
        }
    } else {
        s_q_drops++;
    }
    portYIELD_FROM_ISR(woken);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_11) {
        m4_drdy_isr();
    }
}

uint32_t m4_drdy_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    if (s_q != NULL) {
        return 0U;
    }

    s_q = xQueueCreate(M4_DRDY_Q_DEPTH, sizeof(uint64_t));
    if (s_q == NULL) {
        return 1U;
    }
    if (xTaskCreate(m4_drdy_task, "drdy", M4_DRDY_TASK_STACK, NULL,
                    M4_DRDY_TASK_PRIO, &s_task) != pdPASS) {
        return 2U;
    }

    __HAL_RCC_GPIOE_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_11;
    gpio.Mode = GPIO_MODE_IT_RISING;
    gpio.Pull = GPIO_PULLDOWN;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOE, &gpio);

    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 6U, 0U);
    HAL_NVIC_ClearPendingIRQ(EXTI15_10_IRQn);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
    return 0U;
}

uint32_t m4_drdy_start(void)
{
    uint32_t rc;

    if ((s_q == NULL) || (s_task == NULL)) {
        return 1U;
    }

    rc = lsm6dsv16x_configure_default(0);
    if (rc != 0U) {
        return 2U;
    }
    rc = lsm6dsv16x_set_drdy_pulsed(1U);
    if (rc != 0U) {
        return 3U;
    }
    rc = lsm6dsv16x_enable_drdy_int1(1U);
    if (rc != 0U) {
        return 4U;
    }

    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_11);

    taskENTER_CRITICAL();
    s_seq = 0U;
    s_queued = 0U;
    s_q_drops = 0U;
    s_drained = 0U;
    s_published = 0U;
    s_read_errors = 0U;
    s_q_max = 0U;
    s_first_ts = 0U;
    s_last_ts = 0U;
    s_min_dt = 0xFFFFFFFFU;
    s_max_dt = 0U;
    s_running = 1U;
    taskEXIT_CRITICAL();
    return 0U;
}

void m4_drdy_stop(void)
{
    taskENTER_CRITICAL();
    s_running = 0U;
    taskEXIT_CRITICAL();
    (void)lsm6dsv16x_enable_drdy_int1(0U);
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_11);
}

uint32_t m4_drdy_set_publish(uint8_t enable)
{
    if ((s_q == NULL) || (s_task == NULL)) {
        return 1U;
    }
    taskENTER_CRITICAL();
    s_publish = (enable != 0U) ? 1U : 0U;
    taskEXIT_CRITICAL();
    return 0U;
}

uint8_t m4_drdy_publishing(void)
{
    return s_publish;
}

void m4_drdy_get_stats(m4_drdy_stats_t *out)
{
    if (out == NULL) {
        return;
    }
    taskENTER_CRITICAL();
    out->running = s_running;
    out->seq = s_seq;
    out->queued = s_queued;
    out->q_drops = s_q_drops;
    out->drained = s_drained;
    out->ring_written = s_ring_wr;
    out->ring_capacity = M4_DRDY_RING_SIZE;
    out->q_max = s_q_max;
    out->published = s_published;
    out->read_errors = s_read_errors;
    out->first_ts_us = s_first_ts;
    out->last_ts_us = s_last_ts;
    out->min_dt_us = s_min_dt;
    out->max_dt_us = s_max_dt;
    taskEXIT_CRITICAL();
}

void m4_drdy_debug(uint8_t *int1_ctrl, uint8_t *pe11_level, uint8_t *exti_pending)
{
    uint8_t v = 0U;

    (void)lsm6dsv16x_read_reg(LSM6DSV16X_REG_INT1_CTRL, &v, 1U, 50U);
    if (int1_ctrl != NULL) {
        *int1_ctrl = v;
    }
    if (pe11_level != NULL) {
        *pe11_level = (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_11) == GPIO_PIN_SET) ? 1U : 0U;
    }
    if (exti_pending != NULL) {
        *exti_pending = ((EXTI->PR1 & (1UL << 11)) != 0U) ? 1U : 0U;
    }
}
