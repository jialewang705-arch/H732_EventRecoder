# 2026-11-24 M0 硬件测量记录

对象：NUCLEO-H723ZG（用户已连接 CN1），固件 `firmware/h723_event_recorder`
（hex SHA256 `368D438349E9955DCEDF813A901702FB1286F87D6BCBDC79FAE8C4845E1FD811`）。
**用户确认板上原有固件不需要保留**，因此允许下载覆盖。

## 环境

- ST-LINK：STLINK-V3，`USB\VID_0483&PID_374F`，序列号 `000400264D46500920373033`，
  固件 `V3J17M10B6S1`（2025-10-17，未升级）。
- 虚拟串口：`COM5`（`USB\VID_0483&PID_374F&MI_02`），115200 8N1，无流控。
- 烧录工具：Keil uVision 5.42 命令行 `UV4.exe -f ... -o <log>`。
- 串口采集：PowerShell 5.1 `System.IO.Ports.SerialPort`（原始字节直接写文件，可复现）。

## 文件说明

| 文件 | 内容 | 结果 |
|---|---|---|
| `../build/2026-11-24_flash_attempt1.log` | 第一次 `UV4 -f` 烧录日志 | `Erase Done. Programming Done. Verify OK.` |
| `../build/2026-11-24_flash_attempt2.log` | 第二次烧录日志（用于确认可重复烧录） | 同上 |
| `run_after_flash_raw.txt` | 烧录后直接开串口 8 s | **无数据**（目标未自动运行，ISSUE-0004） |
| `flash_then_run_raw.txt` | 边烧录边采集（采集启动晚于烧录，无效对照） | 无数据；保留作为过程记录 |
| `after_pyocd_reset_raw.txt` | pyocd 复位后采集 | `BOOT … fw=0.1.0`、`tick=1..25` |
| `reset_repeatability_raw.txt` | 连续 3 次 pyocd 复位期间采集 | 每次复位后重新 `BOOT`、`tick` 归 1（pyocd 的 reset 会触发两次复位，见 ADR-0006） |
| `target_check.txt` | pyocd：main 断点 + PB0 采样 + 恢复运行 | `breakpoint_at_main=True`、`led_pin_toggles=True`、`core_left_running=True` |
| `tick_timing_raw.txt` | 带时间戳的 tick 间隔测量（12 s） | 平均 0.499 s，min 0.488 s，max 0.511 s（24 个间隔） |
| `port_open_reset_test.txt` | 固件运行中打开 COM5 | 无 `BOOT`，tick 连续 → **打开串口不复位目标** |
| `physical_reset_raw.txt` | 用户按物理 RESET 键 3 次期间采集（240 s，15:41:42–15:45:42） | **恰好 3 次 BOOT**，每次 tick 从 1 重新计数；第 3 次后连续 399 个 tick 无异常 |
| `led_visual_user_confirm.txt` | 用户目视 LD1 的确认记录（15:52） | 用户答“是的，1S亮灭一次”，与寄存器/周期证据一致 |
| `mcu_id.txt` | SWD 读 MCU 身份（IDCODE/CPUID/UID/FlashSize） | DEV_ID 0x483、Cortex-M7 r1p2、UID `001300253333511733333430`、Flash 1024 KB |
| `keil_gui_debug_halted_2026-11-24.png` | 用户在 Keil GUI 调试会话中手动 halt 的截图（16:40） | 调试器已连上（工具有调试按钮、Command 显示 Load axf、Registers/Call Stack 可用）；PC=0x08000818，位于 `HAL_GetTick ← HAL_Delay ← main`，**属于手动停止，不是断点命中** |
| `keil_gui_debug_attempt2_2026-11-24.png` | 第二次尝试（16:48）：断点已设在 main.c:147，但截图时 CPU 处于复位后启动阶段 | R15=0x08000398、SP=0x24000710、LR=0xFFFFFFFF、Call Stack 空 → 还没跑到断点 |
| `keil_gui_breakpoint_hit_2026-11-24.png` | **第三次：Keil GUI 断点命中（16:54）** | R15(PC)=**0x080035B0**（=main.c:147 断点地址）、Call Stack 顶部 **`main`**、黄色执行条 + 红色断点、R0/R5=0x58020400（GPIOB 基址） |

> Keil GUI 调试的完整实证链：第一次截图（手动 halt，调试器可用）→ 第二次（断点已设、但停在启动阶段）→
> 第三次（断点命中，PC/调用栈/源码箭头三者一致）。
| `soak_10min_clean_raw.txt` | 10 分钟连续串口采集（无其他调试动作，15:25:29–15:35:30） | **0 次 BOOT、1239 条连续 tick（1619→2857）、无跳号** |
| `soak_10min_raw.txt` | 第一次 10 分钟采集（期间有其他动作） | 开头 ~20 s 内出现 4 次 BOOT，随后连续 tick；见“说明” |

## 结论（能与不能声称的）

**可以声称（有原始证据）**：
- 固件烧录并校验通过；
- 复位后运行：串口输出启动横幅与递增 `tick=`，60 s 墙钟实测平均周期 **0.501 s**（约 2.00 Hz）；
- SWD 调试器可在 `main` 设断点并停在 `main`（PC=0x080033e8）；
- 固件确实在驱动 LD1(PB0)：寄存器采样出现高/低电平交替；
- 干净 10 分钟连续运行：**0 次复位/0 次异常停止，tick 连续无跳号**；
- **物理 RESET 键 ×3**：每次按下都重新打印 `BOOT`、`tick` 归 1，之后继续正常运行
  （`physical_reset_raw.txt`，BOOT 数恰好为 3）；
- **LED 目视确认**：用户确认 LD1 绿色约 1 秒亮灭一次（`led_visual_user_confirm.txt`）；
- **Keil GUI 断点命中**：在 main.c:147 设断点后命中，PC=0x080035B0、Call Stack 顶部为 `main`
  （`keil_gui_breakpoint_hit_2026-11-24.png`）。

**不能声称/仍待确认**：
- 板卡修订贴纸/序列号未记录（UM2407 给出主板 reference `MB1364-H723ZG-E01`，已由照片丝印 `MB1364E` 核对）；
- 未测电压、未测时钟频率（只有时序间接证据）；
- 未做 10 分钟以外的长稳测试。

## 一个未完全解释的测量口径差异

- 60 s 墙钟直接测量：121 个 tick 间隔 → 平均 0.501 s（可信：逐行时间戳）。
- 干净 10 分钟采集：1239 个连续 tick / 600 s → 隐含周期 ≈0.485 s。
- 两者差约 3%。**不据此宣称精确频率**；以 60 s 墙钟测量为准，后续如需精确频率用示波器测 PB0/串口波形。
  可能原因：串口/USB 缓冲导致的计数口径差异，尚无证据定论，未展开调查（不影响"能运行/能观察"的验收结论）。

## 说明：第一次 soak 开头的 4 次 BOOT

`soak_10min_raw.txt` 在开头约 20 s 内出现 4 次 `BOOT`（成对），此后连续 tick 到 1247。
`port_open_reset_test.txt` 证明“打开 COM5 本身不会复位目标”，因此这 4 次复位**不是串口脚本造成**；
最可能是当时板子/调试器被外部动过（用户按复位、插拔等），但无法归因。
为排除该干扰，随后执行了未做任何其他操作的 `soak_10min_clean_raw.txt`，以它作为正式长稳证据。

## 复现命令

```bat
:: 1) 烧录（下载后需复位，见 ISSUE-0004）
"D:\Keil_v5\UV4\UV4.exe" -f firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx -j0 -o build.log

:: 2) 复位（pyocd，验证用）
python -m pyocd reset -t stm32h723xx

:: 3) 断点/引脚/运行状态检查（pyocd）
python tools\m0_target_check.py firmware\h723_event_recorder\MDK-ARM\h723_event_recorder\h723_event_recorder.axf out.txt
```
