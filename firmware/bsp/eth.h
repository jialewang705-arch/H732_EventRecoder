/**
 * @file    eth.h
 * @brief   M3-T0：以太网硬件最小验证（ETH MAC/DMA + LAN8742A PHY ID/link）。
 *
 * 本文件只做硬件层探测：初始化 ETH 外设、通过 MDIO 读 PHY ID / BSR / LAN8742 状态；
 * lwIP netif 与收发在 T1+ 接入。
 */
#ifndef ETH_H
#define ETH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint32_t hal_rc;     /**< HAL_ETH_Init 返回码（HAL_OK=0） */
    uint32_t phy_addr;   /**< 读到的 PHY 地址（0..31；0xFFFFFFFF=未找到） */
    uint32_t phy_id1;    /**< PHY ID1（寄存器 2） */
    uint32_t phy_id2;    /**< PHY ID2（寄存器 3） */
    uint32_t bsr;        /**< PHY BSR（寄存器 1） */
    uint32_t lan_status; /**< LAN8742 状态（寄存器 0x1F） */
    uint32_t link_up;    /**< 1=link up（BSR bit2） */
    uint32_t autoneg;    /**< 1=autoneg complete（BSR bit5） */
    uint32_t speed;      /**< LAN8742 状态解码：0=未知/10M/100M（见实现） */
    uint32_t duplex;     /**< 0=未知/半双工，1=全双工 */
} eth_t0_info_t;

/** @brief M3-T0 探测：ETH 初始化 + PHY ID/link。返回 0 表示探测流程完成（不要求 link up）。 */
uint32_t eth_t0_probe(eth_t0_info_t *out);

/** @brief ETH 句柄（T1 netif 复用；T0 仅内部使用）。 */
void *eth_handle(void);

#ifdef __cplusplus
}
#endif

#endif /* ETH_H */
