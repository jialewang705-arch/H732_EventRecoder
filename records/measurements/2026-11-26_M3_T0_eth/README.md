# M3-T0 测量记录：ETH/PHY 探测（2026-11-26 10:41）

固件：`0.8.0-rtos-m3t0`，hex SHA256
`AE99B93BCA8AFDE5318CDECE1587183C34CFCB996E743A68B6F820716BD94863`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200；**未接网线**（link down 属预期）。

## 文件

| 文件 | 内容 |
|---|---|
| `boot_across_reset_t0.txt` | reset_and_halt → 开串口 → resume 抓到的完整启动输出（BOOT/ETH/HEALTH） |
| `boot_t0.txt` | 一次未跨复位的抓包（仅 HEALTH；保留作过程记录） |
| `map_rtos_t0.txt` | map 摘录：s_eth/描述符/堆/区域大小 |

## 结果

```
BOOT H723_EventRecorder M2 fw=0.8.0-rtos-m3t0 boot=0x65020007 bk=1 tbclk=96000000 tb_rc=0
ETH t0 rc=0 phy=0 id=0x00000007_0x0000C131 bsr=0x00007809 lan=0x00000040 link=0 spd=0 dup=0
```

- `HAL_ETH_Init` 返回 0；
- PHY 地址 0，ID1=0x0007、ID2=0xC131 → LAN8742A；
- BSR=0x7809、LAN8742 状态=0x40；**link=0**（网线未接），因此 speed/duplex 置 0（不误报）；
- M2 健康行：240 Hz、cpu 4%、heap 19,664 B、HWM 正常。

## 资源（map）

- `s_eth` 176 B @0x20000610；`s_rx_desc` 96 B @0x20000960；`s_tx_desc` 96 B @0x24029020（T0 临时位置）；
- RW_IRAM2 0x31084 = 200,324 B / 327,680 B，AXI 余量约 124 KiB；
- 总 ROM 38,012 B（lwIP 已编译但未初始化的部分被链接器移除）。

## 备注

- 首次尝试把描述符放 `__attribute__((section(".ARM.__at_0x30000000")))` 时，Keil 生成 D2 SRAM 加载段，
  烧录报 `No Algorithm found for 0x30000000`（Partial 编程）；T0 回退到 `.bss`，T1/T5 用 scatter/MPU 处理；
- 当前 D-Cache/I-Cache 未启用（代码审计），所以 `.bss` 描述符没有 cache 一致性问题；
- link up、PHY 速率/双工、ping/TCP 等要等 USB-Ethernet 有线连接就绪后再验。
