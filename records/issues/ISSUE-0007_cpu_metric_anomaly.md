# ISSUE-0007：B1 触发帧后 health `cpu` 显示 92%（待物理按键复现）

状态：**开放（2026-11-26 更新）**。不影响 B1 帧/窗口/导出的数据正确性。
2026-11-26 在 `0.8.2-rtos-m2diag` 上用软件模拟与引脚级 B1 注入均**未复现**；需物理 B1 按键最终确认。

## 现象

- 固件 `0.7.6-rtos-t6`，环境 B1 物理触发帧测试（`records/measurements/2026-11-25_B1_frame/`）；
- 同一 boot 空闲时 `cpu=4%`；按 B1 触发一帧后，后续 HEALTH 行 `cpu=92%` 并持续（至少 50 s）；
- 对照：**UART `'T'` 触发**同样一帧，导出后 `cpu=4%`；
- 关闭/重开串口 5 s 不能复现 92%；
- 其他指标正常：`hz=240`、`heap=19,664` 稳定、任务 HWM 不变、`st=BBBBR`、loop 计数正常
  （acq 240/s、cmd 50/s、win/exp ~1/s）。

## 已知背景

- `cpu` 来自 FreeRTOS runtime stats + DWT CYCCNT：`cpu% = 100 - idle_run_time/total_time`；
- 该口径把 ISR 时间算进被打断的任务（通常 idle），本身不是精确 CPU 占用（见 T6 证据）；
- FreeRTOS 10.3.1 的 runtime stats 对 32 位计数器回绕**没有完整保护**（tasks.c 里
  `if(ulTotalRunTime > ulTaskSwitchedInTime)` 的 else 分支只做 coverage marker），
  回绕时可能丢一个统计段；CYCCNT @480 MHz 约 8.95 s 回绕一次。

## 2026-11-26 排查进展（未复现，收窄范围）

在当前 `0.8.2-rtos-m2diag`（M3-T1a + M2 诊断钩子）上加入 `rt i=<idle_delta> t=<total_delta>` 原始计数后：

1. **软件模拟按键**（UART `'B'` → `send_trigger(button)`）：cpu 4–5%，`rt i≈184M / t≈192M`；
2. **引脚级注入**（pyocd 临时把 PC13 设为输出并拉高 200 ms，恢复输入；`btn=1`、导出 `ok=1`）：
   cpu 仍 5%，`rt i≈184M / t≈192M`；
3. 同 boot 的 UART `'T'` 帧对照：cpu 5%，原始计数正常。

结论：
- 当前固件下，软件/引脚级 B1 路径**不产生持续高 cpu**；92% 更可能是 **0.7.6 时期统计口径/回绕**，
  或只在**机械按键抖动/长按**时出现；
- **保持开放**，需物理 B1 按键在当前固件上再抓一次 `rt i/t` 才能下结论；不能声称已修复。
- 记录：`records/measurements/2026-11-26_M2_diag/`（`issue7_sim_raw.bin`、`issue7_pin_b1_raw.bin`）。

## 待验证假设

1. health 的 `cpu` 计算在 B1 触发后的某个回绕/长阻塞窗口里出现统计偏差（最可能）；
2. B1 EXTI/命令路径引入了高频但未计入 `btn` 的唤醒/中断（需用 EXTI/IRQ 计数验证）；
3. runtime stats 的 idle 计数被某段长时间“idle 未切换”影响（需读 idle counter 原始值）。

## 下一步排查（T8 或之后）

1. 在 HEALTH 行临时加 `idle_rt/total_rt` 原始值或 `d_idle/d_total`，复现后判断是统计偏差还是真实占用；
2. 用 DWT 在 SysTick/EXTI ISR 里累加 ISR 周期，区分 ISR 负载；
3. 若确认是 runtime stats 口径问题，在 T6 文档标注该字段“仅供趋势”、或改为自定义 idle 计数；
4. 若确认是 B1 路径高频唤醒，检查 EXTI pending/PR 清除与 button hook。

## 影响

- 不阻塞 M2 验收：B1 帧 CRC/seq/ts/flags 全部正确；`win ok=1`、`exp ok=1`；
- 仅 `cpu` 参考值在该场景不可信，已记录待排查。
