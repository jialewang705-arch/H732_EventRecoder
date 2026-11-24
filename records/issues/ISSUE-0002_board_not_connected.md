# ISSUE-0002：没有检测到 ST-LINK，M0 硬件验收（烧录/调试/LED/串口）全部未验证

状态：**已关闭（2026-11-24）**。板子已连接；烧录、串口、LED、SWD/Keil GUI 断点、物理复位、10 分钟长稳、
板卡照片核对全部通过。残留的非阻塞核对项见文末。

## 2026-11-24 更新：板子已连接，用户确认旧固件不需要保留

连接后实测（详细证据见 `records/measurements/2026-11-24_M0_serial/`、
`records/sessions/2026-11-24_01_m0_hardware.md`）：

| 验收项 | 结果 | 证据 |
|---|---|---|
| ST-LINK 识别 | ✅ | `USB\VID_0483&PID_374F`，STLINK-V3，序列号 `000400264D46500920373033`，固件 `V3J17M10B6S1` |
| VCP 串口 | ✅ COM5 | `USB\VID_0483&PID_374F&MI_02` |
| 烧录/校验 | ✅ | `UV4 -f` 日志 `Erase Done. Programming Done. Verify OK.` |
| 串口日志 | ✅ | `BOOT H723_EventRecorder M0 fw=0.1.0` + 递增 `tick=`（115200 8N1） |
| 断点停在 main | ✅（pyocd/SWD） | PC=0x080033e8（main），`target_check.txt` |
| LED 引脚在翻转 | ✅（寄存器采样） | GPIOB_ODR PB0 采样 `[1,1,0,0,1,1]` |
| **LED 肉眼可见** | ✅（用户确认“是的，1S亮灭一次”） | `led_visual_user_confirm.txt` |
| MCU 身份 | ✅ DEV_ID 0x483、Cortex-M7 r1p2、Flash 1024 KB | `mcu_id.txt` |
| 复位可重复启动 | ✅（pyocd 复位 ×3） | `reset_repeatability_raw.txt`：每次复位重新打印 BOOT、tick 归 1 |
| **物理 RESET 键 ×3** | ✅（用户按键 + 串口采集） | `physical_reset_raw.txt`：BOOT 恰好 3 次、每次 tick 从 1 开始，随后连续 399 tick |
| 心跳周期 | ✅ 60 s 墙钟实测平均 0.501 s（约 2.00 Hz） | 见 session 记录 §5 |
| 10 分钟运行 | ✅ 干净采集 600 s：0 BOOT、1239 连续 tick、无跳号 | `soak_10min_clean_raw.txt` |
| **Keil GUI 断点** | ✅ 命中：PC=0x080035B0（main.c:147），Call Stack 顶部 `main`，黄色箭头+红点 | `keil_gui_breakpoint_hit_2026-11-24.png` |
| **板卡识别（照片）** | ✅ 贴纸 `NUCLEO-H723ZG`/`NUH723ZG$AT2`；丝印 **`MB1364E`**（=UM2407 的 `MB1364-H723ZG-E01`） | `hardware/photos/2026-11-24_photo_verification.md` |

补充发现：Keil 命令行 `-f` 下载后目标**不会自动运行**，需按 RESET（ISSUE-0004）；
而"打开 COM5 串口不会复位目标"已用实验排除（`port_open_reset_test.txt`）。

**关闭说明（2026-11-24）**：M0 硬件验收矩阵全部满足，本 ISSUE 关闭。残留非阻塞项（不属本 ISSUE）：
贴纸序列号行未记录、跳帽逐脚位置照片看不清、电压/时钟未实测——分别记入 STATUS/后续里程碑。
Keil GUI 断点的完整尝试链：手动 halt（`keil_gui_debug_halted_…png`）→ 断点已设但停在启动阶段
（`keil_gui_debug_attempt2_…png`）→ 命中（`keil_gui_breakpoint_hit_…png`）。

以下为 2026-11-23 未连接时的原始记录，保留不改写。


## 环境

- Windows 11，2026-11-23；Keil MDK 5.42 + AC6.23；固件 `firmware/h723_event_recorder`
  （hex SHA256 `368D438349E9955DCEDF813A901702FB1286F87D6BCBDC79FAE8C4845E1FD811`，
  见 `records/build/2026-11-23_M0_evidence.md`）

## 现象与最小复现步骤

1. 板子通过 ST-LINK USB 口连电脑（应为板上 CN1，Micro-USB）。
2. PowerShell：
   ```powershell
   Get-CimInstance Win32_PnPEntity | Where-Object { $_.DeviceID -match 'VID_0483' }
   [System.IO.Ports.SerialPort]::GetPortNames()
   ```
3. 本轮结果（`records/environment/2026-11-23_02_stlink_recheck.txt`）：
   - `VID_0483`（STMicroelectronics）设备：**无**
   - 串口：只有 COM3/COM4，均为蓝牙串行（BTHENUM）
   - PnP 中匹配 `STM/ST-LINK` 的设备：**无**

## 预期与实际

- 预期：出现 ST-Link 调试器（VID_0483 PID_374E/3752 等）+ STMicroelectronics STLink Virtual COM Port。
- 实际：无任何 ST 设备。=> 本轮无法烧录、无法断点、无法观察 LED/串口。

## 已排除的假设 / 说明

- 本轮没有改驱动、没有升级 ST-LINK 固件、没有动 Option Bytes。
- 不能从“没识别到设备”直接推断驱动损坏：也可能就是没插线、线是纯充电线、板子没供电、
  或 USB 口选错（板上有 CN1=ST-LINK 和 CN13=USB OTG，必须用 CN1）。
- 旧固件是否保留：**尚未确认**，因此在确认前不执行任何擦除/下载。

## 用户需要做的连接与确认（下一步）

1. 用**数据线**（能传数据的 Micro-USB）接板上 **CN1（ST-LINK）**，不要接 CN13；JP2 跳帽 [1-2]；
   JP5 选 3V3；JP4（IDD）保持 ON。
2. 上电后确认绿色 LD5（PWR）常亮；LD4（COM）应能随通信变化。
3. 设备管理器应出现：`STMicroelectronics STLink Virtual COM Port (COMx)` 和调试器设备；
   记录 COM 号（不是 COM3/COM4）。
4. 记录板子型号/PCB 修订（MB1364 Rev?）与正反面照片，放到 `hardware/photos/`；
   拍照前确认不短路、不接外部电源。
5. 回答一个问题：**板上现有程序是否需要保留？** 若需要，先用 ST-LINK 工具读回/备份；
   若不需要，再执行下载（本轮不擦除全片、不改 Option Bytes）。

## 烧录/调试前还要核对（Keil 工程内已发现的风险）

- `MDK-ARM/h723_event_recorder.uvoptx` 里调试配置自带了 ST-LINK 序列号 `-D00(5BA02477)`（CubeMX 模板值，
  不是本机实测设备）。第一次进 `Options for Target → Debug → ST-Link Debugger → Settings` 时，
  若找不到该序列号，请改为任意 ST-LINK（不要升级固件）。
- Flash 算法：`STM32H72x-73x_1024.FLM`，基址 0x08000000、大小 0x100000，与 H723ZG 的 1 MB 匹配。

## 修复与回归（硬件到位后按 `docs/FIRST_SESSION.md` B 段执行）

- [ ] 下载成功，Keil 显示 Programming Done / Verify OK，保留烧录日志
- [ ] 断点能停在 `main()`（USER CODE BEGIN 2 附近）
- [ ] 全速运行后 LED1（PB0）1 Hz 闪烁；用手机慢动作/示波器确认周期 500 ms±（记录实测值）
- [ ] 串口助手 115200 8N1 打开新出现的 COM 口：应看到 `BOOT H723_EventRecorder M0 fw=0.1.0`，
      之后每 500 ms 一行 `tick=N`，N 递增
- [ ] 按复位键/重新插拔 USB 至少 3 次：每次重新出现 `BOOT`，`tick` 从 1 重新开始
- [ ] 运行 ≥10 分钟：日志无异常、无 HardFault（可用调试器看 PC/查 `hard_fault_handler`）
- [ ] 保存原始串口日志到 `records/measurements/YYYY-MM-DD_M0_serial/`，记录 COM 号、时间、工具版本
- 完成后再把 `records/STATUS.md` 的“烧录/实物功能”改为通过（否则保持未验证）。

## 当前假设

板子/线目前物理上未连接（最可能），而不是驱动问题；需要用设备管理器实际确认。
