# M2-T6 测量记录：健康监测（2026-11-25 16:58）

固件：`0.7.6-rtos-t6`，hex SHA256
`44C681A9E19916210017F421F3BA60CF7178781FB9C4C9BC38738ED5DC4F7234`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。

## 文件

| 文件 | 内容 |
|---|---|
| `idle_health.txt` | 复位后空闲 5 s 的 HEALTH 行 |
| `export_health.txt` | 发一个 `'T'` 后 8 s（含一帧导出）的 HEALTH 行 |
| `storm_health.txt` | 连发 15 个 `'T'` 后 10 s 的 HEALTH 行 |
| `map_rtos_t6.txt` | map：s_line/s_frame/环/双窗口/heap 地址与区域大小 |

## 关键结果

### 空闲
- `dt=1000ms`、`hz=240`、`cpu=4%`；
- HWM：acq 479、cmd 357、win 473、exp 463、health 339、idle 238（word）；
- heap 19,664 B 且 min 相同；队列 max：smp 1。

### 导出
- 健康行完整（无帧字节插入）；
- `exp done=1 ok=1 to=0 err=0 logdrop=1`；`last=722-1681`；
- 导出 2 s 内采集 hz=240、ovw=0。

### 风暴
- `q trig` 近似高水位 3；`win drop=3`、`trig drop=10`（队列/槽位按设计丢）；
- `win rd=2 ok=2 bad=0`、`exp ok=1`；采集 hz=240、ovw=0。

## 资源

- `s_line` 640 B 在内部 SRAM 0x20000408；s_frame/环/双窗口/heap 在 AXI SRAM；
- RW_IRAM2 200,240 / 327,680 → AXI 余量 127,440 B；总 ZI 203,624 B。

## 备注（重要）

- `cpu` 是 FreeRTOS runtime stats 的“非 idle 任务时间占比”，ISR 时间算到被打断任务上，
  **不等于真实 CPU/ISR 占用**；导出窗口显示 1% 是这一统计口径的结果，不能当 CPU 负载结论。
- 队列 max 为近似高水位（采样点有限）。
- 导出期间健康行会被丢弃（logdrop=1/帧），属预期；如需完整日志需独立缓冲/降频（T7 可评估）。
