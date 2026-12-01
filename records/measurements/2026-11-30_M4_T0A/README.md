# M4-T0A 测量：source 抽象 + 协议 v2 草案（2026-11-30）

## 目标

M4-T0A 离线部分：把采样源从 `app_m1` 解耦，默认/唯一实现仍是 synthetic；
写协议 v2 草案；构建/主机测试不回归；**不接任何 IMU 硬件**。

## 实现

- 新增 `firmware/app/sensor_source.{h,c}`：
  - `SENSOR_SOURCE_SYNTHETIC` 默认；`fill` 与 `synth_source_fill` 输出一致；
  - `SENSOR_SOURCE_LSM6DSV16X` 占位：`select` 返回 2（未实现），不静默切换/伪造；
  - `app_m1_init`/`app_m1_init_streaming` 调用 `sensor_source_init()`；
  - `app_m1_produce_sample()` 改为 `sensor_source_fill()`；
- `tools/keil_sources.json` 增加 `sensor_source.c`；
- `tests/host/test_sensor_source.c`：默认源/IMU 未实现/坏 id/与 synth 输出一致/空指针；
- `docs/PROTOCOL_V2_DRAFT.md`：44B 头 + 16B sensor_meta 候选、flags、待定问题；**未实现**；
- 固件版本 `0.8.7-rtos-m4t0a`。

## 结果

| 项目 | 结果 |
|---|---|
| Keil 构建 | **0 error 0 warning**；Code 84,462 / RO 1,418 / RW 56 / ZI 255,220 B |
| hex SHA256 | `F7266F9F6FAED15C0BA14AA1794670413678E691740E71ABDB2B4EA57E834FB0` |
| 主机测试 | **14/14 PASS**（含新增 `test_sensor_source`） |
| 板上回归（2026-12-01 补） | 烧录 **Erase/Programming/Verify OK**；health **240 Hz**；UART 帧 **1/1 PASS**（960 条，CRC/seq/ts/pattern 通过） |
| 网络回归（适配器接回后） | **ping 20/20**；TCP 帧 **1/1 PASS**（23,088 B，CRC/seq/ts）；health `L=1 spd=100`；`fd=0`（当前半双工） |

## 未完成/限制

- 当前 link 为 **100 Mbps 半双工（`fd=0`）**；T0A 功能通过，但 M3 的 100M/FD 条件
  需在换线/重新插紧后复测（M3 已单独验收过 100M/FD）；
- 协议 v2 只是草案，未写 encoder/decoder；字段/兼容性待 ADR-0013；
- IMU 驱动/接口未实现（T1 起，需模块到货 + T0B 实测）。

## 文件

| 文件 | 内容 |
|---|---|
| `host_tests.log` | 14 项主机测试输出 |
| `firmware_build.log` | Keil 构建日志 |
| `build_size.txt` | Program Size |
| `hex_sha.txt` | hex SHA256 |
| `flash_after_reconnect.log` | 2026-12-01 烧录成功（Verify OK） |
| `health_after_reconnect.txt` | 板上 health（240 Hz） |
| `uart_frame/` | 板上 UART 帧回归（1/1 PASS） |
| `tcp_after_adapter/` | 适配器接回后的 TCP 帧（1/1 PASS） |
| `health_after_adapter.txt` | 网络回归后的 NET 行（L=1/spd=100/fd=0） |
| `flash_attempt_no_stlink.log` | 首次烧录失败（无 ST-LINK），不是烧录通过 |
