/**
 * @file    task_export.c
 * @brief   M2-T5：导出任务——组 23,088 B 帧（44 B 头 + 960×24 B + CRC32），
 *          UART 非阻塞发送（TXE/TC 中断 + 完成信号量），超时/错误计数，归还槽位。
 *
 * 帧格式与 M1 一致（docs/PROTOCOL_M1.md）：全小端，CRC-32/MPEG-2 覆盖
 * frame[0 .. len-5]（不含最后 4 B CRC），初值 0xFFFFFFFF、无最终异或。
 *
 * 发送互斥：g_uart_tx_mutex 串行化“健康日志（阻塞 HAL_UART_Transmit）”与“帧发送”，
 * 避免日志字节插进 23 KB 帧里。
 */
#include "app_rtos_internal.h"

#include "app_uart.h"
#include "boot_id.h"
#include "crc32.h"
#include "event_window.h"
#include "frame.h"
#include "m4_drdy.h"
#include "net_task.h"

#define APP_FRAME_MAX_LEN \
    (FRAME_HEADER_SIZE + FRAME_META_SIZE + \
     ((uint32_t)EVENT_WINDOW_TOTAL_SAMPLES * FRAME_SAMPLE_SIZE) + FRAME_CRC_SIZE)

#define APP_EXPORT_MUTEX_WAIT_MS 1000U
#define APP_EXPORT_DONE_WAIT_MS  4000U /* 23,088 B @115200 ≈ 2.0 s，留 2 倍余量 */
#define APP_EXPORT_NET_WAIT_MS   5000U /* TCP 发送等待上限 */

static uint8_t s_frame[APP_FRAME_MAX_LEN];
static uint32_t s_event_id = 0U;

static uint32_t build_frame_v1(const app_export_msg_t *msg)
{
    frame_header_t hdr;
    uint32_t off;
    uint32_t crc;
    uint32_t i;

    if ((msg == 0) || (msg->records == 0) || (msg->count == 0U) ||
        (msg->count > EVENT_WINDOW_TOTAL_SAMPLES)) {
        return 0U;
    }

    hdr.version = FRAME_VERSION;
    hdr.msg_type = FRAME_TYPE_EVENT_WINDOW;
    hdr.trigger_reason = (msg->reason == 2U) ? 1U : 2U; /* 1=button, 2=uart（APP_M1_TRIG_*） */
    hdr.reserved0 = 0U;
    hdr.boot_id = boot_id_get();
    hdr.event_id = ++s_event_id;
    hdr.sample_rate_hz = 240U;
    hdr.pre_ms = 2000U;
    hdr.post_ms = 2000U;
    hdr.sample_count = (uint16_t)msg->count;
    hdr.seq_first = msg->seq_first;
    hdr.ts_first_us = msg->records[0].ts_us;
    hdr.flags = FRAME_FLAG_SYNTHETIC;
    if (msg->pre_truncated != 0U) { hdr.flags |= FRAME_FLAG_PRE_TRUNCATED; }
    if (msg->post_lost != 0U) { hdr.flags |= FRAME_FLAG_POST_LOST; }
    if (msg->reason == 2U) { hdr.flags |= FRAME_FLAG_TRIG_BUTTON; }
    else { hdr.flags |= FRAME_FLAG_TRIG_UART; }
    hdr.payload_len = (uint32_t)msg->count * FRAME_SAMPLE_SIZE;
    hdr.frame_len = frame_total_len(hdr.sample_count);

    if (frame_header_encode(&hdr, s_frame, FRAME_HEADER_SIZE) != FRAME_HEADER_SIZE) {
        return 0U;
    }

    off = FRAME_HEADER_SIZE;
    crc = crc32_mpeg2_update(0xFFFFFFFFUL, s_frame, FRAME_HEADER_SIZE);
    for (i = 0U; i < (uint32_t)msg->count; i++) {
        if (frame_sample_encode(&msg->records[i], &s_frame[off], FRAME_SAMPLE_SIZE) != FRAME_SAMPLE_SIZE) {
            return 0U;
        }
        crc = crc32_mpeg2_update(crc, &s_frame[off], FRAME_SAMPLE_SIZE);
        off += FRAME_SAMPLE_SIZE;
    }
    s_frame[off++] = (uint8_t)(crc & 0xFFU);
    s_frame[off++] = (uint8_t)((crc >> 8) & 0xFFU);
    s_frame[off++] = (uint8_t)((crc >> 16) & 0xFFU);
    s_frame[off++] = (uint8_t)((crc >> 24) & 0xFFU);

    if (off != hdr.frame_len) {
        return 0U;
    }
    return off;
}

static uint32_t build_frame_v2(const app_export_msg_t *msg)
{
    frame_header_t hdr;
    frame_sensor_meta_t meta;
    uint32_t off;
    uint32_t crc;
    uint32_t i;

    if ((msg == 0) || (msg->records == 0) || (msg->count == 0U) ||
        (msg->count > EVENT_WINDOW_TOTAL_SAMPLES)) {
        return 0U;
    }

    hdr.version = FRAME_VERSION_V2;
    hdr.msg_type = FRAME_TYPE_EVENT_WINDOW;
    hdr.trigger_reason = (msg->reason == 2U) ? 1U : 2U;
    hdr.reserved0 = 0U;
    hdr.boot_id = boot_id_get();
    hdr.event_id = ++s_event_id;
    hdr.sample_rate_hz = 240U;
    hdr.pre_ms = 2000U;
    hdr.post_ms = 2000U;
    hdr.sample_count = (uint16_t)msg->count;
    hdr.seq_first = msg->seq_first;
    hdr.ts_first_us = msg->records[0].ts_us;
    hdr.flags = FRAME_FLAG_REAL_IMU;
    if (msg->pre_truncated != 0U) { hdr.flags |= FRAME_FLAG_PRE_TRUNCATED; }
    if (msg->post_lost != 0U) { hdr.flags |= FRAME_FLAG_POST_LOST; }
    if (msg->reason == 2U) { hdr.flags |= FRAME_FLAG_TRIG_BUTTON; }
    else { hdr.flags |= FRAME_FLAG_TRIG_UART; }
    hdr.payload_len = FRAME_META_SIZE + ((uint32_t)msg->count * FRAME_SAMPLE_SIZE);
    hdr.frame_len = frame_v2_total_len(hdr.sample_count);

    meta.sensor_id = 1U;          /* LSM6DSV16X */
    meta.accel_fs_g_x100 = 400U;  /* ±4 g */
    meta.gyro_fs_dps = 500U;      /* ±500 dps */
    meta.odr_hz = 240U;
    meta.flags2 = 0U;
    meta.fifo_watermark = 0U;
    meta.reserved = 0U;

    if (frame_header_encode(&hdr, s_frame, FRAME_HEADER_SIZE) != FRAME_HEADER_SIZE) {
        return 0U;
    }
    if (frame_meta_encode(&meta, &s_frame[FRAME_HEADER_SIZE], FRAME_META_SIZE) != FRAME_META_SIZE) {
        return 0U;
    }

    off = FRAME_HEADER_SIZE + FRAME_META_SIZE;
    crc = crc32_mpeg2_update(0xFFFFFFFFUL, s_frame, off);
    for (i = 0U; i < (uint32_t)msg->count; i++) {
        if (frame_sample_encode(&msg->records[i], &s_frame[off], FRAME_SAMPLE_SIZE) != FRAME_SAMPLE_SIZE) {
            return 0U;
        }
        crc = crc32_mpeg2_update(crc, &s_frame[off], FRAME_SAMPLE_SIZE);
        off += FRAME_SAMPLE_SIZE;
    }
    s_frame[off++] = (uint8_t)(crc & 0xFFU);
    s_frame[off++] = (uint8_t)((crc >> 8) & 0xFFU);
    s_frame[off++] = (uint8_t)((crc >> 16) & 0xFFU);
    s_frame[off++] = (uint8_t)((crc >> 24) & 0xFFU);
    if (off != hdr.frame_len) {
        return 0U;
    }
    return off;
}

static uint32_t build_frame(const app_export_msg_t *msg)
{
    if (m4_drdy_publishing() != 0U) {
        return build_frame_v2(msg);
    }
    return build_frame_v1(msg);
}

void task_export(void *arg)
{
    app_export_msg_t msg;
    uint32_t len;

    (void)arg;
    for (;;) {
        if (xQueueReceive(g_q_export, &msg, pdMS_TO_TICKS(1000)) == pdPASS) {
            UBaseType_t n = uxQueueMessagesWaiting(g_q_export);
            if ((uint32_t)n > g_q_export_max) {
                g_q_export_max = (uint32_t)n;
            }
            /* 窗口完整性（T4 起的校验，保留在发送前） */
            if ((msg.count == EVENT_WINDOW_TOTAL_SAMPLES) &&
                (msg.post_lost == 0U) &&
                ((msg.seq_last - msg.seq_first) == (EVENT_WINDOW_TOTAL_SAMPLES - 1U))) {
                g_window_ok++;
            } else {
                g_window_bad++;
            }
            g_last_win_first = msg.seq_first;
            g_last_win_last = msg.seq_last;

            len = build_frame(&msg);
            if (len == 0U) {
                g_export_err++;
            } else if (net_is_connected() != 0U) {
                /* T2：有 TCP 客户端时优先走网络（与 UART 互斥，避免双发/双倍时延） */
                if (net_send_frame(s_frame, (uint16_t)len, APP_EXPORT_NET_WAIT_MS) == 0U) {
                    g_export_net_ok++;
                    g_export_ok++;
                } else {
                    g_export_net_err++;
                }
            } else if (xSemaphoreTake(g_uart_tx_mutex, pdMS_TO_TICKS(APP_EXPORT_MUTEX_WAIT_MS)) != pdTRUE) {
                g_export_timeout++;
            } else {
                if (app_uart_send_async(s_frame, (uint16_t)len) != 0U) {
                    g_export_err++;
                } else if (xSemaphoreTake(g_uart_tx_done, pdMS_TO_TICKS(APP_EXPORT_DONE_WAIT_MS)) == pdTRUE) {
                    g_export_ok++;
                } else {
                    app_uart_abort_tx();
                    g_export_timeout++;
                }
                (void)xSemaphoreGive(g_uart_tx_mutex);
            }

            g_export_done++;
            (void)xQueueSend(g_q_free_slots, &msg.slot, 0);
        }
        g_export_loops++;
    }
}
