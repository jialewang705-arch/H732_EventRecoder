# M1 验收报告（A1–A8）

日期：2026-11-25｜固件：**0.6.0**（hex SHA256 `2DC2592623A70AD4F75FF645C810A2B5E14FB11BFA332DF44DFEA1DEAC6A36AC`）
板卡：NUCLEO-H723ZG（STLINK-V3，VCP=COM5 @115200 8N1）
验收人：AI 执行 + 用户物理按键尝试（B1 硬件问题另见 ISSUE-0006）

## 结论

**M1 验收通过（有条件）**：A1–A8 全部达到 M1 计划中的合格条件；两个如实记录的限定：

1. **物理 B1 按键**未连接/无效（ISSUE-0006），M1 触发用 **UART `'T'`**（物理、可自动化），
   EXTI 中断路径用软件中断（SWIER）验证；不把按键项写成"已通过"。
2. 导出为**阻塞**约 2.01 s、无 ACK/重传、数据为**合成**（flags=synthetic）——均为 M1 已知限制，
   已写入协议文档，不影响 M1 目标。

## A1–A8 结果

| # | 测试 | 目标/合格条件 | 实测 | 结论 | 证据 |
|---|---|---|---|---|---|
| A1 | 采样速率 | 240 Hz 标称，10 分钟偏差 ≤1% | 264 条 SRC 统计、598.695 s：**avg 239.98196 Hz**（min 239.69 / max 240.14），偏差 **0.0075%**；序号/时间戳单调 | ✅ | `measurements/2026-11-25_M1_T7_acceptance/A1A2A7_soak_analysis.txt` |
| A2 | 环覆盖 | 运行 >17 s 后触发，窗口完整、`ovw` 与 seq 差一致 | 长稳期间环满（cnt=4096），`ovw == seq-4096` **0 处违反**；10 帧 `pre_truncated=0`、`post_lost=0` | ✅ | 同上 + `soak_frames/report.json` |
| A3 | 窗口长度 | 连续触发 10 次，每次 960±2 | 长稳 10 帧 + T6 10 帧：**全部 960** | ✅ | `A3A4_soak_frames_summary.txt`、`../2026-11-25_M1_T6_host_tool/` |
| A4 | 数据完整性 | seq/ts 连续，模式逐样本正确 | 10 帧均：seq 连续、ts 单调、**960×10 条六轴模式 0 mismatch**、CRC 全部通过 | ✅ | `soak_frames/report.json`、`A3A4_soak_frames_summary.txt` |
| A5 | 坏帧拒绝 | 截断/坏 CRC/未知版本不越界、能拒绝 | 主机 12 步单测全过；翻转 1 字节的帧 `crc_ok=False`，解析器退出码 1 | ✅ | `A5_host_unit_tests.txt`、`A5_corrupt_frame.txt` |
| A6 | 复位重复 | 复位 3 次，每次触发成功、boot_id 变化、event_id 从 1 | 3 个周期：boot=`0x65020003/05/07`（pyocd 双复位，故 +2）、**event=1**、count=960、pattern=True、CRC 有效 | ✅ | `A6_reset_summary.txt`、`A6_reset_cycle_*/` |
| A7 | 10 分钟长稳 | 每 60 s 触发，无 HardFault/死锁，统计合理 | 598.7 s、10 次 EVT、10 帧全部有效、**0 次 BOOT**、ignored=0；触发→READY 延迟 **1,998,000–2,009,000 µs**（avg 2,002,400）；导出耗时 **2,013,392–2,013,396 µs** | ✅ | `A1A2A7_soak_analysis.txt`、`soak_console.txt` |
| A8 | 资源 | 环/窗口/栈位置明确，有 map 证据 | 环 98,304 B @0x240001C0；窗口 23,040 B @0x240181C0；栈 1,024 B @0x2401DDC8；堆 512 B @0x2401DBC8；ZI 123,316 B；RW_IRAM2 用 0x1E1C8 / 0x50000，**余量 204,344 B（≈199.6 KiB）** | ✅ | `A8_resources_map.txt` |

## 说明与限定

- **A7 的 EXPORT 行统计为 9/10**：主机工具收到第 10 帧后立即结束读取，设备随后才打印
  `EXPORT …` 文本，因此 raw log 少了最后一行；第 10 帧本身结构/CRC/模式全部通过。
  这是工具采样边界，不是设备丢帧。
- **A6 的 boot_id 为 03/05/07**：`pyocd reset` 会触发两次复位（ADR-0006），所以每次 +2；
  重点是"每次复位后 boot_id 变化、event_id 从 1 开始、窗口有效"。
- 物理 B1 按键：多次按压/长按 5 s 时 PC13/PA0 电平均无变化（寄存器配置已核对），
  判为板级硬件问题（焊桥/按键），见 `issues/ISSUE-0006_b1_button_not_connected.md`；
  M1 的触发验收使用 UART `'T'` + SWIER 软件中断两份证据。
- 数据为合成源（flags.synthetic=1），不声称真实传感器性能；真实 IMU 在 M4。
- 导出阻塞 2.01 s、无 ACK/重传、event_id 每 boot 重置、32 位 seq 回绕未处理——M1 已知限制。

## 证据目录

`records/measurements/2026-11-25_M1_T7_acceptance/`：

| 文件 | 内容 |
|---|---|
| `soak_console.txt` | 10 分钟长稳的终端输出（10 帧逐帧结果） |
| `soak_raw.bin` | 完整串口流（SRC/EVT/EXPORT 文本 + 帧二进制） |
| `soak_frames/` | 10 个帧文件 + `report.json` |
| `soak_summary.json` / `A1A2A7_soak_analysis.txt` | A1/A2/A7 统计 |
| `A3A4_soak_frames_summary.txt` | A3/A4 帧级汇总 |
| `A5_host_unit_tests.txt` / `A5_corrupt_frame.txt` | A5 |
| `A6_reset_summary.txt` / `A6_reset_cycle_1..3/` | A6 |
| `A8_resources_map.txt` | A8 |
| `smoke_raw.bin` / `smoke_frames/` | 工具增强后的 2 帧冒烟测试 |

## 后续更新（2026-11-25，不影响本验收结论）

M1 验收后对物理 B1 按键做了专项诊断：根因是 **0.6.0 固件按键极性配置错误**（B1 实际为高电平有效），
不是硬件损坏。master 固件 0.6.2 已修复，物理按键实测可触发（`EVT trig=1`、960 条帧、CRC/seq/ts 通过）。
本验收当时使用 UART `'T'` 触发完成，A1–A8 结论不变；详见
`records/measurements/2026-11-25_B1_button_diag/` 与 ISSUE-0006。
