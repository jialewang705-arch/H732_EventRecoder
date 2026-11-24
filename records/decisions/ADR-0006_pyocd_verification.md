# ADR-0006：M0 硬件验收使用 pyocd 做脚本化调试校验（不替代 Keil 工具链）

日期：2026-11-24｜状态：接受（仅用于验证，不进入构建/烧录主流程）

## 背景与限制

- M0 的构建与烧录仍固定在 CubeMX + Keil MDK + Arm Compiler 6 路线；见 ADR-0002。
- 但"断点在 main、LED 引脚是否真的在翻转、复位是否重复"这些验收项如果只靠肉眼看 LED，
  证据不可复核。Keil 的命令行 `UV4 -f` 可以烧录，但没有"脚本化 halt/读寄存器/设断点"的接口。
- 本机已安装的 ST-LINK（STLINK-V3，固件 V3J17M10B6S1）支持 CMSIS-DAP/SWD；
  pyocd 是开源、可通过 PyPI 安装、与 Keil 工程文件无耦合的调试库。

## 备选方案

1. 只用肉眼观察 LED + 串口日志：证据主观，无法定位"没亮"是固件还是人眼/环境问题。**不足以验收。**
2. 装 STM32CubeProgrammer / ST-LINK_CLI：需要额外大体积安装，且本轮网络下载受限；功能对本任务过剩。**不采用。**
3. 用 pyocd（Python 库 + 命令行）只做**验证**：复位、halt、读 PC/GPIO、设断点；构建烧录仍用 Keil。**采用。**

## 最终决定及理由

- 在 DSH 运行时 Python 中 `pip install pyocd`（0.46.1，含 pyelftools 等依赖），仅用于：
  - `pyocd reset -t stm32h723xx` 做可重复复位；
  - `tools/m0_target_check.py`：设 main 断点并在复位后停在 main、采样 GPIOB_ODR 判断 PB0 是否翻转、
    最后确认核心恢复运行。
- Keil 仍是唯一构建/烧录工具链；pyocd 的结果作为**附加证据**，不改变"用 Keil 下载/调试"的验收口径
  （Keil GUI 里的断点测试仍要求用户亲手做一次）。
- pyocd 需要 ST-LINK 的 WinUSB 驱动（本机已由 ST-LINK 驱动提供，设备显示 `ST-Link Debug` 为 WinUsb Device）。

## 代价/风险

- 多了一个"验证工具"依赖；换电脑时需要重新 `pip install pyocd`（不影响工程构建）。
- pyocd 的 `reset` 命令实测会触发**两次复位**（connect/reset 各一次），所以一次 `pyocd reset` 可能看到两个
  `BOOT` 行；计数复位次数时要按"每次 reset 至少一次重新启动"看待，不要误判固件重复启动。
- pyocd 连接会把 CPU 停住（正常调试行为）；脚本结束时显式 `resume`，并用一次串口捕获确认核心在跑。
- 与 Keil 调试器不能同时占用 ST-LINK：两者都是 SWD，一次只能一个。

## 验证方法与证据

- `records/measurements/2026-11-24_M0_serial/target_check.txt`：`breakpoint_at_main = True`、
  `led_pin_toggles = True`（PB0 采样出现 0/1）、`core_left_running = True`。
- `after_pyocd_reset_raw.txt`、`reset_repeatability_raw.txt`：复位后 `BOOT … fw=0.1.0` 与 `tick=1…`
  重复出现，证明复位后可重复启动。
- 复现命令（装好 pyocd 后）：
  ```bat
  python -m pyocd reset -t stm32h723xx
  python tools\m0_target_check.py firmware\h723_event_recorder\MDK-ARM\h723_event_recorder\h723_event_recorder.axf out.txt
  ```

## 何时重新评估

- 若后续引入 STM32CubeProgrammer/ST-LINK_CLI 或改用 CMSIS-DAP 调试服务，可把本脚本迁到对应工具。
- 若 pyocd 对某个新器件/固件版本支持不佳，回退到"Keil GUI 人工验证 + 串口日志"。
- 该工具不参与 CI/构建；如果项目要求"零额外依赖"，可删除 pyocd，只保留 Keil + 串口证据。
