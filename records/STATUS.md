# 当前状态（每次会话结束更新）
更新：2026-11-24（会话 2026-11-24_05，M1-T2 完成）
当前里程碑：**M1 进行中**（M0 已完成并 tag `m0`）；T0/T1/T2 完成，下一步 **T3 240 Hz 合成源**。

## 一句话状态
M0 全部通过（构建/烧录/串口/LED/断点/复位/长稳/板卡核对，tag `m0`）。
M1 进展：**T0 脚手架 + T1 时间基准 + T2 环形缓存**已完成——96 KiB 固定环（4096×24 B）在板上自检
`prod=5000 ovw=904 cnt=4096 lo=905 hi=5000 ok=1`，map 确认落在 AXI SRAM；时间基准与 boot_id 已验证。
下一步 T3：240 Hz 合成数据源接入环缓存。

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
- **M1-T0（2026-11-24）**：`firmware/app` 骨架 + Keil 源码幂等注入脚本 + 主机单测 runner；
  `build_firmware.cmd` 改为 sync→AC6→rebuild 三步；Keil 0 error 0 warning，主机冒烟测试通过，
  19:33 已烧录并做板上回归（`Verify OK`、BOOT+tick、main 断点、PB0 翻转、map 证明 app 被调用）。
  证据：`records/build/2026-11-24_m1_t0_evidence.md`、`records/measurements/2026-11-24_M1_T0_flash/`。
- **M1-T1（2026-11-24）**：`firmware/bsp/timebase.{h,c}`（TIM2 直接寄存器 1 MHz 自由运行，读 hi/CNT/hi
  防回绕竞争，更新中断扩展 64 位）+ `timebase_math`（主机单测）+ `boot_id`（RTC BKP0R 自增 + UID）；
  main 版本升 0.2.0，横幅输出 `boot/bk/tbclk/tb_rc`，心跳行带 `t=us`。
  构建 0 error 0 warning（Code 15,122 B）；烧录 `Verify OK`；板上 `tbclk=96000000`、`bk=1`、
  boot_id 每次复位 +1、Δt≈501,984 µs（48 个间隔）、对主机墙钟 +0.38%。
  证据：`records/build/2026-11-24_m1_t1_evidence.md`、`records/measurements/2026-11-24_M1_T1_timebase/`；
  决策：定时器在 BSP 初始化、不回写 `.ioc` → ADR-0007。
- **M1-T2（2026-11-24）**：`event_record.h`（24 B 记录，编译期尺寸检查）+ `ring_buffer.{h,c}`
  （4096 条、覆盖最旧、produced/overwritten/reads/max_used）+ `app_m1_ring_selftest`；
  主机单测覆盖参数/空环/覆盖/统计；Keil 0 error 0 warning（ZI 100,144 B）；
  板上自检 `cap=4096 prod=5000 ovw=904 cnt=4096 max=4096 lo=905 hi=5000 ok=1`；
  map 确认 `s_ring_storage` 98,304 B @0x24000138（AXI SRAM）。
  证据：`records/build/2026-11-24_m1_t2_evidence.md`、`records/measurements/2026-11-24_M1_T2_ring/`。

## 未完成 / 未验证（不阻塞 M0，属 M1+ 或非必需）
- M1 剩余任务：T3 240 Hz 合成源 → T4 事件窗口 → T5 帧协议/导出 →
  T6 主机解析 → T7 验收 → T8 文档/tag `m1`（进度见 `docs/M1_PLAN.md`）。
- 电压/时钟实测（万用表/示波器）：未做（时钟仅有串口周期间接证据）。
- 10 分钟以外长稳、故障注入：M5 阶段再做。
- 贴纸序列号行、跳帽逐脚位置：照片未看清；板子工作正常，非阻塞。
- 提交身份仍是占位值（`H723 EventRecorder <baseline@localhost>`）；需要时设置真实姓名/邮箱。
- 固件包缺 `Projects/`、`Middlewares/`（ISSUE-0003）：M0 不阻塞，M2/M3 前补齐。

## 当前事实（新窗口不要按旧状态猜）
- ST-LINK 已连接：`USB\VID_0483&PID_374F`，VCP=**COM5**（COM3/COM4 是蓝牙）；
  2026-11-24 20:00 已烧录 T2 固件（`BOOT … M1 fw=0.3.0`，`Verify OK`），pyocd 可正常访问探针。
  注意：Keil GUI 进程可能仍开着；**烧录/调试前确认它没有停在调试会话里**。
- **固件当前行为**：启动横幅 `BOOT H723_EventRecorder M1 fw=0.3.0 boot=0x… bk=… tbclk=… tb_rc=…`；
  随后打印 `RINGSELFTEST cap=4096 prod=5000 ovw=904 cnt=4096 max=4096 lo=905 hi=5000 ok=1`；
  心跳行 `tick=N t=<us>us`；TIM2 1 MHz、64 位微秒时间戳；boot_id 备份寄存器每次复位 +1。
- **RAM 预算**：96 KiB 环（`s_ring_storage` @0x24000138）+ 其他 ZI ≈ 100 KiB，AXI SRAM 共 320 KiB，
  余量约 220 KiB 供后续窗口缓冲（预计 23 KiB）与栈使用；以 map 为准。
- **精确定时外设策略**：TIM2（及后续 TIM6/按键）在 `firmware/bsp` 直接寄存器初始化，**不改 `.ioc`**；
  `.ioc` 仍是时钟树/USART3/GPIO 初始的事实来源（见 ADR-0007）。
- **Keil 命令行 `-f` 下载后目标不自动运行**，需按 RESET（ISSUE-0004）；建议 GUI 勾选 “Reset and Run”。
- 工程必须用 AC6：`tools\build_firmware.cmd` 每次幂等补 `uAC6=1`（ADR-0002）。
- **构建前会同步自定义源码组**：`tools/sync_keil_sources.ps1` 按 `tools/keil_sources.json` 注入
  `M1/App` 等组与 `../../app;../../protocol;../../bsp` include 路径（CubeMX 重生成工程后也不会丢）。
- 自定义代码目录：`firmware/app`（纯 C，可主机单测）、`firmware/protocol`、`firmware/bsp`；
  主机测试 `tests/host/run_tests.cmd`（MinGW gcc，产物 `tests/host/build/` 不入库）。
- CubeMX 命令行不能用 `loadboard`（弹对话框挂起）；用 `config load <ioc>`。
- pyocd 仅作验证辅助（ADR-0006），构建/烧录主流程仍是 Keil；两者不能同时占用 ST-LINK。
- 每次打开串口/连接调试器可能引起目标复位（记录见 measurements README），测量复位行为时注意区分。

## 唯一下一步（T3 240 Hz 合成源）
1. `firmware/app/synth_source.{h,c}`（纯 C）：seq 驱动的确定性样本（含时间戳由 T1 提供），
   主机可复现，便于后续完整性校验；
2. `firmware/bsp/tim6_sample.{h,c}`：TIM6 直接寄存器 240 Hz 更新中断，ISR 内
   “取时间戳 → 生成样本 → ring_push”，保持 ISR 短；NVIC 优先级低于时间基准；
3. 主循环定期打印源统计（Δseq/Δtimebase 估算速率、produced/overwritten/count），
   验证 240 Hz ±1%、seq 连续；
4. 板上验证并保存原始日志；预估 2 h，完成后进 T4（事件窗口）。

## 最近记录
- [2026-11-24 M1-T2 环形缓存](sessions/2026-11-24_05_m1_t2.md)
- [2026-11-24 M1-T1 时间基准 + boot_id](sessions/2026-11-24_04_m1_t1.md)
- [2026-11-24 M1-T0 工程脚手架](sessions/2026-11-24_03_m1_t0.md)
- [2026-11-24 安装 Git 并接管版本库](sessions/2026-11-24_02_git_install.md)
- [2026-11-24 M0 硬件接入：烧录/串口/断点/复位/长稳](sessions/2026-11-24_01_m0_hardware.md)
- [2026-11-23 M0 最小固件](sessions/2026-11-23_02_m0_bringup.md)｜[2026-11-23 环境准备](sessions/2026-11-23_01_setup.md)
- 测量原始数据：[M0 串口/目标检查/Keil 截图](measurements/2026-11-24_M0_serial/README.md)｜
  [M1-T1 时间基准/boot_id](measurements/2026-11-24_M1_T1_timebase/README.md)｜
  [M1-T2 环形缓存自检](measurements/2026-11-24_M1_T2_ring/README.md)
- 版本管理：[docs/VERSIONING.md](../docs/VERSIONING.md)
- 决策：[ADR-0001 H7 包](decisions/ADR-0001_h7_firmware_source_and_version.md)｜[ADR-0002 AC6](decisions/ADR-0002_keil_ac6_forced.md)｜[ADR-0003 时钟/供电/内存](decisions/ADR-0003_clock_power_memory_m0.md)｜[ADR-0004 版本管理](decisions/ADR-0004_milestone_versioning.md)｜[ADR-0005 改名](decisions/ADR-0005_rename_to_h723_event_recorder.md)｜[ADR-0006 pyocd 验证](decisions/ADR-0006_pyocd_verification.md)｜[ADR-0007 BSP 定时器初始化](decisions/ADR-0007_timer_init_in_bsp.md)
- 问题：[ISSUE-0001 无 git（已关闭）](issues/ISSUE-0001_no_git_binary.md)｜[ISSUE-0002 硬件验收（已关闭）](issues/ISSUE-0002_board_not_connected.md)｜[ISSUE-0003 固件包不完整](issues/ISSUE-0003_h7_package_incomplete.md)｜[ISSUE-0004 下载后不自动运行](issues/ISSUE-0004_keil_cli_flash_no_autorun.md)｜[ISSUE-0005 soak 计数差异](issues/ISSUE-0005_soak_tick_rate_discrepancy.md)
