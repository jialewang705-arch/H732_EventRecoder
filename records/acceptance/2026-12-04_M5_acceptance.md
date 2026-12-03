# M5 验收报告：工程质量（故障注入 / 长运行 / 基线 / 报告）

日期：2026-12-04
对象：M4 固件 `0.9.3-rtos-m4t6` + M5 host/tooling
结论：**PASS**（M5；tag 待用户确认）

## 1. M5 目标

- 至少一个**真实定位并修复**的案例；
- 故障注入矩阵有预期/实际/计数；
- 真实源 ≥30 min，周期帧尽可能 30/30；
- 基线对比（synthetic/real、M3/M4）；
- 报告/证据完整，未验证项明确。

## 2. 结果

| # | 项目 | 结果 |
|---|---|---|
| Q1 | 长跑帧采集中断根因/修复 | **PASS**：ISSUE-0011 关闭；旧 harness 不读串口，30 min 仅 15/30；新 harness 持续 drain，**30/30** |
| Q2 | 故障注入矩阵 | **PASS**：TCP 中断重连、6 s 慢读、无客户端、触发风暴、未知 UART 均恢复；风暴 `trig drop=5` 有计数 |
| Q3 | 30 min 长运行 | **PASS**：30/30 帧；DRDY 420,452；published 420,445；0 队列丢/0 读错；240.16 Hz |
| Q4 | 基线对比 | **PASS**：synthetic CPU 8%/real CPU 42%；heap 7,816/min 7,616 两模式相同；M3/M4 资源/帧率已列 |
| Q5 | 记录/报告 | **PASS**：原始日志、JSON、frames、issue、session、计划 |

## 3. 根因案例（Q1）

**ISSUE-0011**：M4-T7 30 min 复跑周期帧 15/30。

- 旧 `m4_t7_soak.py` 运行期间**不读取**板子 1 Hz HEALTH/NET 串口输出；
- 新 `m4_soak_v2.py` 用后台 reader 线程持续 drain（30 min 共 1.36 MB），串口写加锁，
  TCP 断线重连；
- before：15/30，第 16 帧 raw=5,840 B 后主机侧卡住；
- after：30/30，0 reconnect，所有帧 CRC/seq/ts 通过；
- 板子 DRDY/published 一直连续：不是固件丢样。
- 残余：30 min 中第 8 帧有约 **41 s 主机侧停顿**，之后恢复；说明主机/Windows 调度仍可能有
  抖动，但不丢板子数据；严格 60 s 节拍需关闭主机睡眠/USB 选择性挂起后再测。

## 4. 故障注入（Q2）

| 注入 | 预期 | 实际 |
|---|---|---|
| TCP 中途关闭→重连 | 恢复后完整帧 | PASS |
| 6 s 慢读 | 帧可存活/或超时；恢复可用 | PASS（socket 缓冲容纳 23 KB，未压满窗口） |
| 无 TCP 客户端触发→重连 | UART fallback 不崩，恢复可用 | PASS |
| 10× 触发风暴 | 可丢窗口/触发，计数可解释 | PASS；`trig drop=5` |
| 20× 未知 UART | 忽略不崩 | PASS |

边界：未做真正压满 TCP 窗口的慢消费者；无客户端 UART fallback 帧未逐帧解析；
不做电气故障注入。

## 5. 长运行（Q3）

`m4_soak_v2.py`：30/30 帧；DRDY 420,452 / published 420,445 / 0 丢 / 0 读错；
rate 240.16 Hz；dt 4159/4168 µs；serial 1,362,908 B drained；0 reconnect。

## 6. 基线（Q4）

- synthetic CPU 8%，real CPU 42%：real 每 4 ms 一次 12 B I2C 轮询读，100 kHz 下约 1.2–1.3 ms/样本；
- heap 两模式相同（7,816/min 7,616）；
- M3 Code 84,390 / M4 118,862；ZI 255,212 / 255,392；帧率均约 240 Hz；
- 未做 400 kHz/DMA，因此不声称已优化 CPU。

## 7. 限制

- 主机侧 41 s 停顿未根除（可能 Windows/USB 调度/睡眠）；
- 慢消费者未压满窗口；
- 真实源 CPU 42% 是已知代价，400 kHz/DMA 未做；
- M5 不修改 M4 固件/协议/验收结论；M4 tag 不动。

## 8. 证据

- `records/measurements/2026-12-04_M5_T0/`
- `records/measurements/2026-12-04_M5_T1/`、`_T1_soak_v2_5min/`
- `records/measurements/2026-12-04_M5_T2/`
- `records/measurements/2026-12-04_M5_T3_soak_30min/`
- `records/measurements/2026-12-04_M5_T4/`
- `records/issues/ISSUE-0011_soak_host_stall.md`
- `docs/M5_PLAN.md`

## 9. Tag

M5 验收通过；是否创建 annotated tag `m5` 由用户确认（不移动 `m1`–`m4`）。
