# 开发环境核验
更新：2026-11-23（会话 2026-11-23_02）
结论：**H7 依赖已补齐，主机侧完整构建/链接链路闭合；烧录/调试链路未验证（无 ST-LINK 连接）。**

原始清单见 `../records/environment/2026-11-23_inventory.json`；编译器探针见同目录 txt/c。
本轮变更与证据见 `../records/sessions/2026-11-23_02_m0_bringup.md`、`BUILD.md`。

## 当前工具链（实测）

| 项目 | 结果 | 下一步/是否阻塞 M0 |
|---|---|---|
| CubeMX | 6.16.1-RC2，`D:\STM32CubeMX\STM32CubeMX.exe`；**命令行模式可用**（`-q <script>`，需 `config load` 而非 `loadboard`） | 可复现生成；不阻塞 |
| Keil/MDK | 5.42.0.0，MDK Plus 许可；`D:\Keil_v5\UV4\UV4.exe` | 命令行 `-r/-b` 构建可用 |
| Arm Compiler 6 | 6.23（armclang，MDK Plus 许可） | **当前唯一可用编译器**；AC5 无许可（见 ADR-0002） |
| STM32H7 固件包 | **已装 V1.12.1**，`D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1`；596 文件/62 MB；CubeMX 实测识别 | 满足 M0；不完整处见 ISSUE-0003 |
| Keil H7 DFP | **已装 4.1.3**，`D:\Local\Arm\Packs\Keil\STM32H7xx_DFP\4.1.3`；含 STM32H723ZGTx + `STM32H72x-73x_1024.FLM` | 满足 M0 |
| ST-LINK | **当前未识别**：`VID_0483` 设备为空，PnP 无 STM/ST-LINK，串口只有蓝牙 COM3/COM4 | **阻塞 M0 硬件验收**；不是“驱动损坏”的结论 |
| 串口工具 | VS Code Serial Monitor 2.0.0 可用（未启动验证） | 硬件到位后用；注意选真实 VCP 口 |
| Git | **无 git.exe**；项目仓库用 dulwich 创建（ISSUE-0001） | 不阻塞构建；日常使用需用户装 Git |
| Python | 系统只有 WindowsApps 别名；本轮用 DSH 运行时 Python 做工具脚本 | 不作为项目运行时依赖 |
| CMSIS | H7 包内 CMSIS（`Drivers/CMSIS`）随 V1.12.1；Keil 侧另有 ARM.CMSIS 5.8.0/6.1.0 | 由 CubeMX/Keil 工程固定 |

## 已安装依赖记录（本轮新增）

| 依赖 | 版本 | 安装位置 | 来源与校验 |
|---|---|---|---|
| STM32Cube H7 固件包 | V1.12.1 | `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1` | ST 官方 GitHub tag v1.12.1 + 子模块固定 commit（ADR-0001）；`package.xml` SHA256 `981A50…22C8` |
| Keil STM32H7xx DFP | 4.1.3 | `D:\Local\Arm\Packs\Keil\STM32H7xx_DFP\4.1.3` | `https://www.keil.com/pack/Keil.STM32H7xx_DFP.4.1.3.pack`；SHA256 `42A235…B8C8` |
| dulwich（纯 Python git） | 1.2.21 | DSH 运行时 Python site-packages | PyPI；仅用于在无 git 时创建标准 `.git`（ISSUE-0001） |

未改动：CubeMX/Keil 安装目录、注册表、驱动、PATH、F1 固件包、其他项目。

## 已验证路径
- CubeMX：`D:\STM32CubeMX\STM32CubeMX.exe`；CLI：`D:\STM32CubeMX\jre\bin\java.exe -jar STM32CubeMX.exe -q <script>`
- Keil：`D:\Keil_v5\UV4\UV4.exe`
- AC6：`D:\Keil_v5\ARM\ARMCLANG\bin\armclang.exe`
- 包根：`D:\Local\Arm\Packs`（来自 `D:\Keil_v5\TOOLS.INI` 的 `RTEPATH`）
- 固件仓库：`D:\STM32Cube\Repository`（F1 1.8.7 + 本轮 H7 V1.12.1）
- VS Code：`D:\Microsoft VS Code\Code.exe`
- MinGW：`D:\MinGW\...\mingw64\bin\gcc.exe`（x86 主机编译器，不用于 H723）

## 不能从本次检查推断的事项
- 未启动 Keil/CubeMX GUI 做交互式工程检查（CubeMX 只用无界面脚本）。
- 未连接 ST-LINK：未验证调试器兼容性、VCP 端口号、下载/断点/复位。
- 未验证 H7 固件包与官网 ZIP 完全一致（见 ISSUE-0003）。
- 未测量电压/时钟；“LDO + VOS2 + 192 MHz”来自生成代码与 UM2407/原理图文本核对，不是实测。

## 依赖补齐记录规则（继续沿用）
安装时记录：来源 URL、版本、安装位置、时间、所生成工程的引用路径、最小构建结果；
工具链取舍写 `records/decisions`。真实兼容/授权障碍出现时才评估替代工具链，不并行维护两套未验证工程。
