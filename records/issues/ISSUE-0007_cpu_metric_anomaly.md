# ISSUE-0007：B1 触发帧后 health `cpu` 显示 92%（待排查）

状态：**开放（2026-11-25）**。不影响 B1 帧/窗口/导出的数据正确性。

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
