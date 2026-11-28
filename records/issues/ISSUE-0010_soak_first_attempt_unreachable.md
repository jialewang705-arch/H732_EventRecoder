# ISSUE-0010：第一次 10 min soak 板子 UART/网络不可达（已关闭，归因 link/网线接触）

状态：**已关闭（2026-11-28 T7 复验）**：重新插紧网线后 link 恢复 100M/FD，
10 min soak **20/20**、未复现；此前不可达发生在链路降为 10M/半双工期间。

## 现象

- 第一次 `host_tools/m3_soak.py --minutes 10 --interval 30`（同时另有 ping 600）：
  - 20 次 TCP 连接全部 `TimeoutError`；
  - `soak_serial.txt` **0 字节**（health 无输出）；
  - `A6_ping_600.txt` 大量超时（故障窗口），ping 600 最终 469/600，丢 131；
  - pyocd 读：PC 在 idle、CFSR/HFSR=0，无 HardFault；复位后 ping/TCP/health 恢复。
- 复位后重跑第二次 10 min soak：**20/20 帧通过**，health 240 Hz。

## 待查

1. 是否与 USB 网卡/DTR、串口打开/关闭或 link 状态切换有关；
2. 是否 health/net 任务在特定时序被阻塞（UART mutex、net accept、heap）；
3. 是否 PHY/link 掉线后 netif 未恢复（但复位恢复）；
4. 需要至少一次可复现步骤，再决定是否属于固件缺陷。

## 影响

- T7 A6 记为 **PASS（条件）**；
- M3 tag 暂缓，直到复现/明确接受该风险。

## 证据

`records/measurements/2026-11-28_M3_T7/soak/`（失败）、`A6_ping_600.txt`；
`soak10/`（第二次成功）。

## 关闭记录（2026-11-28）

重新插紧网线（100M/FD 恢复）后重跑 10 min soak：**20/20 帧通过**，未复现不可达。
结论：与 link/网线接触不良相关，非已证实固件缺陷；保留“若再出现先查物理链路”的记录。
证据 `records/measurements/2026-11-28_M3_T7_reseat/`。

