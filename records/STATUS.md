# 当前状态（每次会话结束更新）
更新：2026-11-24（会话 2026-11-24_01，硬件接入）
当前里程碑：**M0 硬件验收进行中**：烧录/串口/断点/复位/长稳已通过；剩 4 项用户侧确认。

## 一句话状态
NUCLEO-H723ZG 已连接并成功烧录（`Verify OK`）；COM5 能稳定输出 `BOOT … fw=0.1.0` 与递增 `tick=`；
SWD 断点能停在 `main`，**LED 目视约 1 Hz 闪烁**，**物理 RESET ×3 通过**，干净 10 分钟无复位/无停止；
板卡照片已核对（贴纸 `NUCLEO-H723ZG`/`NUH723ZG$AT2`，丝印 **`MB1364E`**，对应 `MB1364-H723ZG-E01`）。
**只剩 1 项**：在 Keil GUI 里亲手跑一次断点；完成前 M0 不结束、不打 `m0` tag。

## 已完成（有证据）
- 环境复核：CubeMX 6.16.1-RC2、Keil MDK 5.42、AC6.23；`RTEPATH=D:\Local\Arm\Packs`；F1 环境未动。
- **H7 固件包 V1.12.1** 与 **Keil H7 DFP 4.1.3** 已补齐（ADR-0001）。
- **最小工程** `firmware/h723_event_recorder`（USART3 VCP PD8/PD9 115200；LD1 PB0；HSI PLL 192 MHz；LDO/VOS2）。
- **改名** `M0_Bringup` → `h723_event_recorder`（ADR-0005）：改名前后 hex 哈希一致。
- **编译/链接通过**：AC6.23，0 error 0 warning；hex SHA256 `368D4383…F811`；可重复构建已验证。
- **ST-LINK 识别**：STLINK-V3 `000400264D46500920373033`，固件 `V3J17M10B6S1`（未升级）；VCP=**COM5**。
- **烧录/校验通过**（2026-11-24，用户确认旧固件不需要保留）：
  `UV4 -f …` → `Erase Done. Programming Done. Verify OK.`（`records/build/2026-11-24_flash_attempt1.log`）。
- **串口验证**：`BOOT H723_EventRecorder M0 fw=0.1.0` + `tick=1..`；60 s 墙钟平均周期 0.501 s（≈2.00 Hz）。
- **断点验证（SWD/pyocd）**：复位后停在 `main` 0x080033e8；PB0 采样 `[1,1,0,0,1,1]`（LED 引脚在翻转）。
- **复位重复（pyocd ×3）**：每次复位重新 `BOOT`、`tick` 归 1。
- **物理 RESET 键 ×3**（用户亲手按）：BOOT 恰好 3 次、每次 tick 从 1 开始、之后连续 399 tick 无异常
  （`physical_reset_raw.txt`）。
- **LED 目视确认**：用户确认 LD1 绿色约 1 秒亮灭一次（`led_visual_user_confirm.txt`）。
- **MCU 身份读取**（SWD）：DEV_ID 0x483（H72x/73x）、Cortex-M7 r1p2、UID、FLASH_SIZE=1024 KB
  （`mcu_id.txt`）。
- **板卡照片核对**：贴纸 `NUCLEO-H723ZG` / `NUH723ZG$AT2`；PCB 丝印 **`MB1364E`**
  → 对应 UM2407 的 `MB1364-H723ZG-E01`；照片与查验记录在 `hardware/photos/`。
- **10 分钟干净长稳**：600 s，0 次 BOOT、1239 条连续 tick、无跳号。
- 测量原始数据：`records/measurements/2026-11-24_M0_serial/`（含 README、raw 日志、target_check）。
- 版本库：项目根标准 git 仓库；本机无 git 命令行（dulwich 提交，ISSUE-0001）。

## 未完成 / 未验证（不要写成通过）
- **Keil GUI 断点命中**：未通过。已确认 Keil 调试会话能连上、能 halt（截图显示 PC 在
  `HAL_GetTick ← HAL_Delay ← main`），但还没有“断点命中 main/指定行”的画面。
  下一步：在 main.c:147/154 设断点（F9）后 F5，应 0.5 s 内命中并显示黄色箭头。
- 非阻塞的未核对项：贴纸序列号行、跳帽逐脚位置（照片看不清；板子已在 3V3/USB 下正常工作）、
  上方红/黑线缆是否接外部电源（见 `hardware/photos/2026-11-24_photo_verification.md`）。
- 第一次 10 分钟采集开头有 4 次未归因 BOOT（干净复测为 0 次）；若用户当时按过复位，需记录确认。
- 10 分钟采集的 tick 计数与 60 s 周期测量约差 3%（ISSUE-0005，未定论，不影响“能运行”结论）。
- 电压/时钟实测（万用表/示波器）：未做。
- 固件包缺 `Projects/`、`Middlewares/`（ISSUE-0003），M0 不阻塞。
- 本机缺 git 命令行（ISSUE-0001）。

## 当前事实（新窗口不要按旧状态猜）
- **ST-LINK 已连接**：`USB\VID_0483&PID_374F`，VCP=COM5（COM3/COM4 是蓝牙）；未升级调试器固件。
- **Keil 命令行 `-f` 下载后目标不自动运行**，需按 RESET（ISSUE-0004）；建议 GUI 勾选 “Reset and Run”。
- 工程必须用 AC6：`tools\build_firmware.cmd` 每次幂等补 `uAC6=1`（ADR-0002）。
- CubeMX 命令行不能用 `loadboard`（弹对话框挂起）；用 `config load <ioc>`。
- pyocd 仅作验证辅助（ADR-0006），构建/烧录主流程仍是 Keil；两者不能同时占用 ST-LINK。
- 固件 hex 与 `records/releases/M0_2026-11-23/M0_Bringup.hex` 哈希相同（改名不改二进制）。

## 唯一下一步
在 Keil 里打开 `firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx` →
`Ctrl+F5` 调试 → 在 `main()` 或 `/* USER CODE BEGIN 2 */` 设断点 → F5 运行 → 确认停在断点 → 停止调试。
建议顺手勾选 `Utilities → Settings → Flash Download → "Reset and Run"`（ISSUE-0004）。
这一步通过后：更新 STATUS → 打 `m0` annotated tag（不移动 `m0-build-only`）→ 关闭 ISSUE-0002 → 进入 M1。

## 最近记录
- [2026-11-24 M0 硬件接入：烧录/串口/断点/长稳](sessions/2026-11-24_01_m0_hardware.md)
- [2026-11-23 M0 最小固件](sessions/2026-11-23_02_m0_bringup.md)｜[2026-11-23 环境准备](sessions/2026-11-23_01_setup.md)
- 测量原始数据：[2026-11-24 M0 串口/目标检查](measurements/2026-11-24_M0_serial/README.md)
- 版本管理：[docs/VERSIONING.md](../docs/VERSIONING.md)；tag `m0-build-only`（只完成构建，硬件通过后再打 `m0`）
- 决策：[ADR-0001 H7 包](decisions/ADR-0001_h7_firmware_source_and_version.md)｜[ADR-0002 AC6](decisions/ADR-0002_keil_ac6_forced.md)｜[ADR-0003 时钟/供电/内存](decisions/ADR-0003_clock_power_memory_m0.md)｜[ADR-0004 版本管理](decisions/ADR-0004_milestone_versioning.md)｜[ADR-0005 改名](decisions/ADR-0005_rename_to_h723_event_recorder.md)｜[ADR-0006 pyocd 验证](decisions/ADR-0006_pyocd_verification.md)
- 问题：[ISSUE-0001 无 git](issues/ISSUE-0001_no_git_binary.md)｜[ISSUE-0002 硬件验收](issues/ISSUE-0002_board_not_connected.md)｜[ISSUE-0003 固件包不完整](issues/ISSUE-0003_h7_package_incomplete.md)｜[ISSUE-0004 下载后不自动运行](issues/ISSUE-0004_keil_cli_flash_no_autorun.md)｜[ISSUE-0005 soak 计数差异](issues/ISSUE-0005_soak_tick_rate_discrepancy.md)
