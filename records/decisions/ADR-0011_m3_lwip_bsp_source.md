# ADR-0011：M3 依赖来源（ST lwIP 2.1.2 + BSP LAN8742A，随 STM32CubeH7 v1.12.1）

日期：2026-11-25｜状态：接受（M3 起点）

## 背景

M3 需要以太网/lwIP 与板级 PHY 驱动，而 M1/M2 使用的自组装 H7 固件包只含 `Drivers/CMSIS`、`Drivers/STM32H7xx_HAL_Driver`。
M3 需要：

- `Middlewares/Third_Party/LwIP`（lwIP 源码 + ST 的 `system/OS`、`system/arch` 移植层）；
- `Drivers/BSP/STM32H7xx_Nucleo`（NUCLEO 板级初始化）与 `Components/lan8742`（PHY 驱动）、`Components/Common`；
- `Projects/NUCLEO-H723ZG/Applications/LwIP/*` 与 `Templates` 作为 ST 官方参考（ETH 初始化、MPU/Cache、lwIP 配置）；
- `Utilities/CPU`（可选，用于 CPU 统计/示例）。

## 备选方案

1. **沿用 STM32CubeH7 v1.12.1 同代内容（采用）**：与 HAL/FreeRTOS 完全同代，BSP/例子可直接参考；
   lwIP 为 ST 包内 **2.1.2**。
2. FreeRTOS/lwIP 官方独立仓库最新版：版本新，但与 ST HAL 示例、ST 的 `sys_arch`/`ethernetif` 差异大，
   且需要自己配 PHY 驱动，M3 风险高。
3. 不使用 ST 例子，自己从零写 ETH MAC 驱动 + PHY：学习价值高但远超 M3 预算，且与“先做出来、可验证”冲突。

## 决定

- 依赖来源：STM32CubeH7 **tag v1.12.1**，commit `f5c0b7a2b1f6eb26fde150f72edb2d7deb647066`；
- lwIP **2.1.2**（ST 包内 `Middlewares/Third_Party/LwIP`，含 `system/OS/sys_arch.c`、`system/arch`）；
- BSP 子模块固定 commit（来自 `.gitmodules`）：
  - `stm32h7xx-nucleo-bsp` @ `9f1a34f3af4d7a02da939c094131a90833be4a0c`
  - `stm32-lan8742` @ `9f365d062b3cfae33859acd50e5df932e815b76a`
  - `stm32-bsp-common` @ `736c320f2b2b7367c852c152dc1f2a3c047b804c`
- 存放：先补入 `D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1` 对应路径（与 M2 FreeRTOS 同策略），
  M3-T0 再按构建需要复制/引用到工程（工程内 vendor 目录 gitignore）；
- 校验清单：`records/environment/2026-11-25_lwip_bsp_manifest.txt`
  （539 文件 / 7,524,111 B / manifest SHA256 `8B3FC371…50D8`）；
- **RTOS 适配路线**：使用 ST 的 `system/OS/sys_arch.c` + FreeRTOS V10.3.1 包内 **CMSIS-RTOS V2 wrapper**
  （`Source/CMSIS_RTOS_V2/cmsis_os2.c/.h`）；CMSIS-RTOS 仅作为 lwIP 的适配层，
  我们的应用任务继续用 FreeRTOS 原生 API（两边共享同一内核）。
  为兼容 wrapper 与我们的工程，T0 调整了 `FreeRTOSConfig.h`：
  `configMAX_PRIORITIES=56`、`INCLUDE_xSemaphoreGetMutexHolder=1`、
  `USE_CUSTOM_SYSTICK_HANDLER_IMPLEMENTATION=1`（SysTick 仍由 FreeRTOS port 提供）。
  （原计划用 CMSIS-RTOS V1 wrapper；V1 有 4 个 unused-parameter 警告且与 V2 接口并存易混，
  T0 编译验证后改用 V2。）
- 参考例子：**`LwIP_HTTP_Server_Netconn_RTOS`**（NO_SYS=0 + FreeRTOS + netconn），
  而不是裸机 `LwIP_TCP_Echo_Server`（NO_SYS=1）。

## 代价/风险

- ST 的 RTOS lwIP 例子基于 FreeRTOS V10.0.1 + CMSIS-RTOS V1；我们改用 V10.3.1 + **CMSIS-RTOS V2**
  wrapper（ST `sys_arch.c` 同时支持 V1/V2 条件编译），T0 已编译/链接通过；运行期在 T1 验证；
- 例子时钟为 **HSE BYPASS 8 MHz（ST-LINK MCO）→ 520 MHz SYSCLK / 260 MHz HCLK**，
  我们当前是 HSI PLL 192 MHz；M3-T0 先在现有时钟下验证 ETH/RMII，不行再评估是否切 HSE（切换后需重跑
  M1/M2 回归，不能默默改）；
- 例子启用 MPU/Cache 与 D2 SRAM（0x30000000）DMA 描述符；我们 M0 的 MPU 配置不同，需要 T0 审计，
  原则：ETH DMA 描述符/缓冲放在 D2 SRAM 且 **non-cacheable**（或做 cache 维护），不能想当然；
- 网络/主机侧：需要网线、电脑网口（或 USB 网卡）；M3 开始前确认连接条件。

## 验证

- 文件清单/SHA256 manifest（见上）；
- M3-T0：lwIP + BSP + CMSIS-RTOS wrapper 在 AC6 下编译链接、ETH 初始化、能 ping/ARP；
- 若失败：记录错误与网络状态，退回 LwIP_HTTP_Server_Netconn_RTOS 的原始文件逐项对比。
