# M1-T7 测量记录：A1–A8 验收（2026-11-25 11:26–11:52）

固件：0.6.0（hex SHA256 `2DC25926…36AC`）；板卡 NUCLEO-H723ZG，COM5 @115200。
验收报告：`../../acceptance/2026-11-25_M1_acceptance.md`。

## 本次运行

| 阶段 | 命令/动作 | 时长 |
|---|---|---|
| 工具增强冒烟 | `--frames 2 --interval 3 --initial-delay 2 --raw-log` | ~10 s |
| A1/A2/A3/A4/A7 长稳 | `--frames 10 --interval 60 --initial-delay 20 --raw-log` | **11:26:00–11:36:02（598.7 s）** |
| A5 坏帧 | 主机 12 步单测 + 翻转字节解析 | ~5 s |
| A6 复位重复 | pyocd reset ×3，每次 1 帧（settle 3 s） | ~30 s |
| A8 资源 | map 摘录 | — |

## 关键结果

```
A1  avg_rate = 239.98196 Hz  (598.695 s, 264 条 SRC, min 239.69 / max 240.14)
A2  overwrite_relation_violations = 0；10 帧 pre_truncated=0/post_lost=0
A3  10 帧全部 960 条（另 T6 10 帧也全部 960）
A4  10 帧 seq 连续、ts 单调、六轴模式 0 mismatch、CRC 全通过
A5  12 步单测通过；坏帧 crc_ok=False，解析器退出码 1
A6  boot=0x65020003/05/07，event=1，count=960，pattern=True
A7  10 EVT / 10 有效帧 / 0 BOOT；延迟 1.998–2.009 s；导出 2.013394 s
A8  环 98,304 B + 窗口 23,040 B + 栈 1,024 B；AXI 余量 204,344 B
```

## 文件

| 文件 | 内容 |
|---|---|
| `soak_console.txt` / `soak_raw.bin` / `soak_frames/` | 10 分钟长稳原始记录 |
| `soak_summary.json` / `A1A2A7_soak_analysis.txt` | A1/A2/A7 统计 |
| `A3A4_soak_frames_summary.txt` | A3/A4 帧级汇总 |
| `A5_host_unit_tests.txt` / `A5_corrupt_frame.txt` | A5 |
| `A6_reset_summary.txt` / `A6_reset_cycle_1..3/` | A6 |
| `A8_resources_map.txt` | A8 |
| `smoke_raw.bin` / `smoke_frames/` | 工具增强冒烟 |

## 备注

- A7 的 EXPORT 文本行只统计到 9 条：主机收到第 10 帧后立即停止读取，设备随后才打印
  `EXPORT`；第 10 帧本身校验全部通过（见 `soak_frames/report.json`）。
- A6 的 boot_id 03/05/07 是 `pyocd reset` 双复位造成（每次 +2），不是固件重复启动。
- 物理 B1 硬件问题见 ISSUE-0006；M1 触发用 UART `'T'`。
