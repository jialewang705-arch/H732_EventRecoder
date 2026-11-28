# M3-T7 复验：重新插紧网线 + reset 后（2026-11-28）

## 动作

- 用户重新插紧网线并 reset 板子；
- 复测 link/主机网卡、ping、TCP、10 min soak。

## 结果

| 项目 | 结果 |
|---|---|
| 主机网卡 | **100 Mbps / FullDuplex True** |
| 板子 NET | `L=1 spd=100 fd=1 C=1` |
| ping | 20/20，0% loss |
| TCP | 23,088 B 帧 CRC/seq/ts 全通过 |
| 10 min soak | **20/20 帧通过**（event 2..21，23,088 B/帧） |
| 采集 | 240 Hz；`txb=484848`（21×23088）、`ntx=21/0/0`、`nerr=0` |
| 健康解析 | `missing_fields: none` |

## 结论

- 重新插紧后 **100M 全双工稳定恢复**；ISSUE-0009 关闭；
- 10 min soak 在 100M 链路下 **20/20**；第一次不可达发生在链路降为 10M/半双工期间，
  重新插紧后未复现，ISSUE-0010 关闭（归因记录：link/网线接触不良，非固件已证实缺陷）；
- **T7 复验 PASS**，A1/A6 条件解除。

## 证据

`reseat_health.txt`、`final_health.txt`、`final_tcp/`、`soak10/soak_report.json`、`soak10/soak_serial.txt`。
