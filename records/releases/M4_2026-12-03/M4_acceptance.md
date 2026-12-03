# M4 验收报告：单传感器真实数据源（LSM6DSV16X / IMU660RC）

日期：2026-12-03
固件：**0.9.3-rtos-m4t6**
hex SHA256：`3074A4550B31D59C9C69A2E50DE017024C057BF1ED7F568A0CF0BD051B95E59C`

## 范围

M4：单主 IMU **IMU660RC / LSM6DSV16XTR**，I2C1（PB8/PB9，100 kHz），INT1→PE11，
240 Hz / ±4 g / ±500 dps，DRDY 采样，真实数据进入 M1 ring → M2 窗口 → M3 UART/TCP，
真实帧使用协议 v2；不包含 FIFO（stretch）、双 IMU、标定、第二 IMU。

## A1–A8

| # | 项目 | 方法/证据 | 结果 |
|---|---|---|---|
| A1 | 硬件/总线 | RC 0x6A ACK、WHO=0x70；I2C1/HAL；UART/TCP 链路 | **PASS** |
| A2 | 配置/单位 | CTRL1/2 ODR=0x07、CTRL6=0x02（±500 dps）、CTRL8=0x01（±4 g）；raw→mg/dps；静置 \|a\|≈1 g | **PASS** |
| A3 | 自测/失败注入 | 正号自测 pass=1；错 WHO/NACK/错配置均检测；结束后恢复 | **PASS** |
| A4 | DRDY/完整性 | T4 长测 94.5 s/22,711 边沿/0 队列丢；T7 31.45 min/453,359 DRDY/453,352 published/0 丢/0 读错 | **PASS** |
| A5 | FIFO（stretch） | **未实现**；明确 DRDY-only 边界，不把 FIFO 溢出当 0 | **N/A（stretch）** |
| A6 | 集成/回归 | v2 UART 23,104 B/960 条/240.27 Hz；v2 TCP 23,104 B/960 条/240.10 Hz；v1 UART/TCP 960 条均 PASS | **PASS** |
| A7 | 数据质量 | 静置 5/5；长边=X（86.9°，+Z→-Y）、短边=Y（85.6°，+Z→-X）、yaw=Z（重力不变，陀螺 +Z）；未标定 | **PASS（定性）** |
| A8 | 资源/可观测 | Code 118,862 / RO 1,670 / RW 60 / ZI 255,392 B；heap min 7,816 B；health 240 Hz；map/hex | **PASS** |

## 关键实测

- 静置：\|a\| ≈ **1001.3 mg**，陀螺偏置约 -0.14~-0.36 dps；
- 30 min：真实源连续 **31.45 min**，DRDY **453,359**，published **453,352**，队列丢 **0**，读错 **0**；
- 已知转动：X/Y/Z 轴映射和符号可解释，幅值约 1 g；
- 协议 v2：`44 B 头 + 16 B meta + 960×24 B + CRC = 23,104 B`，`real_imu`，meta 正确；
- v1 合成 UART/TCP 回归 PASS。

## 限制/未做

- **30 min 周期帧采集**：15/30 帧后主机侧串口/TCP 响应中断；板子持续发布到结束；
  用户确认以“数据路径零丢样”作为长稳证据（不声称 30/30 帧）；
- FIFO 未实现（stretch）；400 kHz 未评估（100 kHz 足够 240 Hz）；
- 未标定，不宣称零偏/高精度/绝对角度精度；
- 第二 IMU（IMU660RB/LSM6DSRTR）留 M6；M6 方案需重评；
- 没做 8 设备压力/长期老化。

## 结论

M4（单传感器真实数据源）在“用户确认的 30 min 数据路径取舍”下 **PASS**，可归档并 tag `m4`。
不把未做的 FIFO/标定/双 IMU 写成已验证。

## 证据索引

- 硬件/探测：`records/measurements/2026-12-03_M4_T0B_RC/`、`_T0B_RB/`
- 驱动/配置：`2026-12-03_M4_T1/`、`_T2/`
- 自测/注入：`2026-12-03_M4_T3/`
- DRDY：`2026-12-03_M4_T4/`
- 真实源/协议：`2026-12-03_M4_T6/`
- T7 静置/长稳/转动：`2026-12-03_M4_T7_static/`、`_T7_soak_rerun/`、`_T7_rotation/`
- ADR：`records/decisions/ADR-0012_m4_sensor_scope.md`、`ADR-0013_m4_protocol_v2.md`
