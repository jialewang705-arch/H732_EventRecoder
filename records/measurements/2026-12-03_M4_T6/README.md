# M4-T6：真实 IMU 接入 + 协议 v2（UART **PASS**；TCP 待网卡）

## 目标

把 DRDY 后的真实样本写入 M1 ring，保持窗口/触发/导出路径；真实帧用协议 v2；
主机能解析；M1/M3 合成路径回归。

## 实现

### 真实源

- `m4_drdy` 任务在 DRDY 时间戳后读 12 B 样本（gyro XYZ + accel XYZ），
  以 `ts_us`、`sample_seq=ring_produced+1` 写入 `app_m1_ring()`；
- `m4_drdy_set_publish(1)` 开启；`publishing` 时 TIM6 合成 ISR 直接返回，避免双生产者；
- 命令：
  - `'R'`：真实源开始（配置 240 Hz/±4 g/±500 dps，DRDY pulsed，清合成队列）；
  - `'S'`：回合成源；
  - `'T'`：原触发/窗口/导出路径不变；
- 切换后需等 ≥2 s 再触发，确保 pre-window 全为真实样本；本次测试等 5 s。

### 协议 v2

按 **ADR-0013**：

```text
44 B 头(version=2) + 16 B meta + 960×24 B + CRC
= 23,104 B
flags: SYNTHETIC=0, REAL_IMU=1
meta: sensor_id=1, accel=400(±4g), gyro=500(±500dps), odr=240
```

- `task_export`：`m4_drdy_publishing()` 为真时 build v2，否则 v1；
- host parser 支持 v1/v2；
- `m4_host_tool.py` 自动 `R` → 等 5 s → `T` → 解析 v2。

## 实测

### 真实源 ring 短测（1.4 s）

```text
REAL start rc=0x00 src=lsm6dsv16x
DRDY seq=336 q=336 drop=0 drain=336 ring=336/256 qmax=1 pub=329 rerr=0
     dur_ms=1394 rate_x100=24018 min_us=4162 max_us=4165
REAL stop src=synthetic
```

- 336 个 DRDY，329 个真实样本写入 ring；开头 7 个在 publish 开启前，正常；
- 读 I2C 错误 **0**。

### UART v2 帧（等待 5 s 后触发）

```text
raw_bytes=28013 frames=1 errors=0
frame[0] ver=2 boot=0x65020015 event=1 count=960 seq=[4551..5510]
         rate=240.27Hz crc_ok=True seq_ok=True ts_mono=True
         flags=trigger_uart,real_imu
         meta={"sensor_id":1,"accel_fs_g_x100":400,"gyro_fs_dps":500,
               "odr_hz":240,"flags2":0,"fifo_watermark":0,"reserved":0}
RESULT: PASS
```

- 960 条真实样本，CRC/seq/ts 通过；
- 样本加速度幅值约 **1.00 g**（如 `(-682,237,696) mg`），不是合成模式；
- 帧长 23,104 B，host parser 按 `frame_len` 收。

### v1 合成回归

`m1_host_tool` 默认模式 1 帧：**PASS**（960 条，CRC/seq/ts/pattern，239.98 Hz）；
说明 v2 改动未破坏 M1/M3 合成路径。

## 构建/回归

| 项目 | 结果 |
|---|---|
| Keil | **0 error 0 warning**；Code 118,862 / RO 1,670 / RW 60 / ZI 255,392 B |
| 烧录 | **Verify OK** |
| 固件 | `0.9.3-rtos-m4t6` |
| 主机测试 | **18/18 PASS** |
| UART v2 | **PASS** |
| v1 合成回归 | **PASS** |
| health | 240 Hz |
| hex SHA256 | `3074A4550B31D59C9C69A2E50DE017024C057BF1ED7F568A0CF0BD051B95E59C` |

## TCP 状态

当前主机 **USB Ethernet 适配器未连接**（只有 WLAN/VMware），`net L=0`；
**TCP v2 帧尚未实测**。`m3_tcp_frame.py` 已支持 `--real`/v2 长度，接回适配器后执行：

```bash
python host_tools/m3_tcp_frame.py --real --pre-delay 5 --port COM5 --out out/m4_t6_tcp
```

## 边界

- 真实/合成切换瞬间可能混入旧合成样本；测试等 5 s；
- 未做 FIFO；当前 100 kHz；未标定；
- T6 的“真实源→ring→UART v2”已通过；TCP 是剩余项。
