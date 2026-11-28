# ISSUE-0008：ETH 描述符/RX 池放错区域导致 link up 但无 ARP/ping（T1b 临时修复，T5 正式化）

状态：**T1b 临时绕过（2026-11-28）**；T5 用 scatter/MPU 正式解决，烧录 Partial 仍未消除。

## 现象

- M3-T1b，主机 USB 网卡与 NUCLEO 直连；
- 主机网卡 link 100M、板子 `net L=1`（link 回调/链路状态正常）；
- 但主机 ARP 表没有板子 MAC，`ping 192.168.1.50` 全失败；
- 板子 `HAL_ETH_STATE_STARTED`、ErrorCode=0、DMAErrorCode=0，ETH IRQ 有计数。

## 根因

自动 scatter 把 ETH DMA 描述符/RX 池分到了不适合 ETH DMA 的区域：

| 符号 | 自动分配地址 | 问题 |
|---|---|---|
| `DMARxDscrTab` | `0x20000000`（DTCM） | ETH DMA 访问受限 |
| `DMATxDscrTab` | `0x24000000`（AXI） | 不是规划中的 ETH 缓冲区域 |
| `memp_memory_RX_POOL_base` | `0x24006898`（AXI） | 同上 |

把三者改到 D2 SRAM 后（`0x30000000/0x30000080/0x30000100`）ping/ARP 恢复。

## 当前处理（仅 T1b 验证）

`ethernetif.c` 用 `__attribute__((section(".ARM.__at_0x3000..."), aligned(32)))` 临时放 D2；
描述符由 `HAL_ETH_Init` 初始化，RX 池由 lwIP `memp_init` 初始化，因此 D2 初值不需要烧录。

**副作用**：hex 含 D2 段，Keil Flash 算法没有 D2 SRAM →
`No Algorithm found for 0x30000000..` + Partial 编程/验证。

## T5 正式修复（必须）

1. 增加 `MDK-ARM/*.sct` scatter 文件，定义：
   - Flash、DTCM、AXI 区域照旧；
   - **D2 execution region**（`0x30000000`，`UNINIT`）放
     `.RxDescripSection/.TxDescripSection/.Rx_PoolSection`（或改名后的 ETH 段）；
2. 在工程里设置 `<ScatterFile>`，替换 auto scatter；
3. 配 **MPU non-cacheable**（D2 区）；
4. 验证：hex 不含 `0x3000...` 加载段；烧录不再 Partial；map 中描述符/RX 池在 D2；
5. 复测 ping + 帧传输，并记录 cache/MPU 属性。

## 证据

`records/measurements/2026-11-28_M3_T1b/`（`ping_eth_diag2.txt`、`map_eth.txt`、`ping_20.txt`、
`link_after_d2rx.txt`）。
