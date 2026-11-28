# ISSUE-0009：物理 link 从 100M 全双工降为 10M 半双工（已关闭）

状态：**已关闭（2026-11-28 T7 复验）**：重新插紧网线 + reset 后恢复
**100 Mbps / FullDuplex True**、板子 `NET spd=100 fd=1`；ping 20/20、TCP 通过、
10 min soak 20/20；原 10M/半双工记录保留。

## 现象

- T7 开始时（`A1_health.txt`、`A1_adapter.txt`）：
  - 板子 `NET ... spd=100 fd=1 L=1`；
  - 主机网卡 `LinkSpeed 100 Mbps`、`FullDuplex True`；
  - ping 100/100、TCP 10/10。
- 用户按 T3/T7 做了物理拔插后（`A4_after_5s_health.txt`）：
  - 板子 `NET ... spd=10 fd=0 L=1`；
  - 主机网卡 `10 Mbps`、`FullDuplex False`；
  - ping 10/10、TCP 仍正常。
- 再次拔插 5 s（A4）仍为 10M/半双工。

## 影响

- 功能（ping/TCP/帧校验）正常；
- T7 A1 的“100M 全双工”目标**当前不持续满足**，M3 tag 暂缓；
- 10M/半双工下 23 KB 帧仍可传，但吞吐/时延余量变小。

## 建议排查

1. 换一根确认良好的网线，两端重新插紧；
2. 检查 USB 网卡高级属性（Speed & Duplex）是否为 Auto；
3. 必要时在主机网卡强制 100M Full 再测（需管理员）；
4. 记录 LAN8742A PHY BSR/自协商结果，确认是否只有 10M 能力被协商。

## 证据

`records/measurements/2026-11-28_M3_T7/A1_health.txt`、`A1_adapter.txt`、
`A4_after_5s_health.txt`、`A4_baseline_health.txt`。

## 关闭记录（2026-11-28）

用户重新插紧网线并 reset 后：
- 主机 `100 Mbps / FullDuplex True`；板子 `NET L=1 spd=100 fd=1 C=1`；
- ping 20/20、TCP 23,088 B 通过、10 min soak 20/20；
- 证据 `records/measurements/2026-11-28_M3_T7_reseat/`。

