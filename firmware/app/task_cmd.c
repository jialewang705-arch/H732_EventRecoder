/**
 * @file    task_cmd.c
 * @brief   M2-T3：命令/触发任务——UART 命令与 B1 按键 → trigger 队列。
 *
 * 数据来源：
 *   - USART3 RXNE 中断（app_uart.c）：字节入 g_q_uart_rx，并通知本任务；
 *   - B1 EXTI 钩子（app_rtos.c）：只通知本任务，按键去抖由 button_take_press 完成。
 */
#include "app_rtos_internal.h"

#include "app_uart.h"
#include "button.h"
#include "lsm6dsv16x.h"
#include "m4_drdy.h"
#include "sensor_probe.h"
#include "timebase.h"

#define APP_TRIGGER_REASON_UART   1U
#define APP_TRIGGER_REASON_BUTTON 2U

static void send_trigger(uint8_t reason)
{
    app_trigger_msg_t msg;

    msg.reason = reason;
    if (xQueueSend(g_q_trigger, &msg, 0) != pdPASS) {
        g_trigger_drops++;
    } else {
        g_trigger_queued++;
    }
}

static void cmd_log_str(const char *s)
{
    uint16_t n = 0U;
    while ((s[n] != '\0') && (n < 120U)) {
        n++;
    }
    app_uart_log((const uint8_t *)s, n);
}

static void cmd_log_hex8(uint8_t v)
{
    static const char hex[] = "0123456789ABCDEF";
    char b[5];
    b[0] = '0';
    b[1] = 'x';
    b[2] = hex[(v >> 4) & 0x0FU];
    b[3] = hex[v & 0x0FU];
    b[4] = '\0';
    cmd_log_str(b);
}

static void cmd_log_imu(const lsm6dsv16x_info_t *info)
{
    cmd_log_str("\r\nIMU rc=");
    cmd_log_hex8((uint8_t)info->i2c_rc);
    cmd_log_str(" who=");
    cmd_log_hex8(info->who);
    cmd_log_str(" ctrl1=");
    cmd_log_hex8(info->ctrl1);
    cmd_log_str(" ctrl2=");
    cmd_log_hex8(info->ctrl2);
    cmd_log_str(" ctrl3=");
    cmd_log_hex8(info->ctrl3);
    cmd_log_str(" ok=");
    cmd_log_hex8(info->ok);
    cmd_log_str("\r\n");
}

static void cmd_log_i32(int32_t v)
{
    char b[12];
    uint32_t u;
    uint8_t i = 0U;
    uint8_t j;
    char t;

    if (v < 0) {
        cmd_log_str("-");
        u = (uint32_t)(-(v + 1)) + 1U;
    } else {
        u = (uint32_t)v;
    }
    do {
        b[i++] = (char)('0' + (u % 10U));
        u /= 10U;
    } while ((u != 0U) && (i < 11U));
    for (j = 0U; j < (i / 2U); j++) {
        t = b[j];
        b[j] = b[i - 1U - j];
        b[i - 1U - j] = t;
    }
    b[i] = '\0';
    cmd_log_str(b);
}

static void cmd_log_cfg(const lsm6dsv16x_info_t *info, uint32_t rc)
{
    cmd_log_str("\r\nCFG rc=");
    cmd_log_hex8((uint8_t)rc);
    cmd_log_str(" who=");
    cmd_log_hex8(info->who);
    cmd_log_str(" c1=");
    cmd_log_hex8(info->ctrl1);
    cmd_log_str(" c2=");
    cmd_log_hex8(info->ctrl2);
    cmd_log_str(" c3=");
    cmd_log_hex8(info->ctrl3);
    cmd_log_str(" c6=");
    cmd_log_hex8(info->ctrl6);
    cmd_log_str(" c8=");
    cmd_log_hex8(info->ctrl8);
    cmd_log_str(" ok=");
    cmd_log_hex8(info->ok);
    cmd_log_str("\r\n");
}

static void cmd_log_data(uint32_t rc, const lsm6dsv16x_raw_t *raw,
                         const lsm6dsv16x_units_t *u)
{
    cmd_log_str("\r\nDATA rc=");
    cmd_log_hex8((uint8_t)rc);
    cmd_log_str(" gx=");
    cmd_log_i32(raw->gx);
    cmd_log_str(" gy=");
    cmd_log_i32(raw->gy);
    cmd_log_str(" gz=");
    cmd_log_i32(raw->gz);
    cmd_log_str(" ax=");
    cmd_log_i32(raw->ax);
    cmd_log_str(" ay=");
    cmd_log_i32(raw->ay);
    cmd_log_str(" az=");
    cmd_log_i32(raw->az);
    cmd_log_str("\r\n  mdps=");
    cmd_log_i32(u->gx_mdps);
    cmd_log_str(",");
    cmd_log_i32(u->gy_mdps);
    cmd_log_str(",");
    cmd_log_i32(u->gz_mdps);
    cmd_log_str(" mg=");
    cmd_log_i32(u->ax_mg);
    cmd_log_str(",");
    cmd_log_i32(u->ay_mg);
    cmd_log_str(",");
    cmd_log_i32(u->az_mg);
    cmd_log_str("\r\n");
}

static void cmd_log_selftest(uint32_t rc, const lsm6dsv16x_selftest_t *st)
{
    cmd_log_str("\r\nST rc=");
    cmd_log_hex8((uint8_t)rc);
    cmd_log_str(" pass=");
    cmd_log_hex8(st->pass);
    cmd_log_str(" xl=");
    cmd_log_hex8(st->xl_pass);
    cmd_log_str(" g=");
    cmd_log_hex8(st->g_pass);
    cmd_log_str("\r\n  dmg=");
    cmd_log_i32(st->ax_mg);
    cmd_log_str(",");
    cmd_log_i32(st->ay_mg);
    cmd_log_str(",");
    cmd_log_i32(st->az_mg);
    cmd_log_str(" dmdps=");
    cmd_log_i32(st->gx_mdps);
    cmd_log_str(",");
    cmd_log_i32(st->gy_mdps);
    cmd_log_str(",");
    cmd_log_i32(st->gz_mdps);
    cmd_log_str("\r\n");
}

static void cmd_log_inj(uint32_t rc, uint32_t who_det, uint32_t nack_det, uint32_t cfg_det)
{
    cmd_log_str("\r\nINJ rc=");
    cmd_log_hex8((uint8_t)rc);
    cmd_log_str(" who_det=");
    cmd_log_hex8((uint8_t)who_det);
    cmd_log_str(" nack_det=");
    cmd_log_hex8((uint8_t)nack_det);
    cmd_log_str(" cfg_det=");
    cmd_log_hex8((uint8_t)cfg_det);
    cmd_log_str(" (0=detected)\r\n");
}

static char *drdy_append_str(char *p, const char *s)
{
    while (*s != '\0') {
        *p++ = *s++;
    }
    return p;
}

static char *drdy_append_u32(char *p, uint32_t v)
{
    char t[10];
    uint8_t n = 0U;

    do {
        t[n++] = (char)('0' + (v % 10U));
        v /= 10U;
    } while ((v != 0U) && (n < 10U));
    while (n != 0U) {
        *p++ = t[--n];
    }
    return p;
}

static void cmd_log_drdy(const m4_drdy_stats_t *st)
{
    char b[256];
    char *p = b;
    uint32_t dur_ms = 0U;
    uint32_t rate_x100 = 0U;

    if (st->last_ts_us > st->first_ts_us) {
        uint64_t dur_us = st->last_ts_us - st->first_ts_us;
        dur_ms = (uint32_t)(dur_us / 1000ULL);
        if (dur_us != 0U) {
            rate_x100 = (uint32_t)(((uint64_t)(st->seq - 1U) * 100000000ULL) / dur_us);
        }
    }

    p = drdy_append_str(p, "\r\nDRDY seq=");
    p = drdy_append_u32(p, st->seq);
    p = drdy_append_str(p, " q=");
    p = drdy_append_u32(p, st->queued);
    p = drdy_append_str(p, " drop=");
    p = drdy_append_u32(p, st->q_drops);
    p = drdy_append_str(p, " drain=");
    p = drdy_append_u32(p, st->drained);
    p = drdy_append_str(p, " ring=");
    p = drdy_append_u32(p, st->ring_written);
    p = drdy_append_str(p, "/");
    p = drdy_append_u32(p, st->ring_capacity);
    p = drdy_append_str(p, " qmax=");
    p = drdy_append_u32(p, st->q_max);
    p = drdy_append_str(p, " pub=");
    p = drdy_append_u32(p, st->published);
    p = drdy_append_str(p, " rerr=");
    p = drdy_append_u32(p, st->read_errors);
    p = drdy_append_str(p, " dur_ms=");
    p = drdy_append_u32(p, dur_ms);
    p = drdy_append_str(p, " rate_x100=");
    p = drdy_append_u32(p, rate_x100);
    p = drdy_append_str(p, " min_us=");
    p = drdy_append_u32(p, st->min_dt_us);
    p = drdy_append_str(p, " max_us=");
    p = drdy_append_u32(p, st->max_dt_us);
    p = drdy_append_str(p, "\r\n");
    app_uart_log((const uint8_t *)b, (uint16_t)(p - b));
}

void task_cmd(void *arg)
{
    uint8_t byte;

    (void)arg;
    for (;;) {
        /* 被 UART 字节或按键中断唤醒；20 ms 兜底用于去抖时间推进 */
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20));

        {
            UBaseType_t n = uxQueueMessagesWaiting(g_q_uart_rx);
            if ((uint32_t)n > g_q_uart_max) {
                g_q_uart_max = (uint32_t)n;
            }
        }

        while (xQueueReceive(g_q_uart_rx, &byte, 0) == pdPASS) {
            if (byte == (uint8_t)'T') {
                send_trigger(APP_TRIGGER_REASON_UART);
            } else if (byte == (uint8_t)'X') {
                /* M2-A5 故障注入：下一次帧发送的完成中断不唤醒 export（验证超时/恢复） */
                app_uart_test_stall_tc_once();
            } else if (byte == (uint8_t)'B') {
                /* M2 调试：软件模拟按键触发（用于 ISSUE-0007 对照，不改物理按键路径） */
                send_trigger(APP_TRIGGER_REASON_BUTTON);
            } else if (byte == (uint8_t)'P') {
                /* M4-T0B：临时 RB I2C/WHO_AM_I 探测 */
                sensor_probe_run();
            } else if (byte == (uint8_t)'I') {
                /* M4-T1：正式 HAL I2C 驱动 WHO/复位/寄存器探测 */
                lsm6dsv16x_info_t info;
                uint32_t rc = lsm6dsv16x_probe(&info);
                cmd_log_imu(&info);
                (void)rc;
            } else if (byte == (uint8_t)'C') {
                /* M4-T2：配置 240 Hz/±4 g/±500 dps 并回读 */
                lsm6dsv16x_info_t info;
                uint32_t rc = lsm6dsv16x_configure_default(&info);
                cmd_log_cfg(&info, rc);
            } else if (byte == (uint8_t)'D') {
                /* M4-T2：读一组原始样本并换算 */
                lsm6dsv16x_raw_t raw = {0};
                lsm6dsv16x_units_t units = {0};
                uint32_t rc = lsm6dsv16x_read_units(&raw, &units, 50U);
                cmd_log_data(rc, &raw, &units);
            } else if (byte == (uint8_t)'F') {
                /* M4-T3：数据手册自测（正号 ST，静止） */
                lsm6dsv16x_selftest_t st;
                uint32_t rc = lsm6dsv16x_selftest(&st);
                cmd_log_selftest(rc, &st);
            } else if (byte == (uint8_t)'E') {
                /* M4-T3：失败注入（错 WHO/无设备 NACK/错配置） */
                uint32_t who_det = 1U;
                uint32_t nack_det = 1U;
                uint32_t cfg_det = 1U;
                uint32_t rc = lsm6dsv16x_failure_injection(&who_det, &nack_det, &cfg_det);
                cmd_log_inj(rc, who_det, nack_det, cfg_det);
            } else if (byte == (uint8_t)'G') {
                /* M4-T4：开始 DRDY 接收 */
                uint32_t rc = m4_drdy_start();
                cmd_log_str("\r\nDRDY start rc=");
                cmd_log_hex8((uint8_t)rc);
                cmd_log_str("\r\n");
            } else if (byte == (uint8_t)'H') {
                /* M4-T4：停止并打印 DRDY 统计 */
                m4_drdy_stats_t st;
                m4_drdy_stop();
                m4_drdy_get_stats(&st);
                cmd_log_drdy(&st);
            } else if (byte == (uint8_t)'K') {
                /* M4-T4：不停止，打印运行中 DRDY 统计（长时间测试用） */
                m4_drdy_stats_t st;
                m4_drdy_get_stats(&st);
                cmd_log_drdy(&st);
            } else if (byte == (uint8_t)'J') {
                /* M4-T4 调试：INT1_CTRL / PE11 / EXTI pending */
                uint8_t int1 = 0U;
                uint8_t pe11 = 0U;
                uint8_t pend = 0U;
                m4_drdy_debug(&int1, &pe11, &pend);
                cmd_log_str("\r\nDRDY dbg int1_ctrl=");
                cmd_log_hex8(int1);
                cmd_log_str(" pe11=");
                cmd_log_hex8(pe11);
                cmd_log_str(" exti_pend=");
                cmd_log_hex8(pend);
                cmd_log_str("\r\n");
            } else if (byte == (uint8_t)'R') {
                /* M4-T6：切真实源（DRDY 样本→M1 ring） */
                uint32_t rc;
                (void)m4_drdy_set_publish(0U);
                rc = m4_drdy_start();
                vTaskDelay(pdMS_TO_TICKS(30));
                (void)xQueueReset(g_q_sample_ts);
                (void)m4_drdy_set_publish(1U);
                cmd_log_str("\r\nREAL start rc=");
                cmd_log_hex8((uint8_t)rc);
                cmd_log_str(" src=lsm6dsv16x\r\n");
            } else if (byte == (uint8_t)'S') {
                /* M4-T6：回合成源 */
                (void)m4_drdy_set_publish(0U);
                m4_drdy_stop();
                cmd_log_str("\r\nREAL stop src=synthetic\r\n");
            }
            /* 其他字节暂忽略 */
        }

        if (button_take_press(timebase_now_us()) != 0U) {
            send_trigger(APP_TRIGGER_REASON_BUTTON);
        }

        g_cmd_loops++;
    }
}
