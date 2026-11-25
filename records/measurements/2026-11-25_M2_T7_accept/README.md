# M2-T7 测量记录：验收与 M1 回归（2026-11-25 17:29–18:27）

固件：`0.7.6-rtos-t6`，hex SHA256
`44C681A9E19916210017F421F3BA60CF7178781FB9C4C9BC38738ED5DC4F7234`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。
工具：`host_tools/m2_accept.py`（新，soak/storm/reset）、`host_tools/m1_host_tool.py`、
`host_tools/m1_frame_parser.py`。

## 文件

| 文件 | 内容 |
|---|---|
| `reset_boot_ids.txt` | 3 次复位后的 BOOT 横幅（boot_id 递增） |
| `regression_frames/` + `regression_raw.bin` | M1 host tool 3 帧：CRC/960/synth pattern 校验 |
| `storm_raw.bin` / `storm_summary.json` / `storm_frames.json` | 15 个 `'T'` 风暴：丢弃计数 + 2 帧解析 |
| `soak_raw.bin` / `soak_summary.json` / `soak_frames.json` / `soak_console.txt` | 10 分钟长稳：568 行 HEALTH + 19 帧 |

## 结果

### 1) 复位 / boot_id

```
RESET 0: BOOT ... boot=0x6502001B bk=1 ...
RESET 1: BOOT ... boot=0x6502001D bk=1 ...
RESET 2: BOOT ... boot=0x6502001F bk=1 ...
```

- 每次复位 boot_id 改变（pyocd reset 会双复位，故 +2；与 ADR-0006 已知行为一致）；
- `bk=1`（RTC 备份域）持续可用。

### 2) M1 回归（host tool，3 帧）

```
[1/3] OK ... count=960 seq=[30153..31112] rate=239.98Hz crc=0xC8048985 pattern=True
[2/3] OK ... count=960 seq=[31125..32084] ...
[3/3] OK ... count=960 seq=[32095..33054] ...
frames_ok=3/3 failures=0 RESULT: PASS
```

- 帧格式/CRC/960 条/seq 连续/时间戳/synth 六轴 pattern 全部通过（与 M1 验收同款主机工具）。

### 3) 触发风暴（15 个 `'T'`）

- `uart b=15`、`trig q=5 rx=5 drop=10`（trigger 队列深度 4，按设计丢弃）；
- `win rd=2 ok=2 bad=0 drop=3`（双窗口槽位忙时丢触发）；
- `exp done=2 ok=2 to=0 err=0`；采集 239.97 Hz、`ovw` 增长（无窗口消费时的正常覆盖）；
- 2 帧均 CRC/seq/ts 通过。

### 4) 10 分钟长稳（601 s）

```
health_lines=568 trace_seconds=601.0
produced=144,228 isr=144,228 avg_rate=239.98 Hz
heap min=19,664 (min_ever 同值)  max_overwritten=140,132
hwm 最小：acq 478 cmd 351 win 463 exp 457 health 331 idle 238 (word)
trig q=19 rx=19 drop=0 | uart b=19 drop=0 err=0
win rd=19 ok=19 bad=0 drop=0 | exp done=19 ok=19 to=0 err=0 logdrop=34
frames=19 errors=0（全部 CRC/seq/ts 通过，960 条/帧）
```

- 采集速率 239.98 Hz（601 s，偏差 0.008%），`isr == produced`，无通知/队列丢弃；
- 19 次触发 → 19 帧全部导出成功，无超时/错误；
- heap 最低水位始终 19,664 B（无泄漏/无增长）；
- 栈余量：health 331/384、idle 238/256、其余均 > 70% 空闲；
- 日志 logdrop=34：19 次导出 × 2 s 内各丢约 1–2 行健康日志，属设计内（整行原子发送、等锁 200 ms 丢弃）。

## 备注

- 长稳中 `max_overwritten` 很大：10 分钟只有 19 个窗口消费环，其余时间环按设计覆盖最旧；
  窗口取的是“当前最近 960 条”，帧内 seq 连续，不是采集丢样。
- `logdrop` 是健康日志被丢弃，不是数据丢失。
- 本轮的 10 分钟测试窗口实际 601 s；首次 600 s 尝试因宿主时钟/后台调度只采到 302 s，已重跑。
