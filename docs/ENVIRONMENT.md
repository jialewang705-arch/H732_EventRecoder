# 开发环境核验
更新：2026-11-24（会话 2026-11-24_01，硬件接入）
结论：**主机侧构建/链接链路闭合；ST-LINK 已识别并成功烧录；串口/断点/复位已做自动验证，**
**M0/M1 已完成；M2 准备中**（FreeRTOS 依赖已补，`docs/M2_PLAN.md` 待确认 6 个默认项后开始 M2-T0）。

原始清单见 `../records/environment/2026-11-23_inventory.json`；编译器探针见同目录 txt/c。
本轮变更与证据见 `../records/sessions/2026-11-23_02_m0_bringup.md`、`2026-11-24_01_m0_hardware.md`、`BUILD.md`。

## 当前工具链（实测）

| 项目 | 结果 | 下一步/是否阻塞 M0 |
|---|---|---|
| CubeMX | 6.16.1-RC2，`D:\STM32CubeMX\STM32CubeMX.exe`；**命令行模式可用**（`-q <script>`，需 `config load` 而非 `loadboard`） | 可复现生成；不阻塞 |
| Keil/MDK | 5.42.0.0，MDK Plus 许可；`D:\Keil_v5\UV4\UV4.exe` | 命令行 `-r/-b/-f` 构建、烧录均可用 |
| Arm Compiler 6 | 6.23（armclang，MDK Plus 许可） | **当前唯一可用编译器**；AC5 无许可（见 ADR-0002） |
| STM32H7 固件包 | **已装 V1.12.1**，`D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1`；596 文件/62 MB；CubeMX 实测识别 | 满足 M0；不完整处见 ISSUE-0003 |
| FreeRTOS（Middlewares） | **已补 V10.3.1**（ST STM32CubeH7 v1.12.1 自带，commit `f5c0b7a2…`）；`Middlewares/Third_Party/FreeRTOS`，167 文件/3,009,492 B；manifest `95BD733A…37A1` | 满足 M2 依赖；port 拟 `GCC/ARM_CM4F`（AC6，待 T0 验证），ADR-0009 |
| lwIP + BSP（M3 依赖） | **已补 lwIP 2.1.2 + BSP**（STM32CubeH7 v1.12.1；BSP 子模块固定 commit，ADR-0011）；`Middlewares/Third_Party/LwIP`、`Drivers/BSP/{STM32H7xx_Nucleo,Components/lan8742,Components/Common}`、`Utilities/CPU`、`Projects/NUCLEO-H723ZG/{Applications/LwIP,Templates}`；539 文件/7,524,111 B；manifest `8B3FC371…50D8` | 满足 M3 依赖；M3-T0 集成验证 |
| Keil H7 DFP | **已装 4.1.3**，`D:\Local\Arm\Packs\Keil\STM32H7xx_DFP\4.1.3`；含 STM32H723ZGTx + `STM32H72x-73x_1024.FLM` | 满足 M0 |
| ST-LINK | **已识别**（2026-11-24 14:59）：`USB\VID_0483&PID_374F`，STLINK-V3，序列号 `000400264D46500920373033`，固件 `V3J17M10B6S1`（2025-10-17 构建，**未升级**） | 烧录已验证；串口/断点/复位见测量记录 |
| VCP 串口 | **COM5**（`USB\VID_0483&PID_374F&MI_02`，"USB 串行设备 (COM5)"）；COM3/COM4 是蓝牙端口 | 115200 8N1 日志已验证 |
| 串口工具 | 本轮用 PowerShell `System.IO.Ports.SerialPort` 直接采集原始字节（可复现）；VS Code Serial Monitor 也可用 | 已产出原始日志 |
| Git | **已安装**：PortableGit `2.56.1.windows.1`，`D:\Tools\PortableGit\cmd\git.exe`；已加入**用户 PATH**（未改系统 PATH）；项目仓库 `git status/log/tag` 已验证可用（ISSUE-0001 已关闭） | 后续提交/打 tag 一律用 git |
| Python | 系统只有 WindowsApps 别名；本轮用 DSH 运行时 Python 做工具脚本 | 不作为项目运行时依赖 |
| pyocd（验证用） | 0.46.1（DSH Python site-packages） | 仅用于复位/断点/引脚采样验证（ADR-0006），不替代 Keil |
| CMSIS | H7 包内 CMSIS（`Drivers/CMSIS`）随 V1.12.1；Keil 侧另有 ARM.CMSIS 5.8.0/6.1.0 | 由 CubeMX/Keil 工程固定 |

## 已安装依赖记录（累计）

| 依赖 | 版本 | 安装位置 | 来源与校验 |
|---|---|---|---|
| STM32Cube H7 固件包 | V1.12.1 | `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1` | ST 官方 GitHub tag v1.12.1 + 子模块固定 commit（ADR-0001）；`package.xml` SHA256 `981A50…22C8` |
| Keil STM32H7xx DFP | 4.1.3 | `D:\Local\Arm\Packs\Keil\STM32H7xx_DFP\4.1.3` | `https://www.keil.com/pack/Keil.STM32H7xx_DFP.4.1.3.pack`；SHA256 `42A235…B8C8` |
| dulwich（纯 Python git） | 1.2.21 | DSH 运行时 Python site-packages | PyPI；2026-11-23 无 git 时用于创建/提交仓库，**现仅作历史**（Git 已安装，不再需要） |
| Git（PortableGit） | 2.56.1.windows.1 | `D:\Tools\PortableGit`（入口 `cmd\git.exe`） | 官方 release `v2.56.1.windows.1`；因 GitHub 直连过慢，取清华 TUNA 的 GitHub release 镜像；SHA256 与官方 release notes 一致（`9dd04a60…b49c7`）；加入用户 PATH |
| pyocd + pyelftools | pyocd 0.46.1 | DSH 运行时 Python site-packages | PyPI；仅用于硬件验收（复位/断点/GPIO 采样），ADR-0006 |

未改动：CubeMX/Keil 安装目录、注册表、驱动、PATH、F1 固件包、其他项目。ST-LINK 固件未升级。

## 已验证路径
- CubeMX：`D:\STM32CubeMX\STM32CubeMX.exe`；CLI：`D:\STM32CubeMX\jre\bin\java.exe -jar STM32CubeMX.exe -q <script>`
- Keil：`D:\Keil_v5\UV4\UV4.exe`（构建 `-r`，烧录 `-f`）
- AC6：`D:\Keil_v5\ARM\ARMCLANG\bin\armclang.exe`
- 包根：`D:\Local\Arm\Packs`（来自 `D:\Keil_v5\TOOLS.INI` 的 `RTEPATH`）
- 固件仓库：`D:\STM32Cube\Repository`（F1 1.8.7 + H7 V1.12.1）
- VS Code：`D:\Microsoft VS Code\Code.exe`
- MinGW：`D:\MinGW\...\mingw64\bin\gcc.exe`（x86 主机编译器，不用于 H723）
- 调试探针：ST-LINK V3（STLINK-V3），pyocd 通过 WinUSB 访问；Keil 与 pyocd 不能同时占用

## 不能从本次检查推断的事项
- 未启动 Keil GUI 做交互式调试（断点在 main 的**Keil GUI**验证仍需用户做；pyocd 已验证 SWD 断点可用）。
- **LED 是否肉眼可见闪烁需要用户确认**；固件侧已用 GPIOB_ODR 采样证明 PB0 在翻转。
- **板上物理 RESET 键、USB 重插**仍需用户操作确认；pyocd 复位已验证可重复启动。
- 未验证 H7 固件包与官网 ZIP 完全一致（见 ISSUE-0003）。
- 未测量电压/时钟；“LDO + VOS2 + 192 MHz”来自生成代码与 UM2407/原理图文本核对，不是实测。
- 板卡 PCB 修订、跳帽实际状态、正反面照片：**尚未由用户确认**。

## 依赖补齐记录规则（继续沿用）
安装时记录：来源 URL、版本、安装位置、时间、所生成工程的引用路径、最小构建结果；
工具链取舍写 `records/decisions`。真实兼容/授权障碍出现时才评估替代工具链，不并行维护两套未验证工程。
