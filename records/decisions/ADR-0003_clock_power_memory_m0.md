# ADR-0003：M0 的时钟、供电与内存放置选择

日期：2026-11-23｜状态：接受（M0 临时基线，后续里程碑会改）

## 背景与限制

- 用户要求“可靠时钟/电源初始配置，不先追最高主频”。
- NUCLEO-H723ZG（MB1364）板级事实（UM2407 Rev 6）：
  - HSE 默认来自 ST-LINK 的 MCO，固定 8 MHz，接 PH0（SB45 ON、SB44/SB46 OFF）；
  - 板载 LSE 32.768 kHz 晶振；
  - 电源默认由 ST-LINK-V3E USB 5 V 供电（JP2 [1-2]），JP5 选 VDD_MCU=3V3（默认）；
  - 用户 LD1/LD2/LD3 = PB0/PE1/PB14（高电平点亮）；B1 用户键 = PC13；VCP 默认 = USART3（SB12/SB19 ON）。
- H723 内部有 LDO 与 SMPS 两种 VCORE 方案；MB1364 原理图中未发现 SMPS 外部元件
  （搜索 `SMPS`/`VLX` 无匹配），只有 `VDDLDO_x` 引脚与 `SB56 BYPASS_REG`，即**板级按内部 LDO 使用**。
- STM32H723ZG：1 MB Flash、SRAM 总计 564 KB（含 128 KB DTCM + 432 KB system RAM），
  Cortex-M7 最高 550 MHz（需要 VOS0 等条件）。

## 备选方案

1. 直接上 550 MHz（VOS0 + HSE/MCO 或 HSI PLL）：性能好看，但 M0 不需要，且引入更多电源/闪存等待、
   Cache、时序相关变量，不利定位“第一个灯亮不亮”的问题。
2. 保持 CubeMX 板级默认：HSI 64 MHz → PLL1 → 192 MHz SYSCLK，HCLK 96 MHz，APB 48 MHz，
   VOS2 + LDO——本轮采用。
3. HSE 8 MHz（ST-LINK MCO）作为 PLL 源：频率更准，但把“ST-LINK 是否供 MCO”耦合进最小固件，
   与“先证明板子+下载链路”目标冲突。

## 最终决定及理由

M0 使用 **CubeMX 板级默认时钟**（生成代码可核对，`Src/main.c` 的 `SystemClock_Config()`）：

- 供电：`HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY)`；`USE_PWR_LDO_SUPPLY` 编译宏；
- 电压等级：`PWR_REGULATOR_VOLTAGE_SCALE2`（VOS2）；
- 时钟源：HSI 64 MHz → PLL1（M=4, N=12, P=1）→ **SYSCLK 192 MHz**；
- 总线：AHB /2 → HCLK 96 MHz；APB1/2/3/4 /2 → 48 MHz；D1/D3 相关 48 MHz；
- Flash 等待：`FLASH_LATENCY_1`；
- 外设：USART3 内核时钟 = D2PCLK1（48 MHz，见 `stm32h7xx_hal_msp.c` 的
  `RCC_USART234578CLKSOURCE_D2PCLK1`），115200 8N1。
- 内存放置：链接器把 RW/ZI/栈放在 **AXI SRAM @0x24000000**（DFP 默认 IRAM 布局），
  DTCM `0x20000000` 未使用；栈 1 KB、堆 512 B；I/D Cache 未开启（M0 不依赖 Cache 行为）。

## 代价/风险

- 192 MHz/96 MHz HCLK 不是最高性能：M1/M2 的吞吐评估要重新标定，不能把 M0 数字当性能结论。
- 栈/堆放在 AXI SRAM：将来用 DMA 时要关注 Cache 一致性与 MPU 属性（M3 的事）；DTCM 更适合放
  实时关键数据，后续会把中断栈/关键缓冲迁移到 DTCM 并重新记录。
- LDO 判断来自 UM2407 与原理图文本检索，**未用万用表实测**；实物阶段要测 VDD_MCU=3.3 V、
  VCORE/VDDLDO 约 1.0–1.2 V，并确认 SB56/BYPASS_REG 未被改动。
- 堆 512 B 只是 CubeMX 默认，当前固件不用 malloc；一旦引入动态内存要重新评估。

## 验证方法与证据

- 生成代码：`firmware/M0_Bringup/Src/main.c`（`SystemClock_Config`、`MX_GPIO_Init`）、
  `Src/stm32h7xx_hal_msp.c`（USART3 时钟/引脚）。
- 构建/链接：`records/build/2026-11-23_M0_evidence.md`（Entry 0x080002cd、`__initial_sp`=0x24000710）。
- 板级依据：`references/hardware/H723_UM2407.pdf` §7.4/7.5/7.6、`H723_MB1364_E01.pdf`、
  `references/hardware/H723_datasheet.pdf` 首页特性表。
- **未验证**：实测电压、实际主频（需示波器/MCO 输出或 DWT 测量）、串口波形。

## 何时重新评估

- 实物通电后（M0 硬件验收）：实测电压与 MCO/时钟；
- M1/M2：事件记录需要吞吐或精确时间戳时，评估 HSE 8 MHz PLL 与更高主频；
- M3：DMA + Cache 开启时，重新设计内存放置与 MPU 配置。

## 附注（2026-11-23 工程改名后）

本文引用的 `firmware/M0_Bringup/Src/main.c` 等路径，在工程改名为 `firmware/h723_event_recorder`
之后对应 `firmware/h723_event_recorder/Src/main.c`（ADR-0005）。改名是纯命名重构：
同一份时钟/供电/内存配置，hex 哈希不变，因此本文结论不受影响。
