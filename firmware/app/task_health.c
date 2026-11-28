/**
 * @file    task_health.c
 * @brief   M2-T6：健康监测任务（每秒一行，整行一次性发送，避免与帧导出交错）。
 *
 * 指标定义（避免误读）：
 *  - cpu：FreeRTOS runtime stats（DWT CYCCNT）计算的“非 idle 任务时间占比”。
 *    ISR 时间会被 FreeRTOS 计入被打断的任务（通常是 idle），因此它不是精确的 CPU/ISR 占用；
 *    只用于趋势参考，导出期间 ISR 负载不会完整反映在这个数字里。
 *  - hz：相邻两次 HEALTH 之间的 ring produced 差值按实际 tick 换算，不是固定 1 s 假设。
 *  - 队列 max：生产者侧（ISR 用 FromISR API）采样的近似高水位；FreeRTOS 10.3.1 无队列高水位 API。
 *  - logdrop：导出 23 KB 帧期间健康日志等不到发送锁而丢弃的次数（按设计）。
 */
#include "app_rtos_internal.h"

#include <string.h>

#include "main.h"
#include "app_m1.h"
#include "app_uart.h"
#include "button.h"
#include "net_task.h"
#include "stm32h7xx_hal_eth.h"

extern ETH_HandleTypeDef EthHandle;
extern volatile uint32_t g_eth_irq_count;
extern volatile uint32_t g_eth_rx_cb_count;
extern volatile uint32_t g_eth_tx_cb_count;
extern volatile uint32_t g_eth_err_cb_count;
extern volatile uint32_t g_eth_rx_frames;
extern volatile uint32_t g_eth_tx_frames;
extern volatile uint32_t g_eth_tx_err;
extern volatile uint32_t g_eth_input_calls;

#define HEALTH_LINE_MAX 640U

static char s_line[HEALTH_LINE_MAX];
static uint32_t s_len;

/* 不让编译器把字符串/数字追加函数内联到每个调用点（否则代码体积会爆） */
static void hl_reset(void) __attribute__((noinline));
static void hl_str(const char *s) __attribute__((noinline));
static void hl_u32(uint32_t v) __attribute__((noinline));

static void hl_reset(void)
{
    s_len = 0U;
    s_line[0] = '\0';
}

static void hl_str(const char *s)
{
    while ((*s != '\0') && (s_len < (HEALTH_LINE_MAX - 1U))) {
        s_line[s_len++] = *s++;
    }
    s_line[s_len] = '\0';
}

static void hl_u32(uint32_t v)
{
    char buf[11];
    uint32_t pos = sizeof(buf) - 1U;
    buf[pos] = '\0';
    do {
        buf[--pos] = (char)('0' + (v % 10U));
        v /= 10U;
    } while (v != 0U);
    hl_str(&buf[pos]);
}

static char task_state_char(TaskHandle_t task)
{
    switch (eTaskGetState(task)) {
        case eRunning:   return 'R';
        case eReady:     return 'r';
        case eBlocked:   return 'B';
        case eSuspended: return 'S';
        case eDeleted:   return 'D';
        default:         return '?';
    }
}

void task_health(void *arg)
{
    TickType_t last_wake;
    uint32_t led = 0U;
    uint32_t prev_produced = 0U;
    uint32_t prev_idle_rt = 0U;
    uint32_t prev_total_rt = 0U;
    TickType_t prev_tick = 0U;
    uint32_t cpu_last = 0U;
    uint8_t first = 1U;
    app_m1_src_stats_t src;
    net_status_t net;
    char states[8];

    (void)arg;
    last_wake = xTaskGetTickCount();
    prev_tick = last_wake;

    for (;;) {
        uint32_t cpu_pct;
        uint32_t rate_hz = 0U;
        TickType_t now_tick;
        TickType_t dt_ticks;
        uint32_t dt_ms;
        uint32_t idle_rt_now;
        uint32_t total_rt_now;
        uint32_t d_idle = 0U;
        uint32_t d_total = 0U;

        led ^= 1U;
        HAL_GPIO_WritePin(LD1_GREEN_GPIO_Port, LD1_GREEN_Pin,
                          (led != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        app_m1_get_src_stats(&src);
        net_get_status(&net);

        now_tick = xTaskGetTickCount();
        dt_ticks = now_tick - prev_tick;
        dt_ms = (uint32_t)dt_ticks; /* 1 tick = 1 ms */

        idle_rt_now = ulTaskGetIdleRunTimeCounter();
        total_rt_now = rtos_run_time_get();
        cpu_pct = cpu_last;
        if ((first == 0U) && (dt_ms >= 500U)) {
            d_idle = idle_rt_now - prev_idle_rt;
            d_total = total_rt_now - prev_total_rt;
            if (d_total != 0U) {
                cpu_pct = (uint32_t)(100ULL - ((100ULL * (uint64_t)d_idle) / (uint64_t)d_total));
                cpu_last = cpu_pct;
            }
            rate_hz = (uint32_t)(((uint64_t)(src.produced - prev_produced) * 1000ULL) /
                                 (uint64_t)dt_ms);
        }
        prev_idle_rt = idle_rt_now;
        prev_total_rt = total_rt_now;
        prev_produced = src.produced;
        prev_tick = now_tick;
        first = 0U;

        states[0] = task_state_char(g_task_acq);
        states[1] = task_state_char(g_task_cmd);
        states[2] = task_state_char(g_task_window);
        states[3] = task_state_char(g_task_export);
        states[4] = task_state_char(g_task_health);
        states[5] = '\0';

        hl_reset();
        hl_str("HEALTH t=");
        hl_u32((uint32_t)now_tick);
        hl_str(" hal=");
        hl_u32((uint32_t)HAL_GetTick());
        hl_str(" dt=");
        hl_u32(dt_ms);
        hl_str("ms cpu=");
        hl_u32(cpu_pct);
        hl_str("% rt i=");
        hl_u32(d_idle);
        hl_str(" t=");
        hl_u32(d_total);
        hl_str(" heap=");
        hl_u32((uint32_t)xPortGetFreeHeapSize());
        hl_str(" min=");
        hl_u32((uint32_t)xPortGetMinimumEverFreeHeapSize());

        hl_str(" | hwm A");
        hl_u32((uint32_t)uxTaskGetStackHighWaterMark(g_task_acq));
        hl_str(" C");
        hl_u32((uint32_t)uxTaskGetStackHighWaterMark(g_task_cmd));
        hl_str(" W");
        hl_u32((uint32_t)uxTaskGetStackHighWaterMark(g_task_window));
        hl_str(" E");
        hl_u32((uint32_t)uxTaskGetStackHighWaterMark(g_task_export));
        hl_str(" H");
        hl_u32((uint32_t)uxTaskGetStackHighWaterMark(NULL));
        hl_str(" I");
        hl_u32((uint32_t)uxTaskGetStackHighWaterMark(xTaskGetIdleTaskHandle()));

        hl_str(" | ring p=");
        hl_u32(src.produced);
        hl_str(" ovw=");
        hl_u32(src.overwritten);
        hl_str(" isr=");
        hl_u32(src.isr_count);
        hl_str(" hz=");
        hl_u32(rate_hz);

        hl_str(" | q smp=");
        hl_u32((uint32_t)uxQueueMessagesWaiting(g_q_sample_ts));
        hl_str("/");
        hl_u32(g_q_sample_max);
        hl_str(" uart=");
        hl_u32((uint32_t)uxQueueMessagesWaiting(g_q_uart_rx));
        hl_str("/");
        hl_u32(g_q_uart_max);
        hl_str(" trig=");
        hl_u32((uint32_t)uxQueueMessagesWaiting(g_q_trigger));
        hl_str("/");
        hl_u32(g_q_trigger_max);
        hl_str(" exp=");
        hl_u32((uint32_t)uxQueueMessagesWaiting(g_q_export));
        hl_str("/");
        hl_u32(g_q_export_max);
        hl_str(" free=");
        hl_u32((uint32_t)uxQueueMessagesWaiting(g_q_free_slots));

        hl_str(" | trig q=");
        hl_u32(g_trigger_queued);
        hl_str(" rx=");
        hl_u32(g_trigger_rx);
        hl_str(" drop=");
        hl_u32(g_trigger_drops);
        hl_str(" | uart b=");
        hl_u32(g_uart_rx_bytes);
        hl_str(" drop=");
        hl_u32(g_uart_rx_drops);
        hl_str(" err=");
        hl_u32(g_uart_errors);
        hl_str(" btn=");
        hl_u32(button_press_count());
        hl_str(" inj=");
        hl_u32(g_uart_test_stall_req);
        hl_str("/");
        hl_u32(g_uart_test_stall_hits);

        hl_str(" | win rd=");
        hl_u32(g_window_ready);
        hl_str(" ok=");
        hl_u32(g_window_ok);
        hl_str(" bad=");
        hl_u32(g_window_bad);
        hl_str(" drop=");
        hl_u32(g_window_drop);

        hl_str(" | exp done=");
        hl_u32(g_export_done);
        hl_str(" ok=");
        hl_u32(g_export_ok);
        hl_str(" to=");
        hl_u32(g_export_timeout);
        hl_str(" nok=");
        hl_u32(g_export_net_ok);
        hl_str(" nerr=");
        hl_u32(g_export_net_err);
        hl_str(" err=");
        hl_u32(g_export_err);
        hl_str(" logdrop=");
        hl_u32(g_uart_log_drops);
        hl_str(" last=");
        hl_u32(g_last_win_first);
        hl_str("-");
        hl_u32(g_last_win_last);

        hl_str(" | net L=");
        hl_u32(net.link_up);
        hl_str(" C=");
        hl_u32(net.link_changes);
        hl_str(" rc=");
        hl_u32(net.init_rc);
        hl_str(" ip=");
        hl_u32(net.ip[0]);
        hl_str(".");
        hl_u32(net.ip[1]);
        hl_str(".");
        hl_u32(net.ip[2]);
        hl_str(".");
        hl_u32(net.ip[3]);
        hl_str(" eth=");
        hl_u32((uint32_t)EthHandle.gState);
        hl_str("/");
        hl_u32(EthHandle.ErrorCode);
        hl_str("/");
        hl_u32(EthHandle.DMAErrorCode);
        hl_str(" srv=");
        hl_u32(net.srv_ready);
        hl_str(" conn=");
        hl_u32(net.connected);
        hl_str(" ntx=");
        hl_u32(net.tx_ok);
        hl_str("/");
        hl_u32(net.tx_err);
        hl_str("/");
        hl_u32(net.tx_timeout);
        hl_str(" irq=");
        hl_u32(g_eth_irq_count);
        hl_str(" rx=");
        hl_u32(g_eth_rx_cb_count);
        hl_str(" tx=");
        hl_u32(g_eth_tx_cb_count);
        hl_str(" rf=");
        hl_u32(g_eth_rx_frames);
        hl_str(" tf=");
        hl_u32(g_eth_tx_frames);
        hl_str(" te=");
        hl_u32(g_eth_tx_err);
        hl_str(" in=");
        hl_u32(g_eth_input_calls);
        hl_str(" ee=");
        hl_u32(g_eth_err_cb_count);

        hl_str(" | st=");
        hl_str(states);
        hl_str(" acq=");
        hl_u32(g_acq_loops);
        hl_str(" cmd=");
        hl_u32(g_cmd_loops);
        hl_str(" win=");
        hl_u32(g_window_loops);
        hl_str(" exp=");
        hl_u32(g_export_loops);
        hl_str(" led=");
        hl_u32(led);
        hl_str("\r\n");

        app_uart_log((const uint8_t *)s_line, (uint16_t)s_len);

        /* T6：网络健康行（与 HEALTH 解耦，避免主行超过 640 B）。 */
        s_len = 0U;
        s_line[0] = '\0';
        hl_str("NET t=");
        hl_u32((uint32_t)now_tick);
        hl_str(" L=");
        hl_u32(net.link_up);
        hl_str(" spd=");
        hl_u32(net.link_speed_mbps);
        hl_str(" fd=");
        hl_u32(net.full_duplex);
        hl_str(" C=");
        hl_u32(net.link_changes);
        hl_str(" ip=");
        hl_u32(net.ip[0]);
        hl_str(".");
        hl_u32(net.ip[1]);
        hl_str(".");
        hl_u32(net.ip[2]);
        hl_str(".");
        hl_u32(net.ip[3]);
        hl_str(" srv=");
        hl_u32(net.srv_ready);
        hl_str(" conn=");
        hl_u32(net.connected);
        hl_str(" acc=");
        hl_u32(net.conn_total);
        hl_str(" cls=");
        hl_u32(net.conn_closed);
        hl_str(" aerr=");
        hl_u32(net.accept_err);
        hl_str(" ntx=");
        hl_u32(net.tx_ok);
        hl_str("/");
        hl_u32(net.tx_err);
        hl_str("/");
        hl_u32(net.tx_timeout);
        hl_str(" nerr=");
        hl_u32(g_export_net_err);
        hl_str(" tdrop=");
        hl_u32(net.tx_drop);
        hl_str(" txb=");
        hl_u32(net.tx_bytes);
        hl_str(" rxb=");
        hl_u32(net.rx_bytes);
        hl_str(" eth=");
        hl_u32((uint32_t)EthHandle.gState);
        hl_str("/");
        hl_u32(EthHandle.ErrorCode);
        hl_str("/");
        hl_u32(EthHandle.DMAErrorCode);
        hl_str(" irq=");
        hl_u32(g_eth_irq_count);
        hl_str(" rf=");
        hl_u32(g_eth_rx_frames);
        hl_str(" rdrop=");
        hl_u32(net.eth_rx_drop);
        hl_str(" tf=");
        hl_u32(g_eth_tx_frames);
        hl_str(" te=");
        hl_u32(g_eth_tx_err);
        hl_str(" in=");
        hl_u32(g_eth_input_calls);
        hl_str(" ee=");
        hl_u32(g_eth_err_cb_count);
        hl_str(" hz=");
        hl_u32(rate_hz);
        hl_str(" heap=");
        hl_u32((uint32_t)xPortGetFreeHeapSize());
        hl_str("\r\n");
        app_uart_log((const uint8_t *)s_line, (uint16_t)s_len);

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1000U));
    }
}
