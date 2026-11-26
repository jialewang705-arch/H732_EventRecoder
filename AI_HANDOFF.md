# H723项目交接说明
日期：2026-11-25（M1 完成后更新）。以下为已核验状态与用户约束，避免新窗口重新猜测。

## 用户与目标
用户2028年毕业，机械专业硕士，研究为上肢康复外骨骼/机械臂；2027年秋招，希望进入华为、大疆等嵌入式软件岗位，优先深圳/杭州/苏州。每周约15h。
C约6/10、C++约6/10、RTOS约5/10、Linux/ROS约4/10；需要亲自掌握关键设计和调试，不能由AI写完但解释不清。
已有NUCLEO-H723ZG、示波器、万用表、可调电源；传感器扩展板未确认购入。
现有研究代码裸机部分曾跑实物；RTOS迁移分支未实物验证。本任务不需要读取/改动其他项目。

## 项目主线
P1：H723/FreeRTOS事件记录与故障诊断终端，最终可选IKS4A1扩展板，重点实时采集、有限缓存、DMA/Cache、拥塞隔离、故障恢复与证据。
P2未来独立Linux C++录制/回放平台。P3测试工具先作为P1子系统。
前期完整规格在 `references/planning/project_specs.md`；关键数值是设计目标，未实测。
只有H723就能开始：LED/按键/串口/任务同步/软件数据源/事件缓存/板载以太网；真实IMU待扩展板。

## 当前状态（2026-11-26：M1、M2 完成；M3-T0/T1a 完成；A5 PASS；ISSUE-0007 已修复）
**M0/M1/M2 均已验收归档**；tag：`m0-build-only` → `m0`（M0）→ **`m1`（M1，2026-11-25）** →
**`m2`（M2，2026-11-25）**。
master 固件 **0.8.3-rtos-m2diag**（M3-T1a + M2 诊断钩子 + DWT LAR 修复）。
**M3-T0/T1a 已完成**：lwIP 2.1.2+BSP 注入；ETH/PHY 探测（LAN8742A ID `0x0007_0xC131`）；
`tcpip_init` + netif `192.168.1.50/24` + link 线程；`NET init rc=0 link=0`（网线未接）；M2 240 Hz 回归正常；
证据 `records/build/2026-11-26_m3t1a_evidence.md`。
**M2 遗留（2026-11-26）**：A5 UART 超时/恢复注入 **PASS**（抑制 TC 完成 → 4 s 超时 → abort → 恢复，
采集 240 Hz；边界：非物理中途断帧，见 `records/acceptance/2026-11-26_M2_A5_injection.md`）；
**ISSUE-0007 已定位并修复**：5 分钟无按键抓包 `cpu=100%/rt=0`，根因 `rtos_run_time_init()` 未写
`DWT->LAR=0xC5ACCE55`，部分启动 CYCCNT 未使能；0.8.3 修复后受控锁定启动验证 cpu 4~5%/rt 正常
（`records/issues/ISSUE-0007_cpu_metric_anomaly.md`）。
**下一步**：S1 学习（讲义/自测）→ 网卡到货后 T1b ping/ARP + T2 TCP；正式 M3 版前清理 `'X'`/`'B'` 诊断钩子。
**项目学习**：`docs/LEARNING_PLAN.md`（S1–S7，约 19 h）；S1 讲义 `records/learning/2026-11-26_S1_project_mcu.md`，
自测 `2026-11-26_S1_selfcheck.md`；网卡到货则先暂停学习做 T1b/T2。
FreeRTOS V10.3.1（ST STM32CubeH7 v1.12.1，167 文件/3,009,492 B，manifest `95BD733A…37A1`）；
port = `GCC/ARM_CM4F`（AC6 已验证）；SysTick 归 RTOS，HAL 时基 = TIM7（ADR-0010）。

M1 交付（tag `m1` 固件 0.6.0，hex SHA256 `2DC2592623A70AD4F75FF645C810A2B5E14FB11BFA332DF44DFEA1DEAC6A36AC`；
  2026-11-25 之后 master 上已有 0.6.2：修复 B1 按键极性，见下）：
- 240 Hz 合成数据源（TIM6 直接寄存器，239.98 Hz）→ 96 KiB 环形缓存（4096×24 B，覆盖最旧）；
- TIM2 1 MHz 自由运行 + 溢出扩展的 64 位 µs 时间戳；boot_id（RTC BKP0R + UID）；
- 事件窗口：pre 480 + post 480 = 960 条；触发源 UART `'T'`（物理）与 EXTI（软件中断验证）；
- 二进制帧导出：44 B 头 + 960×24 B + 4 B CRC32（CRC-32/MPEG-2），USART3 115200 阻塞约 2.01 s；
- 主机工具：`host_tools/m1_host_tool.py`（自动触发/流式收帧/独立 CRC/模式校验/report）、
  `m1_frame_parser.py`（离线）、`m1_analyze_raw.py`（raw log 统计）；
- 验收：A1–A8 全部达到合格条件（10 分钟长稳 avg 239.98196 Hz、0 BOOT、0 ignored、
  3 次复位 event=1、坏帧拒绝、AXI 余量 204,344 B）。报告：`records/acceptance/2026-11-25_M1_acceptance.md`。
- 记录：`records/sessions/2026-11-24_03..2026-11-25_04`、`records/measurements/`、
  `docs/PROTOCOL_M1.md`、`docs/HOST_TOOL.md`、`records/releases/M1_2026-11-25/`。

已知问题/限制（不阻塞 M1 验收）：
- **B1 按键已修复（2026-11-25，ISSUE-0006 关闭）**：根因是旧固件（≤0.6.1，含 tag `m1` 的 0.6.0）
  把按键当成“低有效 + 内部上拉 + 下降沿”；MB1364 原理图显示 B1 把 WAKEUP_KEY 接 **VDD**（高有效），
  R64 100k 下拉、SB51 接 PC13、SB58(DNF)，所以旧配置永远检测不到。
  修复：`firmware/bsp/button.c` 改为内部下拉 + 上升沿 + 高电平有效，固件 **0.6.2**；
  物理按键实测 `EVT trig=1`、960 条帧、CRC/seq/ts 通过。诊断细节见
  `records/measurements/2026-11-25_B1_button_diag/` 与 ISSUE-0006。
- 导出阻塞约 2.01 s、无 ACK/重传、synthetic 数据、32 位 seq 回绕未处理（ADR-0008、PROTOCOL_M1）。
- H7 固件包 `Middlewares/Third_Party/FreeRTOS` **已于 2026-11-25 补齐**（V10.3.1，ST STM32CubeH7
  v1.12.1 commit `f5c0b7a2…`，167 文件/3,009,492 B，manifest `95BD733A…37A1`）；
  `Projects/`、`Utilities/`、`Drivers/BSP/` 仍缺（M3/M4 前补，ISSUE-0003 部分解决）。
- 提交身份仍是占位 `H723 EventRecorder <baseline@localhost>`，需要时改真实姓名/邮箱。

## 环境事实（已核验，2026-11-25）
- CubeMX 6.16.1-RC2：`D:\STM32CubeMX\STM32CubeMX.exe`。无界面：`jre\bin\java.exe -jar STM32CubeMX.exe -q <脚本>`。
  **`loadboard` 会弹 “Board Project Options” 对话框导致命令行挂起** → 用 `config load <ioc>`；
  `project toolchain` 合法值是 `EWARM`/`MDK-ARM`。
- Keil MDK 5.42（MDK Plus）：`D:\Keil_v5\UV4\UV4.exe`，命令行 `-r/-b` 构建、`-f` 烧录（`-j0 -o <log>`）。
- AC6.23：`D:\Keil_v5\ARM\ARMCLANG\bin\armclang.exe`。**AC5 无许可**（`C9555E … compiler5`），
  所以 uvprojx 必须带 `<uAC6>1</uAC6>`：`tools/set_ac6.ps1`（UTF-8 无 BOM），`tools/build_firmware.cmd` 自动调用。
- Keil 包根：`D:\Local\Arm\Packs`（TOOLS.INI 的 RTEPATH）。已装 `Keil.STM32H7xx_DFP 4.1.3`
  （设备 `STM32H723ZGTx`、Flash 算法 `STM32H72x-73x_1024.FLM`）；F1 包保持原样。
- STM32Cube H7 固件：`D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1`（ST 官方 GitHub tag v1.12.1 +
  固定子模块 commit 组装；596 文件/62 MB；缺 `Projects/`、`Middlewares/`，见 ISSUE-0003）。
  CubeMX 实测识别为 `STM32Cube FW_H7 V1.12.1`。
- **ST-LINK 已连接**：STLINK-V3，`USB\VID_0483&PID_374F`，序列号 `000400264D46500920373033`，
  固件 `V3J17M10B6S1`（未升级）；VCP = **COM5**（`...&MI_02`）。COM3/COM4 是蓝牙，别选错。
- **Keil 命令行 `-f` 下载后目标不自动运行**，需按 RESET（ISSUE-0004）；建议在 Keil GUI 勾选
  Flash Download 的 “Reset and Run”。
- **Git 已安装**：PortableGit 2.56.1 位于 `D:\Tools\PortableGit`（已加入用户 PATH）；
  历史仓库（dulwich 创建）已由真实 git 接管；提交身份暂为占位（见上）。
- 验证辅助：pyocd 0.46.1（DSH 运行时 Python），只做复位/断点/GPIO 采样（ADR-0006）；不替代 Keil。
- 主机 Python：DSH 运行时 Python 3.12（路径见 STATUS/环境记录），已装 `pyserial 3.5`（主机工具用）。
- 网络：`st.com` 软件需要交互式 “Get Software”；GitHub **release 资产**下载被重置，
  但 `raw.githubusercontent.com`/`codeload.github.com`/API 可用；PyPI 可用。
- 其他：MinGW 13.1.0 是 x86 主机编译器（只用于主机单测，不能编译 MCU）；VMware/Ubuntu 存在但本阶段不需要。

## M1 关键设计事实（核对用，不是实测值）
- 板：NUCLEO-H723ZG（MB1364E），STM32H723ZGT6，LQFP144，1 MB Flash；LD1=PB0，USART3=PD8/PD9。
- 按键：B1（蓝色 USER）接 **PC13，高电平有效**（SB51 ON，SB58 DNF；R64 100k 下拉、R74 330R、C68 100nF）；
  B2（黑色）接 NRST。旧固件的“上拉+下降沿”是错的，0.6.2 起已改为“下拉+上升沿”。
- 时钟：HSI 64 MHz → PLL1 → SYSCLK 192 MHz；HCLK 96 MHz；APB 48 MHz；VOS2 + LDO；Flash latency 1。
- 时间基准：TIM2 直接寄存器，PSC=95（96 MHz→1 MHz）、ARR=0xFFFFFFFF、UIE 溢出扩展 64 位；
  `timebase_now_us()` 读 hi/CNT/hi 防回绕竞争。
- 采样节拍：TIM6 PSC=95、ARR=4166 → 239.98 Hz；ISR 只回调（取时间戳→synth→ring_push）。
- 环形缓存：4096×24 B=98,304 B @0x240001C0（AXI SRAM）；窗口缓冲 960×24 B=23,040 B @0x240181C0；
  栈 1 KB、堆 512 B；ZI 123,316 B；RW_IRAM2 用 0x1E1C8/0x50000（余量 204,344 B）。
- 记录格式：`ts_us(u64)+sample_seq(u32)+6×i16`=24 B（`firmware/app/event_record.h`）。
- 帧格式：44 B 头 + N×24 B + 4 B CRC，小端，magic 'E','R'，v1；见 `docs/PROTOCOL_M1.md`。
- 代码边界：`firmware/app`（纯 C：环/窗口/合成源/app_m1）、`firmware/protocol`（CRC/帧）、
  `firmware/bsp`（timebase/boot_id/tim6_sample/button，直接寄存器初始化，ADR-0007）；
  CubeMX 生成工程 `firmware/h723_event_recorder` 只在 USER CODE 接线。
- 构建：`tools/build_firmware.cmd` = `sync_keil_sources.ps1`（把 app/protocol/bsp 注入 uvprojx）
  → `set_ac6.ps1` → `UV4 -r`。CubeMX 重生成后必须重跑（脚本幂等）。
- 主机测试：`tests/host/run_tests.cmd`（12 步，MinGW gcc，纯 C 模块）。

## 下一步（唯一）：S1 自测 → T1b（等网卡）
1. **M2 已完成**（2026-11-25）：归档 `records/releases/M2_2026-11-25/`，tag `m2`；
   固件 0.7.6-rtos-t6（hex SHA256 `44C681A9…7234`）。
2. **M3-T0/T1a 已完成**（2026-11-26）：lwIP 2.1.2 + BSP 注入；ETH/PHY ID `0x0007_0xC131`；
   `tcpip_init` + netif `192.168.1.50/24` + link 线程；`NET init rc=0 link=0`（网线未接）。
3. **M2 遗留**：A5 补充验收 PASS；ISSUE-0007 已定位/修复（DWT LAR）。
4. **学习**：S1 通过（6.25/8）、S2 通过（6.75/8）；S2b RTOS 先导已发
   `records/learning/2026-11-26_S2b_rtos_primer.md`，8 题待答；之后 S3 环形缓存/窗口/协议。
5. **USB-Ethernet 到货后**：T1b link up + ping/ARP，然后 T2 netconn TCP + 23,088 B 帧传输；
   正式 M3 版前清理/加开关 `'X'`/`'B'` 诊断钩子。

## 快速命令
```bat
:: 构建（自动 sync 源码组 + AC6 + rebuild）
tools\build_firmware.cmd

:: 烧录（CLI 后需按 RESET，见 ISSUE-0004）
"D:\Keil_v5\UV4\UV4.exe" -f firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx -j0 -o records\build\flash.log

:: 主机单元测试（12 步）
tests\host\run_tests.cmd

:: 10 帧自动触发/校验（需 pyserial，COM5）
python host_tools\m1_host_tool.py --port COM5 --frames 10 --out-dir out

:: 10 分钟长稳（A1/A2/A7 复现）
python host_tools\m1_host_tool.py --port COM5 --frames 10 --interval 60 --initial-delay 20 ^
    --raw-log soak_raw.bin --out-dir soak_frames
python host_tools\m1_analyze_raw.py soak_raw.bin
```

## 必须保持的习惯
- 区分“代码已生成 / 编译通过 / 链接通过 / 烧录成功 / 实物功能通过”，未验证就写未验证。
- 目标与实测分开；synthetic 数据必须标记，不能声称实物传感器验证。
- CubeMX 重新生成工程后会丢掉 AC6 补丁与自定义源码组：构建一律走 `tools\build_firmware.cmd`。
- 不把 `references/cubemx` 的板数据库 `.ioc` 当已生成应用工程；不套用 F1/H743 的内存/时钟配置。
- 每个会话结束更新 `records/STATUS.md` 和 `records/sessions/YYYY-MM-DD_NN.md`；
  重要取舍写 `records/decisions`，未解决问题写 `records/issues`，测量保存原始数据与元信息。
- 版本管理：**单工程演进 + 里程碑 annotated tag + `records/releases/` 归档**，不按里程碑复制工程目录；
  tag 不打在未验收的提交上，tag 不移动。规则见 `docs/VERSIONING.md`、ADR-0004。
- 物理按键/焊桥/接线等硬件改动需用户明确同意；不要擅自改 Option Bytes/升级调试器固件。
