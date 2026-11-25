/**
 * @file    crc32.h
 * @brief   CRC-32/MPEG-2（poly 0x04C11DB7，init 0xFFFFFFFF，不反射，xorout 0）。
 *
 * 选择理由：协议草案要求明确的 CRC 覆盖范围与测试向量；MPEG-2 参数简单、无需反射查表，
 * 便于在 MCU 与主机（Python 的 binascii.crc32 是反射版，注意不同）两边独立实现并互相校验。
 * 已知测试向量："123456789" -> 0x0376E6E7。
 */
#ifndef CRC32_H
#define CRC32_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 以 0xFFFFFFFF 为初值计算整段数据的 CRC-32/MPEG-2（无最终异或）。 */
uint32_t crc32_mpeg2(const uint8_t *data, uint32_t len);

/** @brief 增量更新：用于流式发送时边算边发，避免整帧缓冲。 */
uint32_t crc32_mpeg2_update(uint32_t crc, const uint8_t *data, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* CRC32_H */
