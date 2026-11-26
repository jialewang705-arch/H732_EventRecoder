/**
 * @file    eth.c
 * @brief   M3-T0：ETH RMII + LAN8742A PHY 最小探测（不启动 lwIP）。
 *
 * 注：T1a 起 ETH 的 MSP/句柄/收包改由 `firmware/net/ethernetif.c`（ST 例子）负责，
 * 本文件不再参与构建，只保留为 T0 证据/快速 PHY 探测参考（见 2026-11-26_m3t0_evidence.md）。
 *
 * 硬件依据（NUCLEO-H723ZG / MB1364，RMII）：
 *   PA1 REF_CLK, PA2 MDIO, PC1 MDC, PA7 CRS_DV, PC4 RXD0, PC5 RXD1,
 *   PG2 RXER, PG11 TX_EN, PG13 TXD0, PB13 TXD1.
 * DMA 描述符放在 D2 SRAM1（0x30000000/0x30000080），与 ST 例子一致；
 * 当前工程未启用 D-Cache/ICache（T0 审计），因此不需要 cache 维护；
 * 若后续启用 cache，需把该区域配 non-cacheable 或做 clean/invalidate（M3-T5）。
 */
#include "eth.h"

#include <string.h>

#include "main.h"

#define ETH_RX_DESC_CNT_LOCAL 4U
#define ETH_TX_DESC_CNT_LOCAL 4U
#define ETH_RX_BUFF_LEN_LOCAL 1536U

/* T0：描述符先放普通 .bss（AXI SRAM，32 字节对齐）。当前工程未启用 D-Cache/ICache，
 * 因此 DMA 访问没有 cache 一致性问题；T1/T5 在启用 lwIP 收包、确定 D2 SRAM/MPU 属性后
 * 再用 scatter/MPU 把描述符移到 D2 SRAM（non-cacheable），并做压力验证。 */
static ETH_DMADescTypeDef s_rx_desc[ETH_RX_DESC_CNT_LOCAL] __attribute__((aligned(32)));
static ETH_DMADescTypeDef s_tx_desc[ETH_TX_DESC_CNT_LOCAL] __attribute__((aligned(32)));

static ETH_HandleTypeDef s_eth;
static uint8_t s_mac[6] = {0x02U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U};

/* HAL_ETH_Init 会调用该 MSP 回调：配 RMII GPIO + ETH/D2SRAM 时钟 */
void HAL_ETH_MspInit(ETH_HandleTypeDef *heth)
{
    GPIO_InitTypeDef gpio = {0};

    (void)heth;

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_D2SRAM1_CLK_ENABLE();

    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Alternate = GPIO_AF11_ETH;

    gpio.Pin = GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7; /* REF_CLK/MDIO/CRS_DV */
    HAL_GPIO_Init(GPIOA, &gpio);

    gpio.Pin = GPIO_PIN_13; /* TXD1 */
    HAL_GPIO_Init(GPIOB, &gpio);

    gpio.Pin = GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5; /* MDC/RXD0/RXD1 */
    HAL_GPIO_Init(GPIOC, &gpio);

    gpio.Pin = GPIO_PIN_2 | GPIO_PIN_11 | GPIO_PIN_13; /* RXER/TX_EN/TXD0 */
    HAL_GPIO_Init(GPIOG, &gpio);

    __HAL_RCC_ETH1MAC_CLK_ENABLE();
    __HAL_RCC_ETH1TX_CLK_ENABLE();
    __HAL_RCC_ETH1RX_CLK_ENABLE();
}

static uint32_t eth_read_phy(uint32_t phy, uint32_t reg, uint32_t *val)
{
    return (uint32_t)HAL_ETH_ReadPHYRegister(&s_eth, phy, reg, val);
}

uint32_t eth_t0_probe(eth_t0_info_t *out)
{
    uint32_t phy;
    uint32_t found_phy = 0xFFFFFFFFu;
    uint32_t id1 = 0U;
    uint32_t id2 = 0U;
    uint32_t bsr = 0U;
    uint32_t st = 0U;
    HAL_StatusTypeDef rc;

    if (out == 0) {
        return 1U;
    }
    (void)memset(out, 0, sizeof(*out));
    out->phy_addr = 0xFFFFFFFFu;

    s_eth.Instance = ETH;
    s_eth.Init.MACAddr = s_mac;
    s_eth.Init.MediaInterface = HAL_ETH_RMII_MODE;
    s_eth.Init.TxDesc = s_tx_desc;
    s_eth.Init.RxDesc = s_rx_desc;
    s_eth.Init.RxBuffLen = ETH_RX_BUFF_LEN_LOCAL;

    rc = HAL_ETH_Init(&s_eth);
    out->hal_rc = (uint32_t)rc;
    if (rc != HAL_OK) {
        return 0U;
    }

    /* PHY 地址扫描（NUCLEO 上 LAN8742A 通常为 0） */
    for (phy = 0U; phy < 8U; phy++) {
        if ((eth_read_phy(phy, 2U, &id1) == 0U) && (eth_read_phy(phy, 3U, &id2) == 0U)) {
            if ((id1 != 0xFFFFFFFFu) && (id1 != 0x0000FFFFu) && (id1 != 0U)) {
                found_phy = phy;
                break;
            }
        }
    }

    out->phy_addr = found_phy;
    if (found_phy == 0xFFFFFFFFu) {
        return 0U;
    }

    out->phy_id1 = id1;
    out->phy_id2 = id2;
    (void)eth_read_phy(found_phy, 1U, &bsr);
    (void)eth_read_phy(found_phy, 0x1FU, &st);
    out->bsr = bsr;
    out->lan_status = st;
    out->link_up = ((bsr & (1UL << 2)) != 0U) ? 1U : 0U;
    out->autoneg = ((bsr & (1UL << 5)) != 0U) ? 1U : 0U;

    /* LAN8742 状态寄存器 0x1F：bit2..4 = speed/duplex 编码；link down 时不解码速率 */
    if (out->link_up != 0U) {
        uint32_t code = (st >> 2) & 0x7U;
        out->speed = ((code == 2U) || (code == 6U)) ? 100U : (((code == 1U) || (code == 5U)) ? 10U : 0U);
        out->duplex = ((code == 5U) || (code == 6U)) ? 1U : 0U;
    } else {
        out->speed = 0U;
        out->duplex = 0U;
    }

    return 0U;
}

void *eth_handle(void)
{
    return &s_eth;
}
