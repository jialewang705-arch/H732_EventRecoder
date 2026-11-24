# ADR-0007：M1 定时器/时间基准在 BSP 用直接寄存器初始化，不回写 .ioc

日期：2026-11-24｜状态：接受

## 背景与限制

- M0 的 `.ioc` 只启用了 CORTEX_M7/NVIC/RCC/SYS/USART3/板级 IP；`stm32h7xx_hal_conf.h` 中
  `HAL_TIM_MODULE_ENABLED` 被注释（CubeMX 未选 TIM 外设）。
- M1 计划原本写“改 `.ioc` 增加 TIM2/TIM6/PC13 EXTI 后重新生成”。实际评估发现：
  - `.ioc` 的 NVIC 编码（`true\:0\:0\:…`）、定时器参数键、EXTI 线配置需要反复与 CubeMX 生成结果对照，
    手改容易“看似成功、实际被 CubeMX 丢弃”（M0 已踩过 USART3 缺 `.Mode` 的坑）；
  - CubeMX 重新生成会重写 `uvprojx`/`hal_conf.h`/`.ioc`，增加构建风险；
  - 时间基准只需要 4 个寄存器（PSC/ARR/DIER/CR1）+ NVIC，代码可完整复核。
- 同时 `boot_id` 只用 RTC 备份寄存器，不启用 RTC 计数器/日历，也不需要 CubeMX 配 RTC。

## 备选方案

1. **手改 `.ioc` + CubeMX 重新生成**：与工具流程最一致，但字段易错、再生风险高，且要维护 NVIC 编码。
2. **启用 `HAL_TIM_MODULE_ENABLED` 后用 HAL_TIM_Base_Init**：需要改生成的 `hal_conf.h`；
   CubeMX 重新生成会把这行改回去，不是稳定做法。
3. **BSP 直接寄存器初始化 TIM2（采用）**：不依赖 HAL TIM 模块与 `.ioc`；纯逻辑抽到
   `timebase_math` 做主机单测；`TIM2_IRQHandler` 在 BSP 内实现（未与生成代码冲突）。

## 最终决定及理由

- TIM2 时间基准：`firmware/bsp/timebase.c` 直接配置寄存器（1 MHz、32 位自由运行、更新中断扩展 64 位），
  NVIC 优先级在 BSP 设置；不改 `.ioc`。
- boot_id：`firmware/bsp/boot_id.c` 使用 `RTC->BKP0R` + UID，仅启用 RTCAPB 时钟与备份域写访问。
- TIM6（240 Hz）在 T3 同样在 BSP 配置；PC13 按键在 T4 再决定 EXTI 或主循环轮询（同样不依赖 `.ioc`）。
- 约定：**“时钟树/主外设（USART3、GPIO 初始）”以 `.ioc` 为事实来源；“精确定时/时间戳类外设”在 BSP 用寄存器
  初始化并写注释与单测**。两边互不覆盖。

## 代价/风险

- `.ioc` 不再完整描述所有外设：新人只看 `.ioc` 会漏掉 TIM2/TIM6/EXTI；必须在 `docs/M1_PLAN.md`、
  `firmware/bsp/*.c` 注释和 ADR 中明确（本文即记录）。
- 寄存器配置需要对照 RM0468 复核（时钟来源、位定义），不享受 CubeMX 的校验；已用“运行时读回 tbclk”
  和串口时间戳单调性做间接验证。
- 如果将来迁移到 CubeMX/CMSIS-Toolbox 统一管理或上 RTOS（M2），可再把 TIM2/TIM6 移回 `.ioc`，
  届时用“同一固件行为 + 时间戳不变”回归。
- CubeMX 重新生成不会碰 BSP 源码，因此风险低于手改 `.ioc`；这是选择它的主要原因。

## 验证方法与证据

- `tbclk=96000000`、`tb_rc=0`（运行时自报，`boot_id_reset_capture.txt`）；
- 时间戳单调、Δt≈501,984 µs（48 个间隔）；
- 主机单测覆盖 compose/resolve/跨回绕（`tests/host/test_timebase.c`）；
- `records/build/2026-11-24_m1_t1_evidence.md`、`records/sessions/2026-11-24_04_m1_t1.md`。

## 何时重新评估

- M2 引入 RTOS 后，若时间基准需要与 RTOS tick 统一，重新评估是否入 `.ioc`/改用 CMSIS-RTOS 定时器。
- 需要 TIM2 作为其他用途（编码器/PWM）时，必须重新规划定时器资源并更新本文。
