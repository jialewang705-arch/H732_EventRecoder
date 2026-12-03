/**
 * @file    frame.c
 * @brief   M1 帧头/样本的显式小端序列化与解析。
 */
#include "frame.h"

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void put_u64(uint8_t *p, uint64_t v)
{
    put_u32(p, (uint32_t)(v & 0xFFFFFFFFu));
    put_u32(p + 4, (uint32_t)((v >> 32) & 0xFFFFFFFFu));
}

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get_u32(const uint8_t *p)
{
    return ((uint32_t)p[0]) | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t get_u64(const uint8_t *p)
{
    return ((uint64_t)get_u32(p)) | (((uint64_t)get_u32(p + 4)) << 32);
}

uint32_t frame_header_encode(const frame_header_t *hdr, uint8_t *out, uint32_t out_len)
{
    if ((hdr == 0) || (out == 0) || (out_len < FRAME_HEADER_SIZE)) {
        return 0U;
    }
    out[0] = FRAME_MAGIC0;
    out[1] = FRAME_MAGIC1;
    out[2] = hdr->version;
    out[3] = hdr->msg_type;
    out[4] = hdr->trigger_reason;
    out[5] = hdr->reserved0;
    put_u32(out + 6, hdr->boot_id);
    put_u32(out + 10, hdr->event_id);
    put_u16(out + 14, hdr->sample_rate_hz);
    put_u16(out + 16, hdr->pre_ms);
    put_u16(out + 18, hdr->post_ms);
    put_u16(out + 20, hdr->sample_count);
    put_u32(out + 22, hdr->seq_first);
    put_u64(out + 26, hdr->ts_first_us);
    put_u16(out + 34, hdr->flags);
    put_u32(out + 36, hdr->payload_len);
    put_u32(out + 40, hdr->frame_len);
    return FRAME_HEADER_SIZE;
}

uint32_t frame_meta_encode(const frame_sensor_meta_t *meta, uint8_t *out, uint32_t out_len)
{
    if ((meta == 0) || (out == 0) || (out_len < FRAME_META_SIZE)) {
        return 0U;
    }
    put_u16(out + 0, meta->sensor_id);
    put_u16(out + 2, meta->accel_fs_g_x100);
    put_u16(out + 4, meta->gyro_fs_dps);
    put_u16(out + 6, meta->odr_hz);
    put_u16(out + 8, meta->flags2);
    put_u16(out + 10, meta->fifo_watermark);
    put_u32(out + 12, meta->reserved);
    return FRAME_META_SIZE;
}

uint32_t frame_header_decode(const uint8_t *in, uint32_t in_len, frame_header_t *hdr)
{
    if ((in == 0) || (hdr == 0)) {
        return 1U;
    }
    if (in_len < FRAME_HEADER_SIZE) {
        return 1U;
    }
    if ((in[0] != FRAME_MAGIC0) || (in[1] != FRAME_MAGIC1)) {
        return 2U;
    }
    if ((in[2] != FRAME_VERSION) || (in[3] != FRAME_TYPE_EVENT_WINDOW)) {
        return 3U;
    }
    hdr->version = in[2];
    hdr->msg_type = in[3];
    hdr->trigger_reason = in[4];
    hdr->reserved0 = in[5];
    hdr->boot_id = get_u32(in + 6);
    hdr->event_id = get_u32(in + 10);
    hdr->sample_rate_hz = get_u16(in + 14);
    hdr->pre_ms = get_u16(in + 16);
    hdr->post_ms = get_u16(in + 18);
    hdr->sample_count = get_u16(in + 20);
    hdr->seq_first = get_u32(in + 22);
    hdr->ts_first_us = get_u64(in + 26);
    hdr->flags = get_u16(in + 34);
    hdr->payload_len = get_u32(in + 36);
    hdr->frame_len = get_u32(in + 40);
    return 0U;
}

uint32_t frame_sample_encode(const event_record_t *rec, uint8_t *out, uint32_t out_len)
{
    if ((rec == 0) || (out == 0) || (out_len < FRAME_SAMPLE_SIZE)) {
        return 0U;
    }
    put_u64(out + 0, rec->ts_us);
    put_u32(out + 8, rec->sample_seq);
    put_u16(out + 12, (uint16_t)rec->ax);
    put_u16(out + 14, (uint16_t)rec->ay);
    put_u16(out + 16, (uint16_t)rec->az);
    put_u16(out + 18, (uint16_t)rec->gx);
    put_u16(out + 20, (uint16_t)rec->gy);
    put_u16(out + 22, (uint16_t)rec->gz);
    return FRAME_SAMPLE_SIZE;
}

uint32_t frame_sample_decode(const uint8_t *in, uint32_t in_len, event_record_t *rec)
{
    if ((in == 0) || (rec == 0) || (in_len < FRAME_SAMPLE_SIZE)) {
        return 1U;
    }
    rec->ts_us = get_u64(in + 0);
    rec->sample_seq = get_u32(in + 8);
    rec->ax = (int16_t)get_u16(in + 12);
    rec->ay = (int16_t)get_u16(in + 14);
    rec->az = (int16_t)get_u16(in + 16);
    rec->gx = (int16_t)get_u16(in + 18);
    rec->gy = (int16_t)get_u16(in + 20);
    rec->gz = (int16_t)get_u16(in + 22);
    return 0U;
}
