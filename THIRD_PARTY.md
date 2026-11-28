# Third-Party Components and Licenses

本仓库的原创代码/文档采用根目录 `LICENSE`（MIT）。以下第三方组件的许可**不被 MIT 覆盖**，
各自保留原许可；发布/再分发时需保留相应版权与许可声明。

## 1. 固件依赖（本地存在，但 `Drivers/`、`Middlewares/` 被 `.gitignore` 排除）

| 组件 | 版本/来源 | 许可 | 在本项目中的用途 |
|---|---|---|---|
| STM32CubeH7 HAL/LL + BSP | STM32Cube_FW_H7 V1.12.1（ST） | ST 的 BSD-3-Clause 风格许可（见 `Drivers/*/LICENSE.md`） | MCU 外设、ETH/PHY BSP |
| CMSIS Device / Core | STM32CubeH7 / Arm | Apache-2.0（CMSIS）+ ST 声明 | 启动、寄存器、内核 |
| FreeRTOS Kernel | ST 包内 V10.3.1（Amazon/FreeRTOS） | MIT（见 `Middlewares/.../FreeRTOS/Source/LICENSE`） | RTOS 调度/队列/信号量 |
| lwIP | ST 包内 2.1.2（SICS） | BSD-3-Clause（见 `Middlewares/.../LwIP/COPYING`） | TCP/IP、netconn |
| CMSIS-RTOS V2 wrapper | ST 包内 | Apache-2.0 | lwIP `sys_arch` 适配 |
| LAN8742A BSP | ST | ST BSD-3-Clause 风格（见 `Drivers/BSP/Components/lan8742/LICENSE.md`） | 板载 PHY |
| STM32CubeMX 生成代码 | STM32CubeMX 6.16.1-RC2 | 随生成代码的 ST 条款 | 时钟/外设初始化骨架 |

> `Drivers/`、`Middlewares/` 不随仓库分发（体积/可复现性原因）。新克隆需按
> `docs/BUILD.md`、`tools/setup_m3_deps.ps1`、`tools/setup_freertos.ps1` 从
> STM32CubeH7 V1.12.1 重新生成/复制，并保留其许可文件。

## 2. 构建/主机工具（不随仓库分发二进制）

| 工具 | 用途 | 许可/说明 |
|---|---|---|
| Keil MDK / Arm Compiler 6 | 构建/烧录 | 商业许可，用户自备 |
| STM32CubeMX | 工程生成 | ST 许可，用户自备 |
| pyOCD | 调试辅助 | Apache-2.0（用户自备） |
| Python 3 / pyserial | 主机工具 | PSF / BSD；`pyserial` 由用户安装 |
| Claude/DeepSeek 辅助 | 文档/代码协作 | 不作为运行时依赖 |

## 3. 档案中的二进制/地图

`records/releases/*/` 下的 `.hex`/`.map` 包含上述第三方代码的编译结果；
再分发时请同时保留本文件与第三方许可说明。它们不是独立开源代码。

## 4. 图片来源

`hardware/photos/`、`records/measurements/` 中的板卡/原理图照片为项目记录；
引用 ST/第三方原理图时请遵循原文档的使用条款。供应商 PDF 不随仓库分发。

## 5. 联系方式/更正

若发现遗漏的第三方组件或许可声明，请开 issue 或在仓库中补充。
