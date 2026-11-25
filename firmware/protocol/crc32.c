/**
 * @file    crc32.c
 * @brief   CRC-32/MPEG-2 实现（逐位，无查表；23 KB 帧在 192 MHz 下耗时毫秒级）。
 */
#include "crc32.h"

#define CRC32_MPEG2_POLY 0x04C11DB7UL

uint32_t crc32_mpeg2_update(uint32_t crc, const uint8_t *data, uint32_t len)
{
    uint32_t i;
    uint32_t bit;

    if ((data == 0) && (len != 0U)) {
        return crc;
    }
    for (i = 0U; i < len; i++) {
        crc ^= ((uint32_t)data[i]) << 24;
        for (bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x80000000UL) != 0U) {
                crc = (crc << 1) ^ CRC32_MPEG2_POLY;
            } else {
                crc = (crc << 1);
            }
        }
    }
    return crc;
}

uint32_t crc32_mpeg2(const uint8_t *data, uint32_t len)
{
    return crc32_mpeg2_update(0xFFFFFFFFUL, data, len);
}
