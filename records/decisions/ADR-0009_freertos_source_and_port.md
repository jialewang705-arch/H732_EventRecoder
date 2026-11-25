# ADR-0009：M2 使用 STM32CubeH7 v1.12.1 自带 FreeRTOS V10.3.1（ST 源，非独立 FreeRTOS 仓库）

日期：2026-11-25｜状态：接受（M2 起点）

## 背景

- M2 需要 FreeRTOS 与 CMSIS-RTOS2 封装；M1 的 H7 固件包是自组装的（缺 Middlewares，ISSUE-0003）。
- 必须与已用的 STM32CubeH7 **v1.12.1**（tag commit `f5c0b7a2…`）保持同代，避免 HAL/RTOS 版本错配。
- 工程使用 **Arm Compiler 6.23**（AC5 无许可，ADR-0002），而 ST 示例的 Keil 工程是 AC5
  （`<uAC6>0</uAC6>`），其 FreeRTOS port 选的是 `portable/RVDS/ARM_CM4F`（`__asm` 嵌入式汇编，AC5 专用）。

## 备选方案

1. **ST 包内 FreeRTOS（采用）**：从 STM32CubeH7 v1.12.1 取 `Middlewares/Third_Party/FreeRTOS`
   （V10.3.1 + CMSIS_RTOS_V2 + 全 portable 目录），与 HAL 同代、许可清晰（MIT）。
2. 独立 FreeRTOS-Kernel 仓库最新版：版本与 ST HAL 无绑定，但 CMSIS-RTOS2 封装/port 需另配，
   与 ST 示例差异大，M2 学习/排查成本高。
3. CMSIS-FreeRTOS（ARM 官方）：API 封装不同，与 ST 工程结构不一致。

## 决定

- 使用 **ST 包内 FreeRTOS V10.3.1**：
  - 来源：STM32CubeH7 tag `v1.12.1`，commit `f5c0b7a2b1f6eb26fde150f72edb2d7deb647066`；
  - 安装：`D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1\Middlewares\Third_Party\FreeRTOS`；
  - 校验：`records/environment/2026-11-25_freeRTOS_manifest.txt`
    （167 文件 / 3,009,492 B / manifest SHA256 `95BD733A…37A1`）。
- **Port 选择**：优先 `Source/portable/GCC/ARM_CM4F`（armclang 支持 GNU 内联汇编；
  ST 的 H7 示例同样用 ARM_CM4F port，只是 AC5 用 RVDS 版），在 M2-T0 做编译验证；
  若 AC6 不兼容，退回 `portable/GCC/ARM_CM7/r0p1` 或改用 CMSIS-FreeRTOS（需另立 ADR）。
- 应用层优先使用 **FreeRTOS 原生 API**（任务/队列/通知/信号量），
  CMSIS-RTOS2 作为对照/备选；理由：学习价值高、路径短、便于讲清调度与优先级。
- 内存：`heap_4`，容量初定 **32 KiB**（可调）；任务/队列创建在初始化阶段完成，
  运行期不做动态分配；用栈高水位与 heap 统计验证有界性。

## 代价/风险

- ST 包只有 FreeRTOS `Source/`（无根 LICENSE；`Source/LICENSE` 为 MIT），已随包复制。
- AC6 与 GCC port 的兼容性需要实测（M2-T0 第一个验证点）；若失败，改用 CMSIS-FreeRTOS 会改变
  代码结构与学习路径，需要记录并重估计划。
- HAL 的 SysTick 会被 FreeRTOS 接管：必须把 HAL 时基改到 TIM7（或其它定时器），否则 `HAL_Delay`
  与 RTOS tick 冲突；这是 M2-T0 的第二个验证点。
- ST 示例的 `FreeRTOSConfig.h` 基于 AC5 + 示例工程，只作参考；我们的配置需按 M2 任务/内存预算重写，
  不能照抄。

## 验证方法与证据

- FreeRTOS 文件 manifest（见上）；
- M2-T0：AC6 编译 + 链接通过、最小任务运行、串口打印任务心跳、map 中 FreeRTOS 段与堆大小可查；
- M2 计划：`docs/M2_PLAN.md`；后续验收记录在 `records/measurements/`、`records/acceptance/`。

## 何时重新评估

- 若 AC6 编译 GCC port 失败且修复成本高 → 评估 CMSIS-FreeRTOS 或 RVDS port + AC5（不可行，AC5 无许可）。
- 若 M3 需要 lwIP，需同时补 `Middlewares/Third_Party/LwIP`（ISSUE-0003），版本与 FreeRTOS 同包。
