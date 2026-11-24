/**
 * @file    boot_id.h
 * @brief   启动标识：区分“设备重启”。
 *
 * 方案（M1）：RTC 备份寄存器 BKP0R 每次启动自增 16 位计数，与 UID 低 16 位组合成 32 位 boot_id。
 *  - VDD 保持时备份域跨复位保留 → 复位可区分；
 *  - 断电后备份域可能复位（未装 VBAT）→ 计数从头开始，文档中说明该限制；
 *  - 若备份域不可访问，回退为 UID 哈希并置最高位标识“不可区分重启”。
 */
#ifndef BOOT_ID_H
#define BOOT_ID_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief boot_id 组合逻辑（纯函数，可在主机单测）：高 16 位=UID 摘要，低 16 位=启动计数。 */
static inline uint32_t boot_id_compose(uint32_t uid_lo16, uint32_t count16)
{
    return ((uid_lo16 & 0xFFFFU) << 16) | (count16 & 0xFFFFU);
}

/** @brief 初始化并返回本次启动的 boot_id。 */
uint32_t boot_id_init(void);

/** @brief 返回已初始化的 boot_id（未初始化时为 0）。 */
uint32_t boot_id_get(void);

/** @brief 最近一次 boot_id 初始化是否成功使用备份域（1=是，0=回退）。 */
uint32_t boot_id_backup_ok(void);

#ifdef __cplusplus
}
#endif

#endif /* BOOT_ID_H */
