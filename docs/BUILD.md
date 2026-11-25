# M0 构建说明（可重复构建）

日期：2026-11-23
适用：`firmware/h723_event_recorder`（NUCLEO-H723ZG 最小固件）
状态：**主机侧构建/链接已通过；烧录与实物功能未验证**（无 ST-LINK 连接）。

本文件只回答一件事：**换一台有同样依赖的电脑，怎样得到与本轮完全相同的 hex，以及失败时先查哪里。**

---

## 1. 依赖清单（本轮实际使用）

| 依赖 | 版本 | 位置 | 来源 / 校验 |
|---|---|---|---|
| STM32CubeMX | 6.16.1-RC2 | `D:\STM32CubeMX\STM32CubeMX.exe` | 已安装，复用 |
| Keil MDK (uVision) | 5.42.0.0，MDK Plus 许可 | `D:\Keil_v5\UV4\UV4.exe` | 已安装，复用 |
| Arm Compiler 6 | 6.23（armclang 20.0.0git） | `D:\Keil_v5\ARM\ARMCLANG\bin\` | `armclang --version` 实测 |
| STM32Cube H7 固件包 | **V1.12.1** | `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1` | 来源见 §2；596 文件 / 62 MB；`package.xml` SHA256 `981A50F65BFDC39029985A4077DB34FC90F5B6B2E1E9111C06D2138F0E3D22C8` |
| Keil STM32H7xx 器件包 (DFP) | **4.1.3**（2025-10-13） | `D:\Local\Arm\Packs\Keil\STM32H7xx_DFP\4.1.3` | `https://www.keil.com/pack/Keil.STM32H7xx_DFP.4.1.3.pack`，13,090,621 B，SHA256 `42A2358E0CB7344A9A54EE14C95EB17AF20CCBE44BD2B0A08B24FEFBFB67B8C8` |

Keil 包根来自 `D:\Keil_v5\TOOLS.INI` 的 `RTEPATH=D:\Local\Arm\Packs`（不是 `D:\Keil_v5\ARM\Packs`）。
F1 环境（`STM32Cube_FW_F1_V1.8.7`、`Keil.STM32F1xx_DFP 2.2.0`）保持原样，未改动。

### 器件/Flash 算法核对（安装后验证，未接板）
- DFP 4.1.3 的 `Keil.STM32H7xx_DFP.pdsc` 内含设备 `STM32H723ZGTx` / `STM32H723ZGIx`。
- Flash 算法文件存在：`CMSIS\Flash\STM32H72x-73x_1024.FLM`（14,336 B）。
- CubeMX 生成的调试配置里 Flash 段为 `-FF0STM32H72x-73x_1024.FLM -FS08000000 -FL0100000`，与 H723ZG 的 1 MB Flash 对得上。

---

## 2. H7 固件包为什么是 V1.12.1、内容怎么来的

**版本选择**：本机 CubeMX 是 6.16.1-RC2（构建日期 2025-12）。ST 官方 H7 固件 tag 的时间线是
`v1.12.1 = 2024-12-11`、`v1.13.0 = 2026-02-24`、`v1.13.1 = 2026-11-16`。即 v1.13.x 比 CubeMX 本身还新，
CubeMX 的器件数据库里引用的也是 `STM32Cube_FW_H7_V1.12.1`。为了不让“CubeMX 生成的代码/时钟配置”和
“更新的 HAL 包”互相不匹配，M0 固定用 **V1.12.1**。升级需要连同 CubeMX 一起升级，单独换包不算升级。

**为什么不是 ST 官网完整 ZIP**：本轮实际测试中
- `st.com` 的 STM32CubeH7 页面是 JS 动态加载 “Get Software”，无登录状态下拿不到直接 ZIP 链接；
- GitHub **release 资产**下载被网络重置（`PortableGit` 也在同一步失败）；
- 但 `raw.githubusercontent.com` / `codeload.github.com` / GitHub API 可访问。

因此按 **ST 官方 GitHub 仓库固定 tag + 固定子模块 commit** 组装，来源可审计、版本可复现：

| 内容 | 来源 | 固定版本 |
|---|---|---|
| 包根 + `package.xml` + `Release_Notes.html` + `Drivers/CMSIS/Include`（24 个头文件） | `https://github.com/STMicroelectronics/STM32CubeH7` tag `v1.12.1` | commit `f5c0b7a2b1f6eb26fde150f72edb2d7deb647066` |
| `Drivers/CMSIS/Device/ST/STM32H7xx` | `https://github.com/STMicroelectronics/cmsis_device_h7` | commit `e8d40ae6e2fa06afe5b46d24756f141b363342a7` |
| `Drivers/STM32H7xx_HAL_Driver` | `https://github.com/STMicroelectronics/stm32h7xx_hal_driver` | commit `57ed86b4c358e2333a71fd895b17f1ccdb68739e` |

组装结果只含 M0 需要的部分（`Drivers/`），**不含** `Projects/`、`Middlewares/`、`Drivers/BSP/`。
M0 不用 BSP/中间件；将来启用时再按同一方法补，并把补进来的 commit 记在这里。

**已知风险**：这是“官方仓库按 tag 组装”，不是 ST 官网 ZIP 原件；目录结构与官方 ZIP 一致到 CubeMX
可识别（日志实测：`New firmware version: STM32Cube FW_H7 V1.12.1`），但缺 `Projects/`、`Middlewares/`。
将来若网络允许，应下载官网完整 ZIP 替换并用 SHA256 复核，记录到 `records/environment/`。

---

## 3. 生成工程（CubeMX 无界面模式）

CubeMX 的命令行模式：`jre\bin\java.exe -jar STM32CubeMX.exe -q <脚本文件>`，脚本一行一条命令（UM1718 §3.3.2）。

**本轮踩到的坑（都有实测证据）**：
1. `loadboard NUCLEO-H723ZG nomode` 会**弹出 GUI 对话框 “Board Project Options”**，命令行挂起。
   替代做法：`config load <板级 .ioc>`，直接从 ST 的板配置开工。
2. `project toolchain MDK-Arm` 是**非法值**，会打印合法值 `EWARM` / `MDK-ARM`。必须写 `MDK-ARM`。
3. `config save` 会打印 `OK` 但实测**不落盘**；要保存 .ioc 就让 `project generate` 写工程时顺带写。
4. 手改 `.ioc` 加 USART3 时，只加 `USART3.IPParameters=...` 不够，**还必须给引脚加 `PD8.Mode=Asynchronous` /
   `PD9.Mode=Asynchronous`**，否则 CubeMX 加载后会把 USART3 整个丢掉（本会话实测：加之前生成不出
   `MX_USART3_UART_Init`，加之后正常）。

生成脚本模板：`tools/cubemx_gen.txt`（日常重建用，直接加载项目自己的 `.ioc`）：

```text
config load "D:\Embedded\Projects\H723_EventRecorder\firmware\h723_event_recorder\h723_event_recorder.ioc"
project name h723_event_recorder
project path D:\Embedded\Projects\H723_EventRecorder\firmware
project toolchain MDK-ARM
project generate
exit
```

如果要**从板级配置从零重建**（会丢掉手改的 USART3/LED），把第一行换成：

```text
config load "D:\STM32CubeMX\db\plugins\boardmanager\boards\G75_Nucleo_NUCLEO-H723ZG_STM32H723ZGT_Board.ioc"
```

运行（工作目录必须是 CubeMX 安装目录）：

```bat
cd /d D:\STM32CubeMX
jre\bin\java.exe -jar STM32CubeMX.exe -q D:\Embedded\Projects\H723_EventRecorder\tools\cubemx_gen.txt
```

注意：**本项目的 `.ioc` 已经被手改过**（加了 USART3 + PB0 LED）。日常重建必须加载
`firmware\h723_event_recorder\h723_event_recorder.ioc`，否则改动会被板级模板覆盖。
`references/cubemx/` 里的板级 `.ioc` 只是 CubeMX 的板数据库模板，不是本项目的应用工程。

生成的工程结构（`firmware/h723_event_recorder/`）：

```text
h723_event_recorder.ioc            工程配置（要提交到 git）
.mxproject                CubeMX 内部记录
Src/main.c                main + 时钟/外设初始化 + USER CODE 区
Src/stm32h7xx_hal_msp.c   HAL 外设底层初始化（USART3 时钟/引脚在这里）
Src/stm32h7xx_it.c        中断入口
Inc/…                     main.h / HAL 配置
MDK-ARM/                  Keil 工程、startup_stm32h723xx.s、DebugConfig
Drivers/                  CubeMX 从固件包复制进来的 HAL+CMSIS（不进 git，可重生成）
```

---

## 4. 编译链接前必须做的事：切到 Arm Compiler 6

**原因**：CubeMX 6.16.1 的 MDK-ARM 生成器只写 AC5 配置（uvprojx 里没有 `<uAC6>`）。
本机 AC5 无有效许可，实测构建报 `C9555E: Failed to check out a license`；
而 AC6.23 可用（`armclang --version` 正常）。所以需要把 uvprojx 的每个 Target 加一行 `<uAC6>1</uAC6>`。

脚本：`tools/set_ac6.ps1`（幂等、UTF-8 无 BOM 写回）。

```bat
powershell -NoProfile -ExecutionPolicy Bypass -File tools\set_ac6.ps1 -Project firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx
```

**什么时候要跑**：全新生成的工程一定需要（板级模板生成时没有 `<uAC6>`）；2026-11-23 实测
"重新生成现有工程"会保留已打补丁的 uvprojx，但**不要依赖这一点**——`tools\build_firmware.cmd`
每次都幂等检查/补上，所以正常构建不需要人记这一步。
写回必须是**无 BOM UTF-8**：带 BOM 时 uVision 读工程失败，实测返回码 15 且不产生构建日志。

---

## 5. 一条命令构建

```bat
tools\build_firmware.cmd
```

内部做四件事：
1. `tools/setup_freertos.ps1`（M2 起）：若工程 `Middlewares/Third_Party/FreeRTOS` 不存在，从
   `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1` 复制（167 文件 / 3,009,492 B）；
   该目录 gitignore（可由脚本重建，来源/版本见 ADR-0009）；
2. `tools/sync_keil_sources.ps1`：把 `firmware/app|protocol|bsp` 与 `Middlewares/.../FreeRTOS` 的
   源码组/include 路径幂等注入 `uvprojx`（CubeMX 重新生成工程后也不会丢）；
3. `tools/set_ac6.ps1`：切到 Arm Compiler 6；
4. `UV4.exe -r <uvprojx> -j0 -o records\build\firmware_build.log`：全量 rebuild 并打印日志。
`-r` 是 rebuild all（clean build），保证每次都是全量编译，便于对比。

M2 起特别注意（ADR-0010）：
- FreeRTOS port 用 `portable/GCC/ARM_CM4F`（AC6 可编译；ST 示例的 RVDS port 是 AC5 专用）；
- SysTick 归 FreeRTOS，HAL 时基改 **TIM7**（`firmware/bsp/hal_timebase_tim7.c` 强定义 `HAL_InitTick`）；
- `Src/stm32h7xx_it.c` 里已删除 `SVC_Handler/PendSV_Handler/SysTick_Handler` 的生成实现；
  如果未来用 CubeMX 重新生成 `it.c`，必须再删一次，否则与 FreeRTOS port 重复定义。

**本轮实测结果（2026-11-23，AC6.23，0 error 0 warning；工程改名后复验一致）**：

| 项目 | 值 |
|---|---|
| Code | 13,298 B |
| RO data | 822 B |
| RW data | 16 B |
| ZI data | 1,792 B |
| 占用 Flash（Code+RO+RW） | 14,160 B / 1,048,576 B（≈1.35%） |
| 占用 RAM（RW+ZI） | 1,808 B |
| `.hex` 大小 / SHA256 | 39,815 B / `368D438349E9955DCEDF813A901702FB1286F87D6BCBDC79FAE8C4845E1FD811` |
| `.axf` SHA256（改名后） | `845DE04BB909461E72A24855FA8D371BFB23357AF4EC2D4EF38BCF98B02E9EE2` |
| `.map` SHA256（改名后） | `FAA631E666C6030628A00851D8EEE2B647CBF12CE90470885D066616CB5EDB21` |

> 改名说明（ADR-0005）：工程 2026-11-23 由 `firmware/M0_Bringup` 改名为 `firmware/h723_event_recorder`。
> **hex 哈希改名前后完全一致**（纯命名重构）。`.map`/`.axf` 哈希会变，因为两者包含工程/源文件路径名
> 与 DWARF 调试信息（大小 +152 B），不是功能变化；以当前构建值为准。

**可重复性**：连续两次 `tools\build_firmware.cmd`（都是全量 rebuild）生成的 hex SHA256 完全一致。
为此 `main.c` 里刻意没有用 `__DATE__`/`__TIME__`（否则二进制每次都不同，无法用哈希比对）。

**M2-T0（2026-11-25，FreeRTOS 接入）实测**：0 error 0 warning；Code 23,622 / RO 842 / RW 20 /
ZI 35,100 B；hex 68,930 B，SHA256 `64A2D4CCFCEEDD127C0358D55F2EE8C73355797BD4DE0464E17751DC0BAB2D2D`；
map：`ucHeap` 32,768 B，SysTick/PendSV/SVC 来自 `port.o`，TIM7/HAL_InitTick 来自 `bsp`。
详见 `records/build/2026-11-25_m2t0_evidence.md`。

---

## 6. 烧录与调试（2026-11-24 已实机验证）

工程里的调试配置（`MDK-ARM\h723_event_recorder.uvoptx`，CubeMX 生成）：

- 调试器：ST-LINK（`STLink\ST-LINKIII-KEIL_SWO.dll`，`nTsel=6`）
- Flash 算法：`STM32H72x-73x_1024.FLM`，`0x08000000`，大小 `0x100000`
- 板载 ST-LINK：STLINK-V3，序列号 `000400264D46500920373033`，固件 `V3J17M10B6S1`（**未升级**）

**实机结果**（NUCLEO-H723ZG，2026-11-24）：

```bat
"D:\Keil_v5\UV4\UV4.exe" -f firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx -j0 -o records\build\2026-11-24_flash_attempt1.log
```

日志显示 `Erase Done. Programming Done. Verify OK. Flash Load finished`，退出码 0 → **烧录/校验通过**。
注意两点（都已记录为 ISSUE/ADR）：

1. **`-f` 下载后目标不会自动运行**：需要按板上 B2 RESET（或 `pyocd reset -t stm32h723xx`）。
   这是 Keil Flash Download 的 “Reset and Run” 选项未勾选导致，不是固件问题（ISSUE-0004）。
   建议在 Keil GUI 里 `Options for Target → Utilities → Settings → Flash Download → Reset and Run` 勾上。
2. 工程里带模板 ST-LINK 序列号 `-D00(5BA02477)`，但本次实际下载**没有因此失败**（Keil 仍连上了本机 ST-LINK）。
   为稳妥起见，首次在 GUI 里调试前仍建议在
   `Options for Target → Debug → ST-Link Debugger → Settings` 确认选中的是实际探针。

不要为了让它“看起来通过”去改 Option Bytes 或升级 ST-LINK 固件。

**串口/调试实测证据**（详见 `records/measurements/2026-11-24_M0_serial/`）：
COM5 @115200 8N1 捕获到 `BOOT H723_EventRecorder M0 fw=0.1.0` 与递增 `tick=`；
pyocd 验证断点停在 `main`（PC=0x080033e8）、PB0 采样出现 0/1 翻转、复位可重复启动。

---

## 7. 失败定位速查

| 现象 | 先查什么 |
|---|---|
| `UV4` 返回 15，且没有构建日志 | 刚从脚本/编辑器写回的 `.uvprojx` 是否带 BOM 或 XML 损坏；用 `tools\set_ac6.ps1` 写回 |
| 日志出现 `C9555E Failed to check out a license` + `compiler5` | 工程还是 AC5；重跑 `tools\set_ac6.ps1`，确认日志首行是 `Using Compiler 'V6.23'` |
| CubeMX 生成后 `MX_USART3_UART_Init` 消失 | `.ioc` 里 `PD8/PD9` 是否都有 `.Mode=Asynchronous` |
| CubeMX 命令行卡住不返回 | 是否用了 `loadboard`（会弹 “Board Project Options” 对话框）；改用 `config load` |
| CubeMX 报找不到 H7 固件包 | `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1` 是否存在、`package.xml` 是否完整 |
| Keil 里设备是空的 / 找不到 STM32H723ZGTx | `D:\Local\Arm\Packs\Keil\STM32H7xx_DFP\4.1.3` 是否安装完整（已装好） |
| `-f` 烧录成功但串口没输出 | 是否下载后没有复位运行（ISSUE-0004）：按 B2 RESET 再看 |
| 串口选不到设备 | 选 `USB 串行设备 (COM5)`（VID_0483&PID_374F&MI_02），不是蓝牙 COM3/COM4 |

---

## 8. 本轮没有验证的事情

- **物理 RESET 键、USB 重插、LED 肉眼可见性、Keil GUI 断点**：待用户亲手确认（pyocd/串口已提供对应证据）。
- 板卡 PCB 修订、跳帽实际状态、正反面照片：待用户确认并归档。
- 固件包完整性（缺 `Projects/`、`Middlewares/`）：M0 用不到，但不算与官网 ZIP 完全一致。
- 更高速时钟（HSE 8 MHz 来自 ST-LINK MCO、550 MHz VOS0）：本轮刻意不做，见 `records/decisions/ADR-0003`。
- 电压/时钟实测（万用表/示波器）：未做。
