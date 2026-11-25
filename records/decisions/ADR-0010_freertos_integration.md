# ADR-0010：FreeRTOS 集成方式（SysTick 归 RTOS、HAL 时基 TIM7、port 与中断处理器归属）

日期：2026-11-25｜状态：接受（M2-T0 已验证）

## 背景

M2 引入 FreeRTOS 时遇到三个必须一起决定的冲突点：

1. **SysTick 归属**：HAL 默认用 SysTick 做 `HAL_IncTick`；FreeRTOS 的 Cortex-M port 也把 SysTick 当调度 tick；
2. **内核异常处理器归属**：`SVC_Handler` / `PendSV_Handler` / `SysTick_Handler` 应由 FreeRTOS port 提供，
   但 CubeMX 生成的 `stm32h7xx_it.c` 里已有同名空实现/`HAL_IncTick`；
3. **port 选择**：ST 的 NUCLEO-H723ZG FreeRTOS 示例是 AC5（`<uAC6>0</uAC6>`），用
   `portable/RVDS/ARM_CM4F`（`__asm` 嵌入式汇编）；本工程必须用 AC6（AC5 无许可，ADR-0002）。

## 备选方案

- SysTick：
  a) 让 HAL 继续用 SysTick，FreeRTOS 用别的定时器做 tick —— 需要改 port，复杂；
  b) **FreeRTOS 用 SysTick，HAL 时基换 TIM7**（ST 常见做法，采用）。
- 处理器归属：
  a) 在 `FreeRTOSConfig.h` 里把 `vPortSVCHandler/xPortPendSVHandler/xPortSysTickHandler`
     宏映射到 `SVC_Handler/PendSV_Handler/SysTick_Handler`，并删除 `it.c` 里的三个定义（采用）；
  b) 保留生成处理器、在内部调用 FreeRTOS 函数 —— 破坏 naked/异常返回约定，不采用。
- Port：
  a) `portable/GCC/ARM_CM4F`（armclang 支持 GNU 内联汇编，ST H7 示例同款 CM4F 行为，采用，已编译验证）；
  b) `GCC/ARM_CM7/r0p1`（备选，未试）；
  c) RVDS port（仅 AC5，不适用）。

## 决定

1. **Port = `Source/portable/GCC/ARM_CM4F`**，已完成 AC6.23 编译/链接/运行验证。
2. **SysTick 归 FreeRTOS**（1 kHz tick）；**HAL 时基 = TIM7**：
   - `firmware/bsp/hal_timebase_tim7.c` 强定义 `HAL_InitTick`，按当前 PCLK1 配置 TIM7 1 ms；
   - `TIM7_IRQHandler` 只调用 `HAL_IncTick()`；HAL tick 与 RTOS tick 独立，实测有约 10 ms 固定偏移。
3. **内核异常处理器**：
   - `FreeRTOSConfig.h` 定义 `vPortSVCHandler→SVC_Handler`、`xPortPendSVHandler→PendSV_Handler`、
     `xPortSysTickHandler→SysTick_Handler`；
   - `Src/stm32h7xx_it.c` 删除这三个由 CubeMX 生成的空实现（保留 DebugMon 等）；
   - **注意**：如果以后用 CubeMX 重新生成 `it.c`，需要再次删除/屏蔽这三个 handler，否则重复定义。
     本项目 M1 起已不再用 CubeMX 重新生成（ADR-0007），风险可控。
4. **FreeRTOSConfig.h** 放在工程 `Inc/`（由我们维护，CubeMX 不生成同名文件）：
   1 kHz tick、heap_4 32 KiB、`configCHECK_FOR_STACK_OVERFLOW=2`、`configMAX_SYSCALL_INTERRUPT_PRIORITY=5`。
5. 应用层用 FreeRTOS 原生 API（任务/队列/通知），CMSIS-RTOS2 暂不使用。

## 代价/风险

- `it.c` 是“生成文件”，被手工修改；需要记录并防止误重生成（已在 BUILD.md/本 ADR 标注）。
- TIM7 被 HAL 时基占用，后续若需要基础定时器要另选（TIM6 已用于 240 Hz 采样节拍）。
- HAL tick 与 RTOS tick 是两条时间轴（TIM7 vs SysTick），跨它们做测量时要注明；
  应用层时间戳仍用 TIM2 的 64 位 µs（M1 已有）。
- 32 KiB heap 是否够 5 个任务/队列，T1 用 heap 水位验证后再调整。

## 验证与证据

- M2-T0 构建：AC6 0 error 0 warning，Code 23,622 / ZI 35,100 B；
- map：`SysTick_Handler/PendSV/SVC` 来自 `port.o`、`TIM7_IRQHandler`/`HAL_InitTick` 来自
  `hal_timebase_tim7.o`、`ucHeap` 32,768 B；
- 板上串口：`BOOT … M2 fw=0.7.0-rtos-t0` + `RTOS t0 tick/hal/heap/hwm` 每秒递增；
- 证据：`records/build/2026-11-25_m2t0_evidence.md`、
  `records/measurements/2026-11-25_M2_T0_rtos/`。

## 何时重新评估

- T1 创建 5 个任务/队列后，若 heap 最低水位 < 4 KiB：先减栈/队列，再考虑把 heap 调大或改静态分配。
- 若需要 DMA/以太网（M3）时 Cache 打开，FreeRTOS 与 DMA 缓冲的 Cache 维护另立 ADR。
- 若必须回到 CubeMX 生成 `it.c`，考虑改用 `#if 0` 包裹生成 handler，或增加后处理脚本。
