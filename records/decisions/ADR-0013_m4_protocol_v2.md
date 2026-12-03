# ADR-0013：M4 真实 IMU 协议 v2（已实现）

- 状态：**Accepted**（2026-12-03；T6 UART 实测通过；TCP 待主机网卡）
- 依据：`docs/PROTOCOL_V2_DRAFT.md`、`docs/PROTOCOL_M1.md`、
  `records/measurements/2026-12-03_M4_T6/`、`docs/M4_PLAN.md`
- 决策者：用户 + 项目记录

## 背景

M1/M2/M3 的 v1 帧是 44 B 头 + N×24 B + CRC，`flags.SYNTHETIC=1`；
接真实 IMU 后必须清除 SYNTHETIC，并让主机知道量程/ODR/传感器。

## 决策（v2 格式）

```text
[44 B 头，version=0x02]
[16 B sensor_meta]
[N × 24 B 样本]
[4 B CRC32，覆盖前面全部字节]
```

- 头字段偏移/大小与 v1 相同；`version=0x02`；
- `payload_len = 16 + N*24`；`frame_len = 44 + 16 + N*24 + 4`；
- flags：
  - **bit1 SYNTHETIC = 0**；
  - **bit5 REAL_IMU = 1**；
  - bit0/2/3/4 沿用 v1（pre_truncated/post_lost/trig_button/trig_uart）；
- sensor_meta（16 B，LE）：

| 偏移 | 字段 | 当前值 |
|---|---|---|
| 0 | sensor_id | 1 = LSM6DSV16X |
| 2 | accel_fs_g_x100 | 400（±4 g） |
| 4 | gyro_fs_dps | 500（±500 dps） |
| 6 | odr_hz | 240 |
| 8 | flags2 | 0（bit0 预留 FIFO） |
| 10 | fifo_watermark | 0（DRDY 模式） |
| 12 | reserved | 0 |

- 样本仍 24 B：`ts_us(u64), sample_seq(u32), ax..gz(i16)`，原始 counts；
- 主机换算：`mg = raw*122/1000`，`mdps = raw*175/10`；
- v1 合成帧继续保留；host parser 按 version 分派；v1 不受影响。

## 实现

- `firmware/protocol/frame.h/.c`：`FRAME_VERSION_V2`、`FRAME_META_SIZE`、
  `FRAME_FLAG_REAL_IMU`、`frame_meta_encode`、`frame_v2_total_len`；
- `task_export`：真实源发布（`m4_drdy_publishing()`）时构建 v2，否则 v1；
- `host_tools/m1_frame_parser.py`：v1/v2 双版本解析；
- `host_tools/m4_host_tool.py`：真实源 UART 采帧/校验；
- `host_tools/m3_tcp_frame.py`：支持 `--real` 与 v2 长度；
- 固件 `0.9.3-rtos-m4t6`。

## 后果/限制

- v2 帧长 23,104 B（23,088 + 16），TCP/UART 接收端必须按 `frame_len` 收，不能写死；
- 当前 meta 固定 240 Hz/±4 g/±500 dps；第二 IMU/其它量程需扩展或另立 sensor_id；
- 真实/合成切换时，窗口若在切换后 2 s 内触发，可能混有旧合成样本；T7 会明确等待/标记；
- 未做 FIFO/批量；`fifo_watermark=0` 表示 DRDY 模式。
