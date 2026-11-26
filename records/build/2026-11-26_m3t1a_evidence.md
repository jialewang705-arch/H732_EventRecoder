# M3-T1a 证据：lwIP 启动 + 静态 IP netif（link down 状态）（2026-11-26）

## 目标（T1a，不依赖网线）

- 把 lwIP 2.1.2 真正启动（`tcpip_init` + netif + link 线程），配置静态 IP `192.168.1.50/24`；
- 构建/烧录/启动验证；link 因无网线为 down，属预期（T1b 等 USB-Ethernet 到货后再 ping）；
- M2 采集/窗口/导出回归不能坏。

## 实现

- `firmware/net/ethernetif.c/.h`：基于 ST `LwIP_HTTP_Server_Netconn_RTOS` 的 `ethernetif`（RMII、
  LAN8742A、零拷贝 RX、`HAL_ETH_Start_IT`），只改了 lan8742 include 路径；
- `firmware/net/net_task.c/.h`：`tcpip_init(NULL,NULL)` → `netif_add`（静态 IP/掩码/无网关）→
  `netif_set_default/up` → link 回调 → 创建 `EthLink` 线程（`ethernet_link_thread`，PHY 轮询）；
  提供 `net_get_status()`；
- `firmware/net/eth_irq.c`：`ETH_IRQHandler` → `HAL_ETH_IRQHandler(&EthHandle)`；
- `firmware/net/lwipopts.h`：`LWIP_DHCP=0`（静态 IP），其余保持 ST Netconn_RTOS 默认；
- 构建组：`M3/Eth`（LAN8742 + HAL ETH）、`M3/Net`（ethernetif/net_task/eth_irq）、
  `M3/LwIP`、`M3/RtosPort`（CMSIS-RTOS V2）；`bsp/eth.c`（T0 探针）不再参与构建，
  `net/sys_now.c` 删除（ST ethernetif 已提供 `sys_now`）。

## 构建

| 项目 | 结果 |
|---|---|
| 结果 | **0 Error 0 Warning** |
| 尺寸 | Code 72,310 / RO-data 1,258 / RW-data 248 / **ZI 246,644 B**；ROM 73,816 B |
| 固件 | hex 207,698 B，SHA256 `90DC3535A7E392B32DE6DDDA76C5539D423F0D065F94DDF39A4867D5A1A15950` |
| 烧录 | `Erase Done. Programming Done. Verify OK.` |
| 区域 | ER_IROM1 0x11F60；RW_IRAM1 0x6234（内部）；RW_IRAM2 0x36238（AXI，余量约 108 KiB 以 map 为准） |

## 板上验证（`boot_across_reset_t1a.txt`）

```
BOOT H723_EventRecorder M2 fw=0.8.1-rtos-m3t1a boot=0x65020009 bk=1 tbclk=96000000 tb_rc=0
NET init rc=0 ip=192.168.1.50 link=0
HEALTH t=0    ... heap=12624 min=12624 ...
HEALTH t=1000 ... ring p=240 ovw=0 isr=240 hz=240 | heap=12624 min=12624 | cpu=4% ...
HEALTH t=2000 ... ring p=480 ... hwм A473 C353 W473 E457 H339 I238 ...
```

- `netif_add` 成功、IP 配好；link=0（网线未接，符合预期）；
- lwIP 线程/队列占用后 FreeRTOS heap 空闲从 19,664 降到 **12,624 B**，最低值相同（无持续增长）；
- M2 采集 240 Hz、cpu 4%、窗口/导出计数正常；任务 HWM 仍有余量。

## 过程中发现的问题（重要）

1. **第一次烧录后完全无串口输出**：pyocd 抓 PC 发现停在 `_sys_open`（ARM C 库 I/O 初始化），
   根因是 lwIP `system/arch/cc.h` 的 `LWIP_PLATFORM_ASSERT` 使用 `printf`，把 **stdio/semihosting**
   拉进镜像，C 启动在 `main()` 前调用 `_sys_open` 挂住。
   - 修正：`tools/setup_m3_deps.ps1` 可复现地把 `cc.h` 的 assert 改成 **trap 循环（无 printf）**，
     并去掉临时的 `LWIP_NOASSERT`；重新构建后 map 中不再有 `__2printf/_sys_open/_sys_write` 引用；
2. T0 的 `bsp/eth.c` 与 ST `ethernetif.c` 都会定义 `HAL_ETH_MspInit`/ETH 句柄，T1a 起统一由
   `ethernetif.c` 负责，`eth.c` 仅保留作 T0 证据、不参与构建；
3. 描述符仍在默认 `.bss`（caches 未启用）；T5 再迁移 D2 SRAM + MPU/scatter 并做 cache 一致性验证。

## 限制/未完成

- **没有网线**：link 仍 down；ping/ARP、TCP 帧传输（T1b/T2）等 USB-Ethernet 到货后再验。
- `lwipopts.h` 仍是 ST 例子默认（MEM_SIZE 14 KiB、DHCP 关闭）；T2/T3 按内存/吞吐调整。
- 当前 heap 空闲 12,624 B；T2 TCP server + 数据路径需要再核对余量（必要时调 heap/栈）。
- 尚未做 TCP server；T1a 只证明 lwIP 能在我们的 RTOS/ETH 上启动。
