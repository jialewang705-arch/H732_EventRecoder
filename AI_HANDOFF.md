# H723项目交接说明
日期：2026-11-23（会话 2026-11-23_02 后更新）。以下为已核验状态与用户约束，避免新窗口重新猜测。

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

## 当前状态（2026-11-24 更新：M0 完成）
**M0 全部通过（构建 + 硬件验收）**；下一阶段 M1 软件数据源 + 有限事件窗口。
- H7 固件包 V1.12.1、Keil H7 DFP 4.1.3 已补齐（ADR-0001）。
- 最小工程 `firmware/h723_event_recorder`：USART3（PD8/PD9，115200）、LD1（PB0）、HSI PLL 192 MHz、LDO/VOS2。
  （2026-11-23 由 `firmware/M0_Bringup` 改名而来，改名前后 hex 哈希一致，见 ADR-0005）
- **AC6.23 构建 0 error 0 warning**；hex SHA256 `368D4383…F811`；两次 clean rebuild 一致（可重复构建）。
- **烧录/校验通过**（2026-11-24，用户确认旧固件不需要保留）：`UV4 -f` 日志 `Verify OK`。
- **串口**：COM5 115200 8N1，`BOOT … fw=0.1.0` + 递增 `tick=`；60 s 墙钟平均周期 0.501 s。
- **断点**：pyocd/SWD 停在 `main` 0x080033E8；**Keil GUI 在 main.c:147 命中**（PC=0x080035B0，Call Stack 顶=main）。
- **LED**：用户目视确认“1S 亮灭一次” + PB0 寄存器采样 0/1 交替。
- **复位**：物理 RESET 键 ×3 与 pyocd ×3 均通过（每次重新 BOOT、tick 归 1）。
- **10 分钟长稳**：干净采集 600 s，0 次 BOOT、1239 条连续 tick、无跳号。
- **板卡**：贴纸 `NUCLEO-H723ZG`/`NUH723ZG$AT2`，丝印 `MB1364E`（=`MB1364-H723ZG-E01`）；
  MCU DEV_ID 0x483、Cortex-M7 r1p2、Flash 1024 KB。
- 里程碑 tag：`m0-build-only`（仅构建）→ **`m0`（硬件验收通过）**。
- 证据：`records/measurements/2026-11-24_M0_serial/`（README + 原始日志 + 3 张 Keil 截图）。
- **Git 已安装**（2026-11-24）：PortableGit 2.56.1 位于 `D:\Tools\PortableGit`，已加入用户 PATH；
  历史仓库（dulwich 创建）已由真实 git 接管，`git status/log/tag` 验证通过（ISSUE-0001 关闭）。
  提交身份暂为占位 `H723 EventRecorder <baseline@localhost>`，需要时改成真实姓名/邮箱。

## 环境事实（已核验，2026-11-24）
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
- 验证辅助工具：pyocd 0.46.1（DSH 运行时 Python），只做复位/断点/GPIO 采样（ADR-0006）；不替代 Keil。
- 网络：`st.com` 软件需要交互式 “Get Software”；GitHub **release 资产**下载被重置，
  但 `raw.githubusercontent.com`/`codeload.github.com`/API 可用；PyPI 可用。
- 其他：MinGW 13.1.0 是 x86 主机编译器，不能编译 MCU；VMware/Ubuntu 存在但本阶段不需要。

## M0 关键设计事实（供核对，不是实测）
- 板：NUCLEO-H723ZG（MB1364），器件 STM32H723ZGT6，LQFP144，1 MB Flash。
- 时钟：HSI 64 MHz → PLL1（M=4,N=12,P=1）→ SYSCLK 192 MHz；HCLK 96 MHz；APB 48 MHz；
  VOS2 + `PWR_LDO_SUPPLY`；Flash latency 1。USART3 内核时钟 = D2PCLK1。
- 内存放置：RW/ZI/栈在 AXI SRAM（0x24000000，链接器区域 320 KB），DTCM 未用；栈 1 KB、堆 512 B；
  I/D Cache 未开启。Entry 0x080002cd，`__initial_sp`=0x24000710。
- LED/串口引脚依据 UM2407：LD1=PB0、LD2=PE1、LD3=PB14（高电平点亮）；B1=PC13；
  VCP 默认 USART3（SB12/SB19 ON）；HSE 默认 ST-LINK MCO 8 MHz。

## 下一步（唯一）
1. 用户连接 NUCLEO-H723ZG **CN1（ST-LINK USB）** 数据线，确认设备管理器出现 ST-LINK + VCP；
2. **先确认板上旧固件是否需要保留**，再决定是否下载（不要擦全片/改 Option Bytes/升级 ST-LINK 固件）；
3. 按 `records/issues/ISSUE-0002_board_not_connected.md` 做：下载 → 断点 → LED 1 Hz →
   115200 串口看 `BOOT … fw=0.1.0` + 递增 `tick=` → 复位/重插 ≥3 次 → 10 分钟观察；
4. 通过后更新 STATUS，M0 才算完成，再进 M1（软件数据源 + 有限事件窗口）。

## 必须保持的习惯
- 区分“代码已生成 / 编译通过 / 链接通过 / 烧录成功 / 实物功能通过”，未验证就写未验证。
- CubeMX 重新生成工程后会丢掉 AC6 补丁：构建一律走 `tools\build_firmware.cmd`。
- 不把 `references/cubemx` 的板数据库 `.ioc` 当已生成应用工程；不套用 F1/H743 的内存/时钟配置。
- 每个会话结束更新 `records/STATUS.md` 和 `records/sessions/YYYY-MM-DD_NN.md`。
- 版本管理：**单工程演进 + 里程碑 annotated tag + `records/releases/` 归档**，不按里程碑复制工程目录；
  当前 tag `m0-build-only` 只代表构建通过，M0 完整通过后另打 `m0`。规则见 `docs/VERSIONING.md`、ADR-0004。
