# ISSUE-0003：自组装的 H7 固件包缺 Projects/Middlewares（M3 依赖已补齐）

状态：**基本解决（2026-11-25）**：FreeRTOS、lwIP、`Drivers/BSP`、`Utilities/CPU`、
`Projects/NUCLEO-H723ZG`（LwIP 示例 + Templates）已补齐；仅 `Documentation/` 与其它板卡 Projects 未取，
**M2/M3 不再阻塞**。

## 环境

- `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1`（本会话组装，来源见 ADR-0001）
- 原有：`package.xml`、`README.md`、`LICENSE.md`、`Release_Notes.html`、`Drivers/`
- 2026-11-25 已补 FreeRTOS + **lwIP 2.1.2 + BSP + Utilities + NUCLEO-H723ZG 示例**（见下）
- 仍缺（非阻塞）：`Documentation/`、其它板卡的 `Projects/`

## 2026-11-25 补充 M3 依赖（已校验）

- 来源：STM32CubeH7 tag `v1.12.1`，commit `f5c0b7a2…`；BSP 子模块固定 commit（见 ADR-0011）
- 新增内容：
  - `Middlewares/Third_Party/LwIP`（**lwIP 2.1.2**，370 文件）
  - `Drivers/BSP/STM32H7xx_Nucleo`（15）、`Components/lan8742`（15）、`Components/Common`（16）
  - `Utilities/CPU`（7）
  - `Projects/NUCLEO-H723ZG/Applications/LwIP`（92）、`Templates`（24）
- 合计 **539 文件 / 7,524,111 B**；
  清单 `records/environment/2026-11-25_lwip_bsp_manifest.txt`
  （整体 `manifest_sha256 = 8B3FC371CEA8E840A2771B783FA37C29221B1195FDCFF6E62B8E415F034750D8`）
- 获取方式：主仓库 tree 由已有 sparse clone 列出；文件经 jsDelivr/raw.githubusercontent 下载
  （github.com 的 git fetch 在本时段被网络重置）；BSP 子模块用 codeload 固定 commit 的 tar.gz 解压。
- 说明：只取 NUCLEO-H723ZG 需要的示例与 Templates，其它板卡示例未取。

## 2026-11-25 补充 FreeRTOS（已校验）

- 来源：`https://github.com/STMicroelectronics/STM32CubeH7` tag `v1.12.1`
- commit：`f5c0b7a2b1f6eb26fde150f72edb2d7deb647066`
- 获取方式：`git clone --depth 1 --branch v1.12.1 --filter=blob:none --sparse` +
  `git sparse-checkout set Middlewares/Third_Party/FreeRTOS`（只拉所需路径）
- 目标：`D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1\Middlewares\Third_Party\FreeRTOS`
- 内容：**167 个文件 / 3,009,492 B**；内核 **FreeRTOS V10.3.1**
  （`Source/include/task.h` 中 `tskKERNEL_VERSION_NUMBER "V10.3.1"`），含
  `Source/CMSIS_RTOS_V2`、`Source/portable/{GCC,RVDS,IAR,MemMang,...}`
- 校验清单：`records/environment/2026-11-25_freeRTOS_manifest.txt`
  （逐文件 SHA256；整体 `manifest_sha256 = 95BD733A7E3BBE6EF8F8DEBBD58554FC3C6D29454B71DC8728E952ED6C6837A1`）
- 说明：`Middlewares/Third_Party/FreeRTOS` 在 ST 仓库里只有 `Source/`（无根目录 LICENSE；
  许可证在 `Source/LICENSE`，随包已复制）。

## 现象与影响（历史）

- M0（裸机 HAL 最小工程）不引用上述目录，CubeMX 能识别包版本并成功生成/构建，所以 **M0 不阻塞**。
- 到 M2（FreeRTOS）、M3（lwIP/以太网）、M4（BSP/传感器驱动）时需要 Middlewares 或 Projects/BSP。
- 2026-11-25 补 FreeRTOS 后，M2 阻塞解除；M3/M4 仍需 `Projects/`/`Drivers/BSP/`（届时应先补）。

## 已做的验证

- CubeMX 日志：`New firmware version: STM32Cube FW_H7 V1.12.1`（`records/build/cubemx/gen_m0_03.log`）
- 生成工程和 0 error/0 warning 的构建：`records/build/2026-11-23_M0_evidence.md`
- HAL/CMSIS 关键文件存在性检查：`stm32h723xx.h`、`startup_stm32h723xx.s`、`system_stm32h7xx.c`、
  `stm32h7xx_hal_uart.c` 等齐备。
- 2026-11-25：FreeRTOS 文件清单/SHA256 已生成；`task.h` 版本已读回。

## 当前处理

- M2 直接使用已补齐的 FreeRTOS；构建脚本不依赖 CubeMX 重新生成（`tools/sync_keil_sources.ps1` 注入源码组）。
- `Projects/`/`Drivers/BSP/` 留到 M3/M4 前再补（ST 仓库同样方式 sparse clone 即可），并更新本文。

## 修复与回归

- M2 回归标准：FreeRTOS 能编译链接（AC6 + 选定 port）、任务/队列跑通、M1 A1–A8 关键场景不回归；
  记录 port 选择与 manifest。
- 剩余项：`Projects/`、`Utilities/`、`Drivers/BSP/`（M3/M4 前补齐，届时关闭本 ISSUE）。
