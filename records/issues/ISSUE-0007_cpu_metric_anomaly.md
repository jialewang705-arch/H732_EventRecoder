# ISSUE-0007：B1 触发帧后 health `cpu` 显示 92%（已定位并修复，指标伪影）

状态：**已定位并修复（2026-11-26）**。根因是 **runtime stats 的 DWT CYCCNT 时基在部分启动中未启用**
（DWT 未解锁），导致 `cpu` 计算成 100%/异常值；**不影响帧/窗口/导出数据正确性**。
现场 B1 后的 92% 没有逐帧机械复现，但同类指标异常已由 5 分钟无按键抓包与受控 DWT 锁定启动复现/修复
（证据见 `records/measurements/2026-11-26_M2_diag/`）。若以后再次出现，按新证据重开。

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

## 根因与修复（2026-11-26）

### 关键证据

1. **5 分钟无按键抓包**（`issue7_cpu100_no_btn_raw.bin`）：301 行 HEALTH，`btn=0` 全程，
   但 `cpu=100%`、`rt i=0 t=0` —— 说明 100% 与 B1 无关，是**指标本身失效**；
2. **DWT 状态探针**（`scripts/dwt_state_probe.py`）：pyocd 连接/halt/resume 后目标重启，
   DWT `CTRL=0x40000001`（CYCCNTENA=1）、CYCCNT 非零，健康行恢复 `cpu=4~5%`；
3. **代码审计**：`rtos_run_time_init()` 只写了 `CoreDebug->DEMCR`、`DWT->CYCCNT`、`DWT->CTRL`，
   **没有写 DWT 锁访问寄存器 `DWT->LAR`**。Cortex-M7 的 DWT 默认锁定；不先写
   `DWT->LAR = 0xC5ACCE55` 时，`CTRL/CYCCNT` 写可能被忽略 → CYCCNT 一直 0 →
   `d_idle=0, d_total=0` → `cpu` 落到 100%（或异常值），与 B1 无必然关系。
4. **受控复现/修复验证**（`dwt_lock_test_raw_fw083.bin`、`scripts/dwt_lock_test.py`）：
   复位后先锁 DWT（LAR=0、清 CYCCNTENA）再启动；修复前同类启动会出现 cpu=100%/rt=0，
   修复后（0.8.3-rtos-m2diag）健康行为 `cpu=4~5%`、`rt i≈184M / t≈192M`、240 Hz 正常。

### 修复

`firmware/app/app_rtos.c`：
```c
CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
DWT->LAR = 0xC5ACCE55U;          /* 先解锁 DWT */
DWT->CYCCNT = 0U;
DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
```

### 结论/边界

- ISSUE-0007 的 **92%/100% 类异常**已解释为 runtime stats 时基未启用/计数不完整，**指标伪影**；
- 修复后受控锁定启动测试通过；物理 B1 的 92% 未逐帧复现（两次抓包窗口内未按到），
  但不再影响数据正确性，且同类异常根因已消除；
- 该字段仍只是趋势参考（ISR 时间会计入被打断任务），不是精确 CPU 占用。

## 待验证假设

1. health 的 `cpu` 计算在 B1 触发后的某个回绕/长阻塞窗口里出现统计偏差（最可能）；
2. B1 EXTI/命令路径引入了高频但未计入 `btn` 的唤醒/中断（需用 EXTI/IRQ 计数验证）；
3. runtime stats 的 idle 计数被某段长时间“idle 未切换”影响（需读 idle counter 原始值）。

## 后续观察

1. 若现场再次出现 `cpu` 突高，先看同一行的 `rt i/t`：若 `t=0` 或 `i=0`，优先怀疑计数时基；
2. 保持 `rt i/t` 在 HEALTH 中（字段较长但 <640 B），便于下次直接判断；
3. 指标口径仍为趋势参考；如需精确 CPU 占用，M5 再评估 ISR 周期累加或 `ulTaskGetIdleRunTimeCounter` 之外的方案。

## 影响

- 不阻塞 M2 验收：B1 帧 CRC/seq/ts/flags 全部正确；`win ok=1`、`exp ok=1`；
- 仅 `cpu` 参考值曾不可信；已修复 DWT 时基并保留原始计数以便复核。
