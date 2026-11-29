# 协议 v2 草案（M4-T0A，未冻结）

状态：**草案（2026-11-30）**。M4-T0A 只做设计，不实现导出；**v1 帧格式/语义保持不变**。
最终字段/兼容策略由 ADR-0013 在 M4-T2 冻结后再写代码。

## 1. 背景

`docs/PROTOCOL_M1.md` v1 是合成数据帧：

```
[44 B 头][N × 24 B 样本][4 B CRC32]
```

- `flags.SYNTHETIC` 在 M1/M2/M3 恒为 1；
- 协议文档已明确：**M4 接真实 IMU 后必须清除 SYNTHETIC，并另立协议版本**。

M4 的真实数据需要让主机知道：

- 这是哪个传感器（LSM6DSV16XTR，后续可能 LSM6DSRTR）；
- 加速度/陀螺量程（mg/dps 换算）；
- 实际 ODR/采样率；
- 是否 FIFO/自检/丢样；
- 时间戳是哪个时钟域。

## 2. 候选布局 A（推荐先讨论）：44 B 头 + 16 B meta + 样本

```text
[44 B v1 兼容头][16 B sensor_meta][N × 24 B 样本][4 B CRC32]
```

- `version = 0x02`，`msg_type = 0x01 (EVENT_WINDOW)`；
- `flags`：
  - **bit1 SYNTHETIC = 0**（真实数据必须清除）；
  - 新增 bit5 `REAL_IMU`；
  - 新增 bit6 `FIFO_READ`（若 FIFO 模式）；
  - 新增 bit7 `SELFTEST_OK`；
- `sensor_meta`（16 B，LE）：

| 偏移 | 长度 | 字段 | 说明 |
|---|---|---|---|
| 0 | 2 | sensor_id | 1=LSM6DSV16XTR，2=LSM6DSRTR（待定） |
| 2 | 2 | accel_fs_g_x100 | 例如 400 = ±4 g |
| 4 | 2 | gyro_fs_dps | 例如 500 = ±500 dps |
| 6 | 2 | odr_hz | 例如 240 |
| 8 | 2 | flags2 | FIFO/自检/驱动版本等 |
| 10 | 2 | fifo_watermark | 0=DRDY 模式 |
| 12 | 4 | meta_reserved | 0 |

- 样本仍 24 B：`ts_us(u64), seq(u32), ax..gz(i16)`；
- 主机按 `accel_fs_g_x100/gyro_fs_dps` 把 raw 换成 mg/dps；
- v1 解析器继续接受合成帧；v2 使用独立路径，不改变 v1。

## 3. 候选布局 B：扩展头

把 meta 放进 60 B 头，`frame_len` 仍显式；缺点是要改所有 v1 偏移，兼容成本更高。
**默认不选 B**，除非 meta 需要超过 16 B。

## 4. 待定问题（ADR-0013 要回答）

1. 24 B 样本是否保留原始 int16 counts，还是直接存 mg/dps？  
   - 保留 raw 更利于复算/发现缩放错误；主机换算。
2. `sample_rate_hz` 用名义 240 还是实际测量？  
   - 头里放名义值；实际速率由 host 用 ts 统计。
3. 时间戳域：TIM2 64-bit µs；是否需要记录传感器内部时间/DRDY 抖动？
4. FIFO 批量：一帧内是否允许 FIFO 溢出的标记/缺口？  
   - 建议 flags2 位 + 主机统计，不能把溢出静默当 0。
5. 第二 IMU LSM6DSRTR 的 sensor_id/量程/ODR 元数据；M6 再定。
6. 是否需要在帧头加 `firmware_version`/`driver_version`？可先用 reserved。

## 5. 兼容/回归要求

- v1 合成帧继续通过 `m1_frame_parser.py`；
- v2 解析器单独测试：坏 CRC/坏 meta/长度不符必须拒绝；
- M3 网络/UART 导出路径不改：只是帧内容版本变化；
- **真实数据未通过 WHO_AM_I/自检前，禁止导出 v2 真实帧**。

## 6. 下一步

- T0A：本草案 + `sensor_source` 抽象（已完成）；
- T1/T2：拿到模块/WHO_AM_I/量程回读后冻结字段；
- 写 ADR-0013；再实现 `frame_v2` encoder/decoder 与 host parser v2。
