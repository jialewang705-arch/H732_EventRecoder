---
id: KB-S2B-001
stage: S2b（RTOS 先导；S4 会深入）
tags: [FreeRTOS, scheduler, queue, semaphore, mutex, task-notification, priority-inversion]
status: draft
evidence: [app_rtos.c, FreeRTOSConfig.h, task_*.c, app_uart.c, health log]
---

# S2b：RTOS 先导——调度、队列、信号量、互斥量、任务通知

> 这节回答你问的：“调度、信号量、互斥等概念，以及我们当前到底用了哪些 RTOS 功能”。
> 它是 S4（FreeRTOS 深入）的**先导**：先建立“任务—队列—同步”的直觉和项目映射，S4 再进内核源码。

## 0. 本阶段结束后你应该能

1. 说清任务状态、优先级抢占、tick 和上下文切换；
2. 区分队列 / 二进制信号量 / 计数信号量 / 互斥量 / 任务通知，并知道各自适用场景；
3. 解释优先级反转和优先级继承；
4. 把本项目 5 个任务、5 个队列、1 个互斥量、1 个二进制信号量、任务通知一一对上；
5. 说清“哪些 RTOS 功能我们没用、为什么”；
6. 回答“为什么 acq 最高、health 最低”“为什么 UART 用互斥量而不是信号量”。

## 1. RTOS 到底解决什么问题

裸机程序是“一个超级循环 + 中断”：所有事情按顺序做，一个慢操作会拖住所有事情。
RTOS 提供：

- **任务**：多个独立执行流，各自有栈和优先级；
- **调度**：按优先级/就绪状态决定谁运行；
- **阻塞/唤醒**：等队列、等信号量、延时，不占 CPU；
- **同步/通信**：队列、信号量、互斥量、通知，解决并发和资源共享；
- **时间**：tick、延时、超时。

代价：上下文切换开销、RAM（每任务栈/TCB）、优先级/并发 bug 的调试成本。

一句话：**RTOS 用“任务 + 调度 + 同步”把“实时性”和“模块解耦”做出来，但你必须为共享资源负责。**

## 2. 调度器：任务状态、优先级、tick

### 2.1 任务状态

```text
                创建
                 │
                 ▼
   Running ◀──▶ Ready ──(等队列/信号量/延时/事件)──▶ Blocked
      │                                            │
      └──────────(被更高优先级抢占)────────────────┘
                 Suspended（vTaskSuspend，手动挂起）
```

- **Running**：当前占 CPU 的任务；
- **Ready**：可运行，等待调度（同优先级按时间片/轮转，取决于配置）；
- **Blocked**：等队列/信号量/延时/通知，**不占 CPU**；
- **Suspended**：被显式挂起，不参与调度。

本项目健康行 `st=BBBBR` 就是 5 个任务的状态（B=Blocked、R=Running）。

### 2.2 优先级与抢占

- 本项目任务优先级（数值越大越高）：
  acq 6 > cmd 5 > window 4 > export 3 > health 1 > idle 0；
- `configUSE_PREEMPTION=1`：更高优先级任务一旦就绪，可立即抢占当前任务；
- tick（1 kHz，1 ms）用于延时、超时、同优先级时间片；
- 任务切换最终由 **PendSV** 异常完成（最低优先级），保存/恢复上下文（寄存器、栈指针）。

### 2.3 上下文切换保存什么

切换时保存的是“任务继续运行所需的最小现场”：

- CPU 通用寄存器（R4–R11 等，由 PendSV/port 保存；R0–R3/R12/LR/PC/xPSR 由硬件异常帧保存）；
- 任务栈指针（PSP）；
- 切换回来后从上次 PC 继续。

任务栈就是用来放这些现场 + 函数调用局部变量的，所以每个任务都要独立栈。

## 3. 任务间通信：队列（Queue）

### 3.1 队列的语义

- **固定深度、固定元素大小**的 FIFO；
- 发送是**拷贝**（把元素复制进队列存储区），接收是拷贝出来；
- 发送/接收都可以阻塞并带超时；
- ISR 里只能用 `...FromISR` 版本，并传 `woken` 做 `portYIELD_FROM_ISR`；
- 队列满/空有返回值，项目据此计数丢弃，不阻塞 ISR。

### 3.2 本项目的 5 个队列

| 队列 | 深度 × 元素 | 生产者 → 消费者 | 作用 |
|---|---|---|---|
| `g_q_sample_ts` | 16 × `uint64_t` | TIM6 ISR → acq 任务 | 采样时间戳 |
| `g_q_trigger` | 4 × `app_trigger_msg_t` | cmd 任务 → window 任务 | 触发事件 |
| `g_q_uart_rx` | 32 × `uint8_t` | USART3 ISR → cmd 任务 | 串口命令字节 |
| `g_q_export` | 2 × `app_export_msg_t` | window → export | 窗口槽位描述（含指针） |
| `g_q_free_slots` | 2 × `uint8_t` | export → window（令牌） | 双缓冲槽位空闲令牌 |

注意 `g_q_export` 里放的是 `records` **指针**（指向槽位 960 条数据），不是拷贝 23 KB；
槽位在 export 归还令牌前不能被复用——这是“零拷贝 + 生命周期契约”的例子。

## 4. 同步：信号量、互斥量、任务通知

### 4.1 二进制信号量（Binary Semaphore）

- 只有 0/1 两个状态，用于“事件发生/完成”通知；
- 没有“拥有者”概念，任何任务/ISR 都可以 give；
- 本项目 `g_uart_tx_done`：
  - UART TC 中断里 `xSemaphoreGiveFromISR`；
  - export 任务 `xSemaphoreTake(..., 4000ms)` 等发送完成；
  - 超时则 abort + 计数。

### 4.2 互斥量（Mutex）

- 本质是带“拥有者”的二进制信号量；
- 谁 take 谁 give；支持**优先级继承**（priority inheritance）；
- 用于保护共享资源（如 UART 发送）；
- 本项目 `g_uart_tx_mutex`：
  - export 发 23 KB 帧时持有；health 打日志也要 take；
  - 保证日志字节不会插进帧中间；
  - 等待上限 1 s，拿不到就丢日志（`g_uart_log_drops++`），不阻塞采集。

### 4.3 为什么 UART 用互斥量而不是二进制信号量？

- 互斥量有拥有者，能防止“非持有者 give”；
- 有优先级继承：如果低优先级任务持有锁、高优先级任务等锁，低优先级会临时被提升，
  减少“中优先级任务插队”导致的优先级反转；
- 语义上“保护资源”比“通知事件”更贴切。

### 4.4 计数信号量（Counting Semaphore）

- 初值 N，可表示“N 个资源/令牌”；
- 本项目用**队列装令牌**模拟（`g_q_free_slots` 深度 2），不是 `xSemaphoreCreateCounting`；
  效果类似“2 个槽位可用”，但队列多携带一个 `uint8_t` 槽号，窗口任务需要知道槽号。

### 4.5 任务通知（Task Notification）

- 每个任务有一个 32 位通知值/计数，**最轻量**的同步方式；
- 只能“点对点”通知某个任务，不能多消费者；
- 本项目 cmd 任务：
  - UART RX ISR `vTaskNotifyGiveFromISR(g_task_cmd)`；
  - B1 EXTI 钩子也 `vTaskNotifyGiveFromISR`；
  - cmd 任务 `ulTaskNotifyTake(pdTRUE, 20ms)` 醒来处理；
- 比“建一个信号量”省 RAM/开销，适合单一消费者事件。

### 4.6 事件组 / 流缓冲 / 软件定时器

FreeRTOSConfig 里这些功能是打开的（`configUSE_EVENT_GROUPS=1`、`configUSE_STREAM_BUFFERS=1`、
`configUSE_TIMERS=1`），但**本项目目前没有使用**：

- 事件组：适合“多个事件位组合等待”，项目用队列/通知即可；
- 流缓冲：适合字节流，项目帧是固定 23 KB，不需要；
- 软件定时器：项目用硬件 TIM6/TIM2/TIM7，不需要软件定时器；
  但 `configUSE_TIMERS=1` 会创建 timer task（占 heap/栈），S4 会讲它的开销。

## 5. 本项目 RTOS 功能使用矩阵

| 功能 | 是否使用 | 项目位置/说明 |
|---|---|---|
| 任务 | ✅ | acq/cmd/window/export/health 5 个 + idle + lwIP 线程 |
| 队列 | ✅ | 5 个（见上表） |
| 二进制信号量 | ✅ | `g_uart_tx_done`（UART TC → export） |
| 互斥量 | ✅ | `g_uart_tx_mutex`（export/health 串行化 UART） |
| 计数信号量 | ❌ | 用 `g_q_free_slots` 令牌队列替代 |
| 任务通知 | ✅ | cmd 任务被 UART/B1 ISR 通知 |
| 事件组 | ❌（已编译） | 未使用 |
| 流缓冲 | ❌（已编译） | 未使用 |
| 软件定时器 | ❌（已编译） | 未创建 app 定时器；timer task 仍存在 |
| 静态分配 | ❌ | `configSUPPORT_STATIC_ALLOCATION=0`，全动态 |
| heap_4 | ✅ | 32 KiB `ucHeap` |
| runtime stats | ✅ | DWT CYCCNT + `cpu`/`rt i/t` |
| 栈溢出检查 | ✅ | `configCHECK_FOR_STACK_OVERFLOW=2`，钩子死循环 |
| malloc 失败钩子 | ✅ | `vApplicationMallocFailedHook` 死循环 |

当前 heap：32,768 B，空闲 **12,624 B**（min 相同），说明没有持续泄漏；T2 加 TCP 缓冲时要再核。

## 6. 一条完整的调度/阻塞链（面试可画）

```text
TIM6 ISR (240 Hz, prio 6)
  → xQueueSendFromISR(sample_ts) → portYIELD_FROM_ISR
  → acq 任务 (prio 6) 被唤醒，取 ts、生成样本、写 ring
  → acq 阻塞回队列，idle/低优先级任务获得 CPU

UART RX ISR (prio 6)
  → byte 入 g_q_uart_rx + vTaskNotifyGiveFromISR(cmd)
  → cmd (prio 5) 处理 'T'/'X'/'B'，发 trigger

B1 EXTI (prio 7)
  → 通知 cmd → cmd 发 trigger

trigger → window (prio 4) 取空闲槽位、填 960 条窗口 → g_q_export
export (prio 3) 组帧 → take UART mutex → send async → 等 done（或超时）
health (prio 1) 每秒打一行；拿不到 UART mutex 就丢日志（logdrop）
```

这条链能解释：为什么 acq 优先级最高（采样不能丢）、health 最低（可丢/可慢）、
UART 互斥量保证帧完整、导出慢不阻塞采集（双缓冲 + 优先级）。

## 7. 优先级反转与死锁

### 7.1 优先级反转

```text
低优先级 L 持有锁
高优先级 H 等锁 → 阻塞
中优先级 M 就绪 → 抢占 L（因为 L 优先级低）
→ H 被 M 间接拖延
```

互斥量的**优先级继承**：L 持锁时临时提升到 H 的优先级，减少 M 插队时间。
本项目 UART 互斥量有优先级继承；但持锁时间较长（2 s 帧发送），所以 health 等锁超时就丢日志，
不让高优先级采集等锁。

### 7.2 死锁的四个条件（了解）

互斥、占有且等待、不可抢占、循环等待。项目规避：

- 锁的获取有超时（1 s/4 s），不无限等；
- 不在持锁时再去拿另一把锁（无嵌套锁）；
- ISR 不拿互斥量（ISR 里不能阻塞）。

## 8. 任务栈、heap 与 RTOS 内存

- 每个任务有自己的栈，创建时从 FreeRTOS heap 分配（本项目 `xTaskCreate` 动态）；
- 栈大小用 word 指定：acq 512 words = 2 KiB，cmd/health 384 words = 1.5 KiB 等；
- 队列/信号量/TCB 也从 heap 分配；
- `heap_4`：首次适配 + 合并相邻空闲块，适合反复分配/释放；
- 栈溢出检查 `configCHECK_FOR_STACK_OVERFLOW=2`；健康行 HWM 用于提前发现栈快满；
- 任务栈不是主栈：中断用 MSP，任务用 PSP；主栈 1 KiB 给启动/中断用。

## 9. CMSIS-RTOS V2 wrapper 与两套 API

- 我们的应用任务用 **FreeRTOS 原生 API**（xTaskCreate/xQueue...）；
- lwIP 的 ST `sys_arch.c` 用 **CMSIS-RTOS V2**（osThreadNew/osMessageQueue...）；
- CMSIS wrapper 只是薄封装，底层仍是同一个 FreeRTOS 内核；
- 所以工程里同时存在两套 API，但共享同一个调度器/heap；
- 面试可答：应用层用原生 API，lwIP 适配层用 CMSIS-RTOS V2，避免重写 sys_arch。

## 10. 面试问答（30 秒版）

**Q1：任务有哪些状态？怎么切换？**
A：Running/Ready/Blocked/Suspended；高优先级就绪可抢占；tick 处理延时/超时；
PendSV 做上下文切换，保存寄存器/栈指针。

**Q2：队列和信号量的区别？**
A：队列传数据（拷贝，固定元素大小，可阻塞）；信号量只传“状态/计数”，用于同步。
项目：5 个队列传时间戳/触发/字节/窗口描述/槽位令牌；二进制信号量传 UART 完成事件。

**Q3：互斥量和二进制信号量区别？**
A：互斥量有拥有者、支持优先级继承，用于保护资源；二进制信号量无拥有者，用于事件通知。

**Q4：优先级反转是什么？怎么解决？**
A：低优先级持锁，高优先级等锁，中优先级插队；互斥量优先级继承可缓解；设计上缩短持锁/超时/避免嵌套锁。

**Q5：任务通知 vs 信号量？**
A：通知更轻量、点对点、每任务一个；适合单一消费者事件；多消费者/需要计数对象时用队列/信号量。

**Q6：为什么 acq 优先级最高、health 最低？**
A：采样 240 Hz 不能丢/不能等；health 是 1 Hz 监控，可丢日志/可延迟；优先级反映实时性需求。

**Q7：heap_4 有什么特点？**
A：首次适配 + 相邻空闲块合并，减少碎片；动态分配有开销/不确定性，实时系统尽量静态/池化。

## 11. 自测题（合上文档回答）

1. Running/Ready/Blocked 的区别？任务等队列时处于什么状态？
2. 队列发送是拷贝还是引用？本项目哪个队列放了指针？为什么安全？
3. 二进制信号量和互斥量各用在项目哪里？为什么 UART 用互斥量？
4. 任务通知用在哪些 ISR？为什么不用信号量？
5. 优先级反转怎么发生？本项目怎么规避？
6. 本项目哪些 RTOS 功能“编译进来了但没用”？为什么？
7. 任务栈和主栈有什么区别？栈溢出怎么发现？
8. heap_4 的分配策略？为什么实时系统要少用动态分配？

> 答完回复我（关键词即可）。之后可以进 S3（环形缓存/窗口/帧协议/CRC），
> 或先做 S4（FreeRTOS 深入：就绪表/调度源码/上下文切换/PendSV）。
