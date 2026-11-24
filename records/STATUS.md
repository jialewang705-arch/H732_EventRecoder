# 当前状态（每次会话结束更新）
更新：2026-11-24（会话 2026-11-24_01，M0 完成）
当前里程碑：**M0 完成**（构建链路 + 硬件验收全部通过）；下一阶段 **M1 软件数据源 + 有限事件窗口**。

## 一句话状态
NUCLEO-H723ZG 上跑通了本项目自建固件：烧录/校验、USART3 日志、LED 1 Hz 心跳、SWD 与 **Keil GUI 断点命中**、
物理 RESET ×3、10 分钟连续运行全部有证据；板卡/芯片身份（`MB1364E`、`NUH723ZG$AT2`、DEV_ID 0x483、1 MB Flash）
已核对。**M0 通过。**

## 已完成（有证据）
- 环境：CubeMX 6.16.1-RC2、Keil MDK 5.42、AC6.23；H7 固件包 V1.12.1；Keil H7 DFP 4.1.3（ADR-0001）。
- 工程：`firmware/h723_event_recorder`（USART3 VCP PD8/PD9 115200；LD1 PB0；HSI PLL 192 MHz；LDO/VOS2）。
- 构建：AC6.23，**0 error 0 warning**；Code 13,298 / RO 822 / RW 16 / ZI 1,792 B；
  hex SHA256 `368D4383…F811`；两次 clean rebuild 哈希一致（可重复构建）。
- 烧录：`UV4 -f` → `Erase Done. Programming Done. Verify OK.`（用户确认旧固件不需保留）。
- 串口：COM5 @115200 8N1，`BOOT H723_EventRecorder M0 fw=0.1.0` + 递增 `tick=`；60 s 墙钟平均周期 0.501 s。
- 断点：pyocd/SWD 停在 `main` 0x080033E8；**Keil GUI 在 main.c:147 命中**（PC=0x080035B0、Call Stack 顶部 `main`）。
- LED：寄存器采样 PB0 0/1 交替；用户目视确认“1S 亮灭一次”。
- 复位：pyocd ×3 与**物理 RESET 键 ×3** 均通过（每次重新 BOOT、tick 归 1）。
- 长稳：干净采集 600 s，0 次 BOOT、1239 条连续 tick、无跳号。
- 板卡识别：贴纸 `NUCLEO-H723ZG`/`NUH723ZG$AT2`、丝印 `MB1364E`（=UM2407 的 `MB1364-H723ZG-E01`）；
  STLINK-V3 序列号 `000400264D46500920373033`、固件 `V3J17M10B6S1`（未升级）。
- 测量与证据：`records/measurements/2026-11-24_M0_serial/`（README + 原始日志 + 3 张 Keil 截图）；
  构建证据 `records/build/`；固件归档 `records/releases/M0_2026-11-23/`。
- 版本库：git 仓库；**Git 2.56.1 已安装**（`D:\Tools\PortableGit`，用户 PATH），历史/提交/tag 已验证；
  里程碑 tag：`m0-build-only`（2026-11-23，仅构建，commit `51e886b4`）→
  **`m0`（2026-11-24，硬件验收通过；tag 对象 `1ee0be63` → commit `8218bd62`）**。

## 未完成 / 未验证（不阻塞 M0，属 M1+ 或非必需）
- 电压/时钟实测（万用表/示波器）：未做（时钟仅有串口周期间接证据）。
- 10 分钟以外长稳、故障注入：M5 阶段再做。
- 贴纸序列号行、跳帽逐脚位置：照片未看清；板子工作正常，非阻塞。
- 提交身份仍是占位值（`H723 EventRecorder <baseline@localhost>`）；需要时设置真实姓名/邮箱。
- 固件包缺 `Projects/`、`Middlewares/`（ISSUE-0003）：M0 不阻塞，M2/M3 前补齐。

## 当前事实（新窗口不要按旧状态猜）
- ST-LINK 已连接：`USB\VID_0483&PID_374F`，VCP=**COM5**（COM3/COM4 是蓝牙）。
- **Keil 命令行 `-f` 下载后目标不自动运行**，需按 RESET（ISSUE-0004）；建议 GUI 勾选 “Reset and Run”。
- 工程必须用 AC6：`tools\build_firmware.cmd` 每次幂等补 `uAC6=1`（ADR-0002）。
- CubeMX 命令行不能用 `loadboard`（弹对话框挂起）；用 `config load <ioc>`。
- pyocd 仅作验证辅助（ADR-0006），构建/烧录主流程仍是 Keil；两者不能同时占用 ST-LINK。
- 每次打开串口/连接调试器可能引起目标复位（记录见 measurements README），测量复位行为时注意区分。

## 唯一下一步（M1 起点）
M1：**软件数据源 + 有限事件窗口**（不引入 RTOS/网络/传感器）。建议第一个可验收小步：
1. 定时器（TIM6 或 SysTick）产生固定节拍，产生带序号的软件事件；
2. 固定大小事件缓存（覆盖策略、水位统计）；
3. 板载 B1 按键（PC13）触发“事件前后窗口”；
4. 串口输出事件窗口摘要（沿用 M0 的 USART3 日志通路）。
先写设计（事件结构/时间基准/覆盖策略/验收指标），再改 `.ioc` 与代码；每步保持构建可复现并记录证据。

## 最近记录
- [2026-11-24 安装 Git 并接管版本库](sessions/2026-11-24_02_git_install.md)
- [2026-11-24 M0 硬件接入：烧录/串口/断点/复位/长稳](sessions/2026-11-24_01_m0_hardware.md)
- [2026-11-23 M0 最小固件](sessions/2026-11-23_02_m0_bringup.md)｜[2026-11-23 环境准备](sessions/2026-11-23_01_setup.md)
- 测量原始数据：[2026-11-24 M0 串口/目标检查/Keil 截图](measurements/2026-11-24_M0_serial/README.md)
- 版本管理：[docs/VERSIONING.md](../docs/VERSIONING.md)
- 决策：[ADR-0001 H7 包](decisions/ADR-0001_h7_firmware_source_and_version.md)｜[ADR-0002 AC6](decisions/ADR-0002_keil_ac6_forced.md)｜[ADR-0003 时钟/供电/内存](decisions/ADR-0003_clock_power_memory_m0.md)｜[ADR-0004 版本管理](decisions/ADR-0004_milestone_versioning.md)｜[ADR-0005 改名](decisions/ADR-0005_rename_to_h723_event_recorder.md)｜[ADR-0006 pyocd 验证](decisions/ADR-0006_pyocd_verification.md)
- 问题：[ISSUE-0001 无 git（已关闭）](issues/ISSUE-0001_no_git_binary.md)｜[ISSUE-0002 硬件验收（已关闭）](issues/ISSUE-0002_board_not_connected.md)｜[ISSUE-0003 固件包不完整](issues/ISSUE-0003_h7_package_incomplete.md)｜[ISSUE-0004 下载后不自动运行](issues/ISSUE-0004_keil_cli_flash_no_autorun.md)｜[ISSUE-0005 soak 计数差异](issues/ISSUE-0005_soak_tick_rate_discrepancy.md)
