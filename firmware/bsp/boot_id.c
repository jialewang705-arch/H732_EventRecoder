/**
 * @file    boot_id.c
 * @brief   boot_id：RTC 备份寄存器自增 + UID 组合。
 *
 * 注意：只使用备份寄存器（BKP0R），不启用 RTC 计数器/日历，因此不需要 CubeMX 配 RTC。
 * 访问备份域需要：
 *  - 解除备份域写保护（PWR DBP）：HAL_PWR_EnableBkUpAccess()（H7 的 PWR 无独立时钟门控）
 *  - RTC APB 时钟：__HAL_RCC_RTC_CLK_ENABLE()（实际是 RCC_APB4ENR_RTCAPBEN）
 */
#include "boot_id.h"

#include "main.h"

static uint32_t s_boot_id = 0U;
static uint32_t s_backup_ok = 0U;

uint32_t boot_id_get(void)
{
    return s_boot_id;
}

uint32_t boot_id_backup_ok(void)
{
    return s_backup_ok;
}

uint32_t boot_id_init(void)
{
    uint32_t uid_lo16;
    uint32_t count16;
    uint32_t backup_ok;

    __HAL_RCC_RTC_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();

    /* 读-改-写备份寄存器（低 16 位做启动计数） */
    count16 = (uint32_t)(RTC->BKP0R & 0xFFFFU);
    count16 = (count16 + 1U) & 0xFFFFU;
    if (count16 == 0U) {
        count16 = 1U;
    }
    RTC->BKP0R = count16;
    backup_ok = ((RTC->BKP0R & 0xFFFFU) == count16) ? 1U : 0U;

    HAL_PWR_DisableBkUpAccess();

    uid_lo16 = (uint32_t)((HAL_GetUIDw0() ^ HAL_GetUIDw1() ^ HAL_GetUIDw2()) & 0xFFFFU);
    s_boot_id = boot_id_compose(uid_lo16, count16);
    s_backup_ok = backup_ok;
    return s_boot_id;
}
