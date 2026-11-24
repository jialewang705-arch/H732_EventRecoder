# 当前状态（每次会话结束更新）
更新：2026-11-23（会话 2026-11-23_02）
当前里程碑：**M0 软件部分通过，硬件待验证**。

## 一句话状态
最小固件已生成、用 Arm Compiler 6 编译链接通过，两次 clean rebuild 的 hex 哈希一致；
**但还没有烧录、没有断点、没有 LED/串口实物观测**（本机未检测到 ST-LINK）。

## 已完成（有证据）
- 环境复核：CubeMX 6.16.1-RC2、Keil MDK 5.42、AC6.23 路径/版本实测；
  `RTEPATH=D:\Local\Arm\Packs`；F1 环境保留未动。
- **H7 固件包已补齐**：`D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1`
  （ST 官方 GitHub tag v1.12.1 + 固定子模块 commit；596 文件/62 MB）→ 见 ADR-0001。
- **Keil H7 DFP 已安装**：`D:\Local\Arm\Packs\Keil\STM32H7xx_DFP\4.1.3`
  （含设备 `STM32H723ZGTx` 与 Flash 算法 `STM32H72x-73x_1024.FLM`）。
- **最小工程已生成**：`firmware/h723_event_recorder`（NUCLEO-H723ZG 板配置；USART3 VCP PD8/PD9 115200；
  LD1 PB0 GPIO 输出；HSI PLL 192 MHz；LDO/VOS2）→ ADR-0003。
- **工程已改名**：`firmware/M0_Bringup` → `firmware/h723_event_recorder`（ADR-0005）；
  改名前后 `Src/Inc/startup` 与 **hex 二进制哈希完全一致**，属纯命名重构；历史日志/M0 归档保留旧名。
- **编译/链接通过**：AC6.23，0 error 0 warning；Code 13,298 B / RO 822 B / RW 16 B / ZI 1,792 B；
  Flash 占用 14,160 B（1.35%）；hex SHA256 `368D4383…F811`。
- **可重复构建**：`tools\build_firmware.cmd` 连续两次 clean rebuild，hex 哈希完全相同。
- 文档：`docs/BUILD.md`（依赖/来源/命令/失败定位）；`firmware/README.md`；构建证据
  `records/build/2026-11-23_M0_evidence.md`；固件归档 `records/releases/M0_2026-11-23/`。
- 版本库：项目根已建立标准 git 仓库并做基线提交（用 dulwich，本机无 git，见 ISSUE-0001）。

## 未完成 / 未验证（不要写成通过）
- **烧录、断点、复位重复性**：未验证（无 ST-LINK）。
- **LED 心跳、USART3 日志、运行 10 分钟**：未验证（无实物连接）。
- 板型号/PCB 修订/跳帽状态、旧固件是否保留：**未知**，未做任何擦除或下载。
- 供电/时钟实测（万用表/示波器）：未做；当前只是“按 UM2407 与生成代码核对”。
- 固件包缺 `Projects/`、`Middlewares/`（ISSUE-0003），M0 不阻塞。
- 本机缺 git 命令行（ISSUE-0001）。

## 当前事实（新窗口不要按旧状态猜）
- ST-LINK：**2026-11-24 14:52 复查仍未连接**：`VID_0483` 设备为空，PnP 无 STM/ST-LINK，
  串口只有蓝牙 COM3/COM4。快照 `records/environment/2026-11-24_01_stlink_recheck.txt`。
  首次上电（不烧录）的检查表见 `hardware/BOARD_CHECKLIST.md`。
- 工程必须用 AC6：CubeMX 生成的是 AC5 配置且本机无 AC5 许可；`tools\build_firmware.cmd` 会自动补
  `uAC6=1`。**CubeMX 每次重新生成后都要重新补**（ADR-0002）。
- CubeMX 命令行不能用 `loadboard`（会弹 GUI 对话框挂起）；用 `config load <ioc>`。
- 生成/构建可重复，但“可重复”只到主机侧；目标板行为未知。

## 唯一下一步
用户把 NUCLEO-H723ZG 的 **CN1（ST-LINK USB）** 用数据线接到电脑，按
`records/issues/ISSUE-0002_board_not_connected.md` 执行硬件验收：
设备管理器确认 ST-LINK + VCP → 确认旧固件是否保留 → 下载 → 断点停 `main` → LED 1 Hz →
115200 串口看到 `BOOT … fw=0.1.0` 与递增 `tick=` → 复位/重插 ≥3 次 → 10 分钟观察。
通过后 M0 才算完成，再进入 M1（软件数据源 + 有限事件窗口）。

## 最近记录
- [2026-11-23 M0 最小固件](sessions/2026-11-23_02_m0_bringup.md)
- [2026-11-23 环境准备](sessions/2026-11-23_01_setup.md)
- 版本管理规则：[docs/VERSIONING.md](../docs/VERSIONING.md)；当前里程碑 tag：`m0-build-only`
  （只完成构建/链接，硬件未验证；硬件验收通过后再打 `m0`，不移动旧 tag，见 ADR-0004）
- 决策：[ADR-0001 H7 包来源与版本](decisions/ADR-0001_h7_firmware_source_and_version.md)｜
  [ADR-0002 强制 AC6](decisions/ADR-0002_keil_ac6_forced.md)｜
  [ADR-0003 时钟/供电/内存](decisions/ADR-0003_clock_power_memory_m0.md)｜
  [ADR-0004 里程碑版本管理](decisions/ADR-0004_milestone_versioning.md)
- 问题：[ISSUE-0001 无 git](issues/ISSUE-0001_no_git_binary.md)｜
  [ISSUE-0002 板未连接](issues/ISSUE-0002_board_not_connected.md)｜
  [ISSUE-0003 固件包不完整](issues/ISSUE-0003_h7_package_incomplete.md)
