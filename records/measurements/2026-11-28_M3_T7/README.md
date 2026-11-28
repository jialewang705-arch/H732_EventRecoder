# M3-T7 测量：验收/回归（2026-11-28）

## 环境

- 主机 USB 网卡 ASIX（“以太网 2”），`192.168.1.10/24`；
- 板子 `192.168.1.50/24`，固件 `0.8.6-rtos-m3t6`；
- 直连网线。

## 结果汇总

| # | 测试 | 结果 | 证据 |
|---|---|---|---|
| A1 | PHY/link | **观察到 100M 全双工**（`NET spd=100 fd=1`，主机 100M/FD=True）；**但 A4 拔插后当前为 10M/半双工** → 见 ISSUE-0009 | `A1_health.txt`、`A1_adapter.txt`、`A4_after_5s_health.txt` |
| A2 | ping/ARP | **100/100，0% loss**；ARP `02-00-00-00-00-00` | `A2_ping_100.txt`、`A2_arp.txt` |
| A3 | TCP 帧 | **10/10**，23,088 B，CRC/seq/ts 全过；event 2..11，约 239.98 Hz | `A3_run1..10/` |
| A4 | 5 s 断链/恢复 | `net C` 1→3，L=1；ping 10/10；TCP 一帧通过（板子未复位） | `A4_baseline_health.txt`、`A4_after_5s_health.txt`、`A4_tcp/` |
| A5 | 慢消费者 30 s | 不读 30 s：连接被关闭、有界；重连帧通过；采集 240 Hz | `A5_slow/`、`A5_health.txt` |
| A6 | 10 min 长稳 | **第二次 20/20 帧通过**；第一次 0/20（板子不可达，复位后恢复）→ 见 ISSUE-0010 | `soak10/`、`soak/`、`A6_ping_600.txt` |
| A7 | M1/M2 回归 | 240 Hz、960 条、UART 帧 1/1 通过（CRC/seq/ts） | `A7_uart/` |
| A8 | 资源/可观测 | map/hex/build/flash 证据；NET 字段可解析 | `A8_*.txt`、`A8_flash.log` |

## A6 长稳细节

- **第一次** `m3_soak.py --minutes 10 --interval 30`：20 次 TCP 连接全部超时，
  `soak_serial.txt` 0 字节，ping 600 在故障窗口大量超时；板子 PC 落到 idle、无 fault；
  pyocd 复位后恢复。
- **第二次**（复位后，不并行 ping）：**20/20 帧通过**，event 7..26，CRC/seq/ts 全过，
  health 持续 240 Hz。
- 这说明“长稳可过但存在一次不可达事件”，A6 记为 **PASS（条件）**，需 ISSUE-0010 复现/定位。

## 当前 link 状态（A4 后）

```
NET ... L=1 spd=10 fd=0 C=3 ... hz=240
主机: Status Up, LinkSpeed 10 Mbps, FullDuplex False
ping 10/10、TCP 正常
```

A1 的 100M/FD 证据是 T7 开始时采集的；当前物理链路降为 10M/半双工。
这是外部 link 协商问题，不是 TCP 功能失败，但 T7 A1 不能声称“当前持续 100M 全双工”。

## 结论

- **T7：PASS（条件）**：A2/A3/A4/A5/A7/A8 通过；A1 观察到 100M 全双工但当前 10M 半双工；
  A6 第二次 10 min 长稳 20/20，但第一次出现不可达；
- 建议 **T8 tag `m3` 前**先处理/接受 ISSUE-0009、ISSUE-0010（至少决定是否把 10M 链路作为已知环境限制）。

## 文件

| 文件 | 内容 |
|---|---|
| `A1_health.txt` / `A1_adapter.txt` | 100M/FD 证据 |
| `A2_ping_100.txt` / `A2_arp.txt` | ping 100/100、ARP |
| `A3_run1..10/` | 10 帧 TCP 报告 |
| `A4_*` | 5 s 拔插基线/恢复、TCP |
| `A5_slow/` / `A5_health.txt` | 30 s 慢消费者 |
| `soak/` / `soak10/` | 第一次失败、第二次成功的 10 min soak |
| `A6_ping_600.txt` | 并行 ping 600（含故障窗口） |
| `A7_uart/` | UART 帧回归 |
| `A8_*` | map/build/hex/flash |
