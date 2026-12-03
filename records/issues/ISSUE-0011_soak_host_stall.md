# ISSUE-0011：30 min soak 周期帧采集中断（主机侧串口未 drain）

- 状态：**Closed（2026-12-04；30 min 30/30 PASS）**
- 发现：2026-12-03（M4-T7）
- 影响：M4 30 min 长稳压测只采到 15/30 帧；固件 DRDY/发布持续正常
- 证据：`records/measurements/2026-12-03_M4_T7_soak_rerun/`、`2026-12-04_M5_T3_soak_30min/`

## 关闭证据

- 新 harness `m4_soak_v2.py`：30 min、**30/30 帧**、CRC/seq/ts 通过；
- DRDY 420,452 / published 420,445 / 0 队列丢 / 0 读错；
- 串口累计 drain 1,362,908 B（旧 harness 不读）；
- 验证 `records/measurements/2026-12-04_M5_T3_soak_30min/`。
- 残余：第 8 帧有约 41 s 主机侧停顿，但恢复且帧全；不是固件丢样。

## 现象

- 真实源连续 31.45 min：DRDY 453,359 / published 453,352 / 0 丢；
- 周期 TCP v2 帧 15/30；第 16 帧 raw=5840 后不再触发；
- 旧 harness 运行期间不读取串口 health 输出；结束时 K/S 仍可通。

## 根因假设

- 串口 1 Hz health 输出在主机侧累积（每秒约 0.7–1 KB）；
- Windows/USB CDC 接收缓冲/驱动流控在长时间不读后阻塞主机写 `'T'`/TCP 交互；
- 属于**主机测试工具**问题，不是固件丢样；但尚未用对照实验完全隔离。

## 修复

- 新 `host_tools/m4_soak_v2.py`：后台线程持续 drain 串口；写串口加锁；
  TCP 断线重连；每帧记录 write_ms/失败，不因单帧终止。
- 5 min 验证：30/30、230,631 B drained、0 reconnect、DRDY 0 丢。
- 30 min 验证：M5-T3（进行中）。

## 关闭条件

1. 30 min 30/30 帧，CRC/seq/ts 全通过；
2. DRDY/发布/队列/读错统计正常；
3. 若仍失败，继续定位 USB/驱动/固件，不把“换线”当根因修复。
