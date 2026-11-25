/*
 * test_frame.c - M1-T5 host tests: CRC-32/MPEG-2 and frame header/sample codec.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "crc32.h"
#include "frame.h"
#include "event_record.h"

static int failures = 0;

#define CHECK(name, cond)                                        \
    do {                                                         \
        if (!(cond)) {                                           \
            fprintf(stderr, "FAIL %s\n", name);                  \
            failures++;                                          \
        } else {                                                 \
            printf("ok   %s\n", name);                           \
        }                                                        \
    } while (0)

int main(void)
{
    /* ---- CRC-32/MPEG-2 已知向量 ---- */
    {
        const uint8_t vec[] = "123456789";
        uint32_t c = crc32_mpeg2(vec, 9U);
        CHECK("crc32('123456789')==0x0376E6E7", c == 0x0376E6E7UL);
        CHECK("crc32 empty==0xFFFFFFFF", crc32_mpeg2(vec, 0U) == 0xFFFFFFFFUL);
        CHECK("crc32 incremental==one-shot",
              crc32_mpeg2_update(crc32_mpeg2_update(0xFFFFFFFFUL, vec, 4U), vec + 4, 5U) == c);
    }

    /* ---- 帧头编码/解码 ---- */
    {
        frame_header_t h;
        frame_header_t d;
        uint8_t buf[FRAME_HEADER_SIZE];

        memset(&h, 0, sizeof(h));
        h.version = FRAME_VERSION;
        h.msg_type = FRAME_TYPE_EVENT_WINDOW;
        h.trigger_reason = 2U;
        h.boot_id = 0x11223344UL;
        h.event_id = 7U;
        h.sample_rate_hz = 240U;
        h.pre_ms = 2000U;
        h.post_ms = 2000U;
        h.sample_count = 960U;
        h.seq_first = 0xAABBCCDDUL;
        h.ts_first_us = 0x1122334455667788ULL;
        h.flags = FRAME_FLAG_SYNTHETIC | FRAME_FLAG_TRIG_UART;
        h.payload_len = 960U * FRAME_SAMPLE_SIZE;
        h.frame_len = frame_total_len(960U);

        CHECK("header encode size", frame_header_encode(&h, buf, sizeof(buf)) == FRAME_HEADER_SIZE);
        CHECK("magic bytes", buf[0] == 'E' && buf[1] == 'R');
        CHECK("little-endian boot_id", buf[6] == 0x44 && buf[7] == 0x33 && buf[8] == 0x22 && buf[9] == 0x11);
        CHECK("frame_len==44+960*24+4", h.frame_len == (44U + 960U * 24U + 4U));

        memset(&d, 0, sizeof(d));
        CHECK("header decode rc", frame_header_decode(buf, sizeof(buf), &d) == 0U);
        CHECK("decode boot_id", d.boot_id == h.boot_id);
        CHECK("decode event_id", d.event_id == h.event_id);
        CHECK("decode sample_count", d.sample_count == h.sample_count);
        CHECK("decode ts_first", d.ts_first_us == h.ts_first_us);
        CHECK("decode flags", d.flags == h.flags);
        CHECK("decode frame_len", d.frame_len == h.frame_len);
        CHECK("decode trigger_reason", d.trigger_reason == 2U);

        CHECK("reject short header", frame_header_decode(buf, 10U, &d) == 1U);
        buf[0] = 0x00;
        CHECK("reject bad magic", frame_header_decode(buf, sizeof(buf), &d) == 2U);
        buf[0] = 'E';
        buf[2] = 0x09;
        CHECK("reject bad version", frame_header_decode(buf, sizeof(buf), &d) == 3U);
    }

    /* ---- 样本编码/解码（含负数与 64 位时间戳） ---- */
    {
        event_record_t r;
        event_record_t d;
        uint8_t sbuf[FRAME_SAMPLE_SIZE];

        memset(&r, 0, sizeof(r));
        r.ts_us = 0x1122334455667788ULL;
        r.sample_seq = 0xDEADBEEFUL;
        r.ax = -1;
        r.ay = 1234;
        r.az = -32768;
        r.gx = 32767;
        r.gy = 0;
        r.gz = -42;

        CHECK("sample encode size", frame_sample_encode(&r, sbuf, sizeof(sbuf)) == FRAME_SAMPLE_SIZE);
        CHECK("sample ts LE first byte", sbuf[0] == 0x88 && sbuf[7] == 0x11);
        CHECK("sample ax LE", sbuf[12] == 0xFF && sbuf[13] == 0xFF);

        memset(&d, 0, sizeof(d));
        CHECK("sample decode rc", frame_sample_decode(sbuf, sizeof(sbuf), &d) == 0U);
        CHECK("sample roundtrip ts", d.ts_us == r.ts_us);
        CHECK("sample roundtrip seq", d.sample_seq == r.sample_seq);
        CHECK("sample roundtrip ax", d.ax == r.ax);
        CHECK("sample roundtrip az", d.az == r.az);
        CHECK("sample roundtrip gx", d.gx == r.gx);
        CHECK("sample roundtrip gz", d.gz == r.gz);
    }

    if (failures != 0) {
        fprintf(stderr, "FRAME TESTS FAILED (%d)\n", failures);
        return 1;
    }
    printf("FRAME TESTS PASSED\n");
    return 0;
}
