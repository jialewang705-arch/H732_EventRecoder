---
id: KB-S2-001
stage: S2
tags: [MCU, interrupt, NVIC, timer, timebase, FreeRTOS, DWT]
status: draft
evidence: [bsp/timebase.c, bsp/tim6_sample.c, bsp/hal_timebase_tim7.c, FreeRTOSConfig.h, stm32h7xx_it.c, health log]
---

# S2：定时器、中断与时间基准（TIM2/TIM6/TIM7/SysTick/DWT）

> 先合上 S1 的时钟树图：S2 讲“这些时钟怎么变成时间、谁在什么时候打断 CPU、ISR 里能做什么”。
> 目标：能画出 5 个时间源的分工，能解释 64 位 µs 时间戳的竞争处理，能回答 NVIC 优先级与
> FreeRTOS FromISR 的约束。

## 0. 本阶段结束后你应该能

1. 说清中断从触发到返回的硬件流程（压栈、向量取址、尾链、异常返回）；
2. 说清 NVIC 优先级数值方向，以及 `configMAX_SYSCALL_INTERRUPT_PRIORITY=5` 的含义；
3. 画出 TIM2/TIM6/TIM7/SysTick/DWT 五个时间源分别给谁用、优先级多少；
4. 解释 TIM2 为什么是 1 MHz、为什么需要 64 位扩展、读 `hi/CNT/hi` 在防什么；
5. 算出 TIM6 的 PSC/ARR，解释 240 Hz 为什么实际是 239.98 Hz；
6. 解释 ISR 只入队/通知、任务做重活的原因；
7. 解释 DWT 是 CPU 周期计数、32 位会回绕，以及 ISSUE-0007 的 DWT 未解锁坑。

## 1. 中断基础：CPU 被“打断”时发生什么

### 1.1 硬件流程（Cortex-M7）

```text
外设事件（TIM6 更新、USART RXNE、EXTI 边沿...）
  → NVIC 挂起该中断（pending）
  → 若优先级高于当前执行，CPU 在当前指令边界响应：
       1) 硬件自动压栈：R0–R3、R12、LR、PC、xPSR（异常帧）
       2) 从向量表取 ISR 地址，跳到 ISR
       3) ISR 执行：清外设标志、处理、return
       4) 异常返回：硬件从栈帧恢复寄存器/PC，回到被打断处
```

几个术语：

- **抢占（preemption）**：高优先级中断可以打断低优先级 ISR；
- **尾链（tail-chaining）**：一个 ISR 返回时若还有 pending 中断，不完整出栈，直接进下一个；
- **延迟（latency）**：从中断事件到 ISR 第一条指令的时间，受优先级、当前临界区、Flash/Cache 等影响；
- **异常返回**：不是普通函数 return，硬件用 LR 里的 `EXC_RETURN` 决定回到线程/Handler 模式、用 MSP/PSP。

### 1.2 NVIC 优先级：数值越大，优先级越低

Cortex-M 的 NVIC 优先级是“**数值越小越高**”。本项目 `configPRIO_BITS=4`，所以有 16 级（0–15）：

| 数值 | 含义 |
|---|---|
| 0 | 最高（最紧急） |
| 5 | `configMAX_SYSCALL_INTERRUPT_PRIORITY` 阈值 |
| 15 | 最低（HAL tick 等） |

`configMAX_SYSCALL_INTERRUPT_PRIORITY=5` 的含义：

> **优先级数值 ≥ 5 的 ISR 才能调用 FreeRTOS 的 `...FromISR()` API**；
> 数值 < 5（更紧急）的 ISR 不允许调用 RTOS API，否则会破坏内核临界区。

本项目实际优先级：

| 中断 | 优先级 | 调 RTOS FromISR API？ |
|---|---|---|
| TIM2 更新（71 min 一次） | 5 | 不调（只 `s_hi++`） |
| TIM6 采样 240 Hz | 6 | 调（`xQueueSendFromISR` + yield） |
| USART3 RX | 6 | 调（队列/通知） |
| B1 EXTI | 7 | 调（`vTaskNotifyGiveFromISR`） |
| ETH | 7 | M3 lwIP 用 |
| TIM7 HAL tick | 15 | 不调（只 `HAL_IncTick`） |

> 注意：任务优先级（0–55，数值越大越高）和中断优先级（0–15，数值越小越高）是两套东西，
> 不要混。FreeRTOS 任务优先级 6 和中断优先级 6 没有可比关系。

### 1.3 ISR 设计原则（本项目就是这么做的）

1. **短**：只清标志、取时间戳、入队/通知，不在 ISR 里做 CRC、组帧、浮点大运算、阻塞等待；
2. **不阻塞**：ISR 里不能 `vTaskDelay`、不能等信号量（只能 `FromISR` 非阻塞版本）；
3. **清标志**：TIM 的 `UIF`、USART 的 RXNE/ORE、EXTI 的 `PR1`，不清会反复进中断；
4. **共享变量**：ISR 与任务共享的变量要 `volatile`，但 `volatile` 只防优化、不保证原子性；
   多字节/结构体通信用队列/临界区；
5. **优先级**：调用 RTOS API 的 ISR 必须 ≥5；越紧急的 ISR 数值越小，但不要滥用高优先级。

## 2. 五个时间源的分工

| 时间源 | 频率/分辨率 | 用途 | 中断优先级 | 谁实现 |
|---|---|---|---|---|
| **TIM2** | 1 MHz（1 µs），32 位自由运行 + 高位扩展 | 应用 64 位 µs 时间戳 | 5 | `bsp/timebase.c` |
| **TIM6** | 240 Hz（4.1667 ms） | 采样节拍，ISR 发时间戳队列 | 6 | `bsp/tim6_sample.c` |
| **TIM7** | 1 kHz（1 ms） | HAL 的 `HAL_GetTick()`/超时 | 15 | `bsp/hal_timebase_tim7.c` |
| **SysTick** | 1 kHz（1 ms） | FreeRTOS 调度 tick | 15（内核） | FreeRTOS port |
| **DWT CYCCNT** | 192 MHz（CPU 周期） | runtime stats / `cpu` 指标 | 无中断 | `app_rtos.c` |

一句话：**TIM2 给“时间戳”，TIM6 给“采样节拍”，TIM7 给 HAL，SysTick 给 RTOS，DWT 给统计。**

## 3. TIM2：1 MHz + 64 位 µs 时间戳

### 3.1 配置（`bsp/timebase.c`）

- 时钟：APB1 定时器时钟 **96 MHz**（PCLK1 48 MHz ×2）；
- `PSC = 96 − 1 = 95` → 计数器 1 MHz（1 µs 一格）；
- `ARR = 0xFFFFFFFF` → 32 位自由运行，计到 2^32−1 后回绕；
- 使能更新中断 `UIE`，优先级 5；
- 启动 `CEN`。

### 3.2 为什么需要“高位扩展”

32 位 @1 MHz 只能表示 2^32 µs：

```text
2^32 µs = 4,294,967,296 µs ≈ 4294.97 s ≈ 71.58 min
```

超过 71 分钟就回绕，单靠 CNT 无法区分“第 2 圈”。做法：

- TIM2 每次回绕产生更新中断，ISR 里 `s_hi++`；
- 读时间戳时把 `hi` 和 `CNT` 拼成 64 位：
  `us = ((uint64_t)hi << 32) | cnt`；
- 64 位 µs 的覆盖时间约 **58 万年**，项目寿命内不会回绕。

### 3.3 回绕边界的竞争：为什么读 `hi → CNT → hi`

如果只读 `hi` 再读 `CNT`，可能发生：

```text
读 hi = 10
（此时 TIM2 从 0xFFFFFFFF 回绕到 0，hi 变成 11）
读 CNT = 100
→ 错误组合 (hi=10, cnt=100)，时间戳倒退
```

项目做法（`timebase_now_us`）：

```c
hi_a = s_hi;
cnt_a = TIM2->CNT;
hi_b = s_hi;
if (hi_a == hi_b) {
    return compose(hi_a, cnt_a);      // 读 CNT 期间没溢出
}
return resolve(hi_a, cnt_a, hi_b, TIM2->CNT); // 溢出了，用第二次 hi/CNT
```

`resolve` 的规则：若两次 `hi` 不同，以**第二次的 hi + 重读的 CNT** 为准。
这是“读快照”的经典方法；两次读之间只有极短窗口，发生两次溢出的概率可忽略。

### 3.4 为什么不用 `HAL_GetTick()`？

- `HAL_GetTick()` 是 1 ms 分辨率，项目要 **µs** 时间戳；
- `HAL_GetTick()` 是 32 位 ms，49.7 天回绕；TIM2 扩展后是 64 位 µs；
- TIM2 自由运行，读时间戳不需要进内核/关中断，开销小。

> 面试点：能说“32 位 1 MHz 约 71.6 分钟回绕；用更新中断扩展高位；读 hi/CNT/hi 防边界竞争”。

<为什么本项目需要us时间戳？>


## 4. TIM6：240 Hz 采样节拍

### 4.1 PSC/ARR 计算（`tim6_sample_calc`）

- 定时器时钟 96 MHz；固定先把计数器降到 1 MHz：`PSC = 96−1 = 95`；
- 1 MHz 下每 4.1667 ms 一个 tick：`ARR = (1,000,000 / 240) − 1`；
- 整数除法：`1,000,000 / 240 = 4166.67`，代码用四舍五入 `(1,000,000+120)/240 = 4167`，
  `ARR = 4166`；
- 实际周期 = 4167 µs → 实际频率 = 1,000,000 / 4167 = **239.9808 Hz**（误差约 −0.008 Hz，33 ppm）；
- 所以健康行 `hz=239/240` 是正常的量化误差，不是丢中断。

### 4.2 ISR 里做什么（RTOS 版）

```text
TIM6 更新中断（prio 6）
  → 清 UIF
  → s_isr_count++
  → timebase_now_us() 取时间戳
  → s_cb(ts)  // RTOS 下 = app_rtos_sample_isr
       → xQueueSendFromISR(g_q_sample_ts, &ts)
       → portYIELD_FROM_ISR(woken)
```

- ISR **不生成样本、不写环**；acq 任务（prio 6）从队列取时间戳后再做；
- 队列深度 16，满了就 `g_acq_ts_drops++`（有界丢弃，不阻塞 ISR）；
- 如果 ISR 里直接做重活，会拉长中断延迟，影响其他中断/调度，这是设计大忌。

> 裸机 M1 版本里 `s_cb = app_m1_on_sample`，直接在 ISR 里生成样本/写环；M2 改成“ISR 只入队，
> 任务做重活”，这是 RTOS 化的关键变化。面试可以拿这个对比讲“ISR 越短越好”。

## 5. TIM7：HAL 的 1 ms 时基

- 配置：`PSC=95`、`ARR=999` → 1 MHz / 1000 = 1 kHz（1 ms）；
- 中断里只调 `HAL_IncTick()`，**不调用任何 RTOS API**，优先级 15；
- 通过**强定义** `HAL_InitTick` 覆盖 HAL 的 weak 版本，`HAL_Init`/`HAL_RCC_ClockConfig` 都会调用；
- 为什么不继续用 SysTick：SysTick 被 FreeRTOS 调度占用；两者都调 `HAL_IncTick` 会冲突。

注意：`HAL_Delay()` 是**忙等**，在 RTOS 任务里会占着 CPU，不推荐；任务延时用 `vTaskDelay`。
本项目只在初始化/错误路径用 HAL_Delay/HAL_UART_Transmit。

## 6. SysTick 与 FreeRTOS 调度

- FreeRTOS 的 port 用 SysTick 产生 **1 kHz 调度 tick**；
- `configTICK_RATE_HZ=1000`，SysTick 重装值 = `SystemCoreClock / 1000`（192 MHz → 192,000，24 位 SysTick 够用）；
- `SysTick_Handler` → `xPortSysTickHandler()`：更新 tick、检查延时到期、必要时触发 PendSV；
- **PendSV** 做上下文切换（最低优先级），**SVC** 启动第一个任务；
- 所以 `stm32h7xx_it.c` 里原来的 `SVC_Handler/PendSV_Handler/SysTick_Handler` 要删掉，
  否则和 port 里的定义重复（链接冲突），或把 HAL tick 和 RTOS tick 混在一起；
- `configKERNEL_INTERRUPT_PRIORITY=15`，PendSV/SysTick 用最低优先级，保证不抢占业务中断。

### tick 的用途

- `vTaskDelay/vTaskDelayUntil` 的时间单位；
- 任务超时（队列/信号量等待）；
- 健康任务每 1000 tick 打一行（`dt=1000ms`）；
- `xTaskGetTickCount()` 32 位，约 **49.7 天**回绕；项目用无符号减法算 dt，短期没问题。

## 7. DWT CYCCNT：runtime stats 与 `cpu` 指标

- DWT 是 Cortex-M7 的调试单元，`CYCCNT` 按 **CPU 时钟** 递增（本项目 192 MHz）；
- FreeRTOS `configGENERATE_RUN_TIME_STATS=1` 时：
  - `portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()` → `rtos_run_time_init()`；
  - `portGET_RUN_TIME_COUNTER_VALUE()` → `rtos_run_time_get()`（读 `DWT->CYCCNT`）；
- 每个任务有 runtime counter，`ulTaskGetIdleRunTimeCounter()` 取 idle 计数；
- health 里：`cpu% = 100 − idle_delta / total_delta × 100`；
- **32 位 CYCCNT @192 MHz 约 22.37 s 回绕**；FreeRTOS 10.3.1 对回绕处理不完美，
  所以不能只看 `cpu`，要结合 `rt i/t` 原始增量（这正是 ISSUE-0007 的教训）；
- **DWT 需要先解锁**：`DWT->LAR = 0xC5ACCE55`，再写 `CTRL/CYCCNT`；
  否则部分启动里 CYCCNT 恒 0 → `cpu=100%` 伪影（ISSUE-0007 已修复）。

> 面试点：`cpu` 是“非 idle 任务时间占比”的**趋势指标**，ISR 时间会被算进被打断的任务，
> 不是精确 CPU 占用；DWT 是 CPU 周期计数，不是定时器中断。

## 8. 中断优先级/并发再强调

1. NVIC 数值越小优先级越高；`configMAX_SYSCALL=5` 是“能否调用 FromISR API”的分界线；
2. 任务优先级数值越大越高，和 NVIC 相反；
3. `portYIELD_FROM_ISR(woken)`：ISR 里唤醒更高优先级任务后，让调度器在 ISR 返回时切换；
4. `volatile` 只保证每次都从内存读，不保证“读-改-写”原子；计数用 `volatile uint32_t` 在 32 位
   Cortex-M 上单次读写原子，但 `++` 不是原子（读+写），多写者要临界区/原子指令；
5. 临界区 `taskENTER_CRITICAL` 会关中断（到 `configMAX_SYSCALL`），要短；
6. 中断里不要 `printf`/浮点大运算/阻塞；本项目 UART 日志只在任务里，ISR 只入队。

## 9. 本阶段实验（约 30 min）

### 实验 A：算时间

1. TIM2 @1 MHz，32 位回绕多少秒？64 位 µs 回绕多少年？
2. TIM6：96 MHz → PSC=95 → 1 MHz；1,000,000/240 四舍五入为多少？ARR 多少？实际频率？
3. TIM7：PSC=95、ARR=999，中断周期多少 ms？
4. SysTick：192 MHz、1 kHz，重装值多少？24 位够不够？

### 实验 B：看代码/日志

```powershell
Select-String -Path firmware\bsp\timebase.c -Pattern 'PSC|ARR|UIE|NVIC|s_hi'
Select-String -Path firmware\bsp\tim6_sample.c -Pattern 'PSC|ARR|IRQHandler|s_cb'
Select-String -Path firmware\bsp\hal_timebase_tim7.c -Pattern 'PSC|ARR|HAL_InitTick|IRQHandler'
Select-String -Path firmware\h723_event_recorder\Inc\FreeRTOSConfig.h -Pattern 'configTICK_RATE_HZ|configMAX_SYSCALL|configPRIO_BITS'
```

要能指出：TIM2/TIM6/TIM7 各自的优先级；哪个 ISR 调了 RTOS API；为什么 TIM7 不调。

### 实验 C：看健康行

```text
HEALTH ... hz=240 ... q smp=0/1 ... | rt i=... t=...
```

- `hz` 是环 produced 差值按 dt 换算，不是固定 1 s；
- `rt i/t` 是 DWT 增量，若 `t=0` 说明计数时基没起来（ISSUE-0007）；
- `q smp=0/1` 说明 sample_ts 队列基本不积压。

## 10. 面试问答（30 秒版）

**Q1：中断从触发到返回的流程？**
A：外设置位→NVIC 挂起→硬件压栈/取向量→ISR 清标志处理→异常返回恢复现场；
高优先级可抢占，尾链减少出栈开销。

**Q2：NVIC 优先级怎么算？为什么 FromISR API 有优先级限制？**
A：数值越小越高，4 位 16 级；`configMAX_SYSCALL=5`，数值 ≥5 的 ISR 才能调 FromISR，
避免打断内核临界区；任务优先级是另一套，数值越大越高。

**Q3：为什么用 TIM2 做 64 位 µs？**
A：1 MHz 分辨率、自由运行；32 位 71.6 min 回绕，更新中断扩高位；读 hi/CNT/hi 防边界竞争；
HAL_GetTick 只有 1 ms/32 位，不够。

**Q4：240 Hz 为什么实际 239.98 Hz？**
A：1 MHz/240=4166.67，取整 ARR=4166 → 4167 µs，实际 239.9808 Hz，33 ppm 量化误差。

**Q5：为什么 SysTick 给 RTOS、TIM7 给 HAL？**
A：SysTick 是 Cortex-M 标准 tick，FreeRTOS port 直接用它做调度；HAL 也需要 1 ms tick，
若共用会冲突；TIM7 只 `HAL_IncTick`，不调 RTOS API，优先级最低。

**Q6：ISR 里为什么只入队/通知？**
A：ISR 越长，中断延迟越大、抖动越大；重活放任务，用队列/通知解耦，ISR 只传递事件/时间戳。

**Q7：DWT 是什么？为什么 cpu 会 100%？**
A：CPU 周期计数器，runtime stats 用它算 idle 占比；DWT 未解锁时 CYCCNT 恒 0 → cpu 100%；
32 位 192 MHz 约 22.4 s 回绕，不能只看 cpu，要看 rt i/t。

**Q8：`volatile` 能保证并发安全吗？**
A：不能，只保证每次访问内存；`++` 是非原子读改写；ISR/任务共享计数要临界区/原子操作/队列。

## 11. 自测题（合上文档回答）

1. TIM2 32 位 @1 MHz 回绕周期是多少？为什么需要 `s_hi`？
2. `timebase_now_us()` 为什么读 `hi → CNT → hi`？两次 hi 不同时用哪个？
3. TIM6 PSC/ARR 怎么算？为什么实际 239.98 Hz？
4. TIM7 的 PSC/ARR 是多少？它优先级多少？为什么设计上不调 `xQueueSendFromISR`
   （它是否满足“优先级 ≥5 才能调 FromISR”的条件）？
5. NVIC 数值 3 和 7 哪个优先级高？哪些 ISR 能调 FromISR API？
6. SysTick 和 HAL tick 为什么要分开？各自频率/优先级？
7. DWT CYCCNT 的频率是多少？32 位多久回绕？`rt i/t=0` 说明什么？
8. ISR 里做重活会有什么后果？本项目 TIM6 ISR 具体做了哪几件事？

> 答完回复我（关键词即可），我批改后进入 S3：环形缓存/窗口/帧协议/CRC。
A：
（1）(2^32-1)/1000000 = 4294.967s = 71.58min,如果不用s_hi没71.58sTIM2就会回绕，引入s_hi后可以将32位转为64位扩大可以表示的位数从而增加回绕的时间，避免运行时回绕
（2）因为在读取cnt时，可能会触发一次重装，此时前后两次不同，不同时取后者
（3）设定的TIM6为240HZ,但TIM6的频率为96Mhz，分频后为1Mhz，重装值只能为整数 = [1000000/240]，这样算出来实际的频率会有误差
（4）95和999，因为TIM7用于系统时钟，负责提供可靠的时间参考
（5）3优先级高，大于5的ISR可以调用API
（6）SysTick 被 FreeRTOS 调度占用；两者都调 `HAL_IncTick` 会冲突
（7）192Mhz，32位192 MHz约22.4 s回绕，`rt i/t` 是 DWT 增量，若 `t=0` 说明计数时基没起来
（8）ISR 越长，中断延迟越大、抖动越大；重活放任务，用队列/通知解耦，ISR 只传递事件/时间戳
TIM6 更新中断（prio 6）
  → 清 UIF
  → s_isr_count++
  → timebase_now_us() 取时间戳
  → s_cb(ts)  // RTOS 下 = app_rtos_sample_isr
       → xQueueSendFromISR(g_q_sample_ts, &ts)
       → portYIELD_FROM_ISR(woken)

### 11.1 S2 自测批改（2026-11-26）：**6.75 / 8（84%，通过）**

| 题 | 判定 | 得分 | 纠正 |
|---|---|---|---|
| 1 | ✅ 回绕 71.58 min、s_hi 扩 64 位 | 1.0 | 表述小错：“没 71.58 s”应为“没到 71.58 min”；64 位 µs 约 58 万年 |
| 2 | ⚠️ 方向对但表述含糊 | 0.75 | 应说：读 CNT 期间可能发生回绕；若前后两次 `hi` 不同，**以第二次 hi + 重读 CNT 为准** |
| 3 | ⚠️ 公式对，缺具体值 | 0.75 | 补：PSC=95、ARR=4166；1,000,000/240 四舍五入 4167；实际 239.9808 Hz |
| 4 | ⚠️ PSC/ARR 对，理由错 | 0.5 | TIM7 不是“系统时钟”，是 **HAL 的 1 ms tick**；且优先级 15 **≥5，技术上可以**调 FromISR，只是**不需要**（只 `HAL_IncTick`）。题目“不能调”应改成“为什么不调” |
| 5 | ✅ 3 更高；≥5 可调 | 1.0 | 把“大于 5”改成“**大于等于 5（≥5）**”更准确 |
| 6 | ⚠️ 只答了冲突，缺频率/优先级 | 0.75 | SysTick 1 kHz/内核优先级 15 给 RTOS；TIM7 1 kHz/15 给 HAL；两者别混 |
| 7 | ✅ 192 MHz、22.4 s、rt=0 含义 | 1.0 | 对；32 位 192 MHz 回绕 2^32/192e6 ≈ 22.37 s |
| 8 | ✅ ISR 后果 + TIM6 步骤 | 1.0 | 对；再记 TIM6 回调在 RTOS 下是 `app_rtos_sample_isr`，裸机下是 `app_m1_on_sample` |

**三条重点纠错**：
1. 第 4 题：TIM7 = HAL tick，不是系统时钟；优先级 15 满足 FromISR 条件，只是设计上不调；
2. 第 2 题：回绕竞争的处理规则要能一句话说清“hi 变了就用第二次的 hi + CNT”；
3. 第 3 题：要能报出 PSC=95、ARR=4166，而不只是“取整会有误差”。


<需要你补充RTOS相关的知识，例如调度、信号量、互斥等概念和应用，以及我们当前是否使用了这些RTOS中的功能>


## 12. 本阶段必须记住的 6 句话

1. 中断：外设事件 → NVIC → 硬件压栈/取向量 → ISR → 异常返回；ISR 要短、清标志、不阻塞。
2. NVIC 数值越小优先级越高；`configMAX_SYSCALL=5` 是 FromISR API 的门槛。
3. TIM2 1 MHz + 高位扩展 = 64 位 µs；读 hi/CNT/hi 防回绕竞争。
4. TIM6 240 Hz：PSC=95、ARR=4166，实际 239.98 Hz（33 ppm 量化误差）；ISR 只入队。
5. SysTick 给 FreeRTOS，TIM7 给 HAL，DWT 给 runtime stats；三者不要混。
6. ISR 只做“通知/入队”，重活在任务；`volatile` 不等于原子。
