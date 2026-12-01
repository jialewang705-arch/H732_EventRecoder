# S2c：RTOS 对象具体化（队列/信号量/互斥量/通知/事件组/流缓冲/软件定时器）

日期：2026-12-01；结合本项目 H723 EventRecorder 的真实代码路径。
状态：讲解稿（待自测/复述）。

## 0. 先记住一句话

**对象的名字不等于用途。**
同一个“信号量”既可能被当锁用，也可能被当事件通知用；用错就会出现优先级反转、丢事件、死锁。

本项目任务优先级（数字越大越高）：

```
acq 6 > cmd 5 > window 4 > export 3 > net 2 > health 1 > idle 0
```

## 1. 五个对象的区别（先看表）

| 对象 | 本质 | 有数据吗 | 有“所有者”吗 | 能否在 ISR 用 | 典型用途 | 本项目实例 |
|---|---|---|---|---|---|---|
| **队列 Queue** | 固定大小元素的 FIFO | 有（拷贝元素） | 无 | `FromISR` 版本 | 任务/ISR 之间传数据、保序 | `g_q_sample_ts`、`g_q_uart_rx`、`g_q_trigger`、`g_q_export`、`g_q_net_frame` |
| **二进制信号量** | 0/1 计数 | 无 | 无 | `FromISR` 版本 | 事件/完成通知（一个事件） | `g_uart_tx_done`、`s_net_tx_done` |
| **计数信号量** | 0..N 计数 | 无 | 无 | `FromISR` 版本 | 资源计数/多个事件 | 本项目**未直接用**；`g_q_free_slots` 用队列承担了“2 个窗口槽位”的计数 |
| **互斥量 Mutex** | 带所有者的二值锁 | 无 | **有** | **不能** | 保护共享资源 | `g_uart_tx_mutex`（USART3 日志 vs 帧导出） |
| **任务通知** | 每个任务一个 32-bit 值/计数 | 可带一个值 | 无（绑定任务） | `FromISR` 版本 | 轻量唤醒、单消费者事件 | UART RX/按键 → `cmd` 任务 |

### 队列
- `xQueueSend/xQueueReceive` 默认**拷贝**元素；大块数据应传指针（本项目 `g_q_net_frame` 传 `{ptr,len}`）。
- 队列满/空有阻塞与超时；ISR 用 `xQueueSendFromISR`，**不能在 ISR 阻塞**。
- 队列同时提供“数据 + 顺序 + 背压”；队列满时要有丢/等策略。
- 本项目：
  - `g_q_sample_ts`：TIM6 ISR → acq，16 深度，时间戳 u64；
  - `g_q_uart_rx`：USART3 RX ISR → cmd，32 深度，字节流；
  - `g_q_trigger`：cmd → window，4 深度，触发原因；
  - `g_q_export`：window → export，2 深度，窗口槽位/元数据；
  - `g_q_net_frame`：export → net，2 深度，帧指针；
  - `g_q_free_slots`：window 槽位“空闲令牌”，2 个槽位；它其实是一个**带 ID 的计数资源**。

### 二进制信号量
- 只表示“发生了一次/资源可用”，**不保存数据**。
- 适合 ISR → 任务：ISR `GiveFromISR`，任务 `Take`。
- 多次 Give 在 Take 之前只算一次（二值），会丢事件。
- 本项目：
  - `g_uart_tx_done`：USART3 TC 中断 → export，表示 23 KB 帧发完；
  - `s_net_tx_done`：net 任务 → export，表示 TCP 发送完成。
- **不能拿二进制信号量当锁**：它没有所有者/优先级继承，两个任务同时“Take”会都以为自己拿到。

### 计数信号量
- 值 0..N，用于“有 N 个资源/事件”：
  - 生产者 Give，消费者 Take；Take 到 0 就阻塞。
- 无所有者，不能在持有时“继承优先级”。
- 本项目没有直接用 `xSemaphoreCreateCounting`，因为窗口槽位还需要**槽位编号**（0/1），所以用了 `g_q_free_slots` 队列；若只需要“数量”不需要 ID，计数信号量更简单。

### 互斥量
- 有所有者：谁 Take 谁 Give；可在内部实现**优先级继承**。
- **不能在 ISR 使用**（ISR 没有任务上下文，不能阻塞/拥有）。
- 本项目 `g_uart_tx_mutex`：
  - health 日志和 export 帧都写 USART3，必须串行化；
  - health 拿锁失败 200 ms 就丢日志（`g_uart_log_drops`），避免拖死采集；
  - export 拿锁后启动异步 TX，等 `g_uart_tx_done`，再释放锁。

### 任务通知
- 每个任务自带一个 32-bit 通知值；无需单独创建对象，比队列/信号量省 RAM、快。
- `ulTaskNotifyTake(pdTRUE, ...)` 取走并清零；`vTaskNotifyGiveFromISR` 从中断给。
- **会合并**：任务没来得及处理时，多次通知可能只看到一次“有事件”；所以只适合“唤醒去检查”，不适合传数据/保序。
- 本项目：
  - USART3 RX 每收到字节：先入 `g_q_uart_rx`，再 `vTaskNotifyGiveFromISR(g_task_cmd)`；
  - B1 EXTI 只通知 cmd，去抖在 `button_take_press()` 里做；
  - cmd 被唤醒后 `while (xQueueReceive(...))` 把字节全部取走；
  - 数据在队列，通知只是“门铃”。

## 2. 本项目的数据流（把对象放回路径）

```
TIM6 ISR ──q_sample_ts──> acq ──> ring buffer
USART3 RX ISR ──q_uart_rx──> cmd ──q_trigger──> window ──q_export──> export
B1 EXTI ──task notification──> cmd
window 槽位: q_free_slots(2) ──> window ──q_export──> export ──归还 slot
UART TX: export ──mutex──> async TX ──TC ISR──> g_uart_tx_done ──> export
TCP TX: export ──q_net_frame──> net ──s_net_tx_done──> export
```

### 为什么这里用队列，不用通知/信号量？
- 时间戳/字节/触发消息有**数据**和**顺序**，通知不带数据、会合并；
- 队列满时能明确计数/丢弃（本项目 health 有 drop 统计）；
- ISR 只做 `FromISR`，不阻塞。

### 为什么 UART TX 用“互斥量 + 二值信号量”两件套？
- 互斥量解决**谁占用 USART3**（health 日志 vs 帧）；
- 二值信号量解决**这一帧何时发完**（TC 中断 → export）；
- 两者职责不同，不能合并成一个。

## 3. 优先级反转与优先级继承

### 场景（本项目真实风险）
- health（优先级 1）先拿到 `g_uart_tx_mutex`，调用阻塞 `HAL_UART_Transmit` 打日志；
- export（优先级 3）此时有帧要发，尝试 Take 同一把锁 → 阻塞；
- 中间优先级的 window(4)/cmd(5)/acq(6) 可运行，会抢占 health；
- health 被中优先级任务拖住，迟迟不释放锁；
- 结果：**高优先级的 export 被中优先级任务间接拖延**——这就是优先级反转。

```
时间 →
L(health1) 持锁运行 ──被 M 抢占────────── 释放锁
H(export3)          等锁 ──────────────── 终于拿到
M(window4)              运行  运行  运行
```

### 优先级继承
- FreeRTOS 的**互斥量**在 H 等锁时，让 L 临时继承 H 的优先级；
- L 以高优先级尽快跑完临界区、释放锁，H 继续；
- 中优先级 M 不能在此期间抢占 L，反转被“限制”。

**只有互斥量有继承；二进制/计数信号量没有所有者，不会继承。**
所以“用二值信号量当锁”是错误用法。

### 本项目的注意点
- health 持锁期间做的是**阻塞 UART 发送**，临界区偏长；继承能缓解但不能消除等待；
- 因此 health 拿锁超时就丢日志，export 有超时/错误计数；
- 更好的做法是缩短临界区/把长 I/O 移出锁，或使用发送队列 + 单一发送者；这是 M5 可优化点。
- 多把锁要固定顺序，避免死锁；本项目目前只有一把 UART 锁。

## 4. 事件组 Event Group

- 一个 32-bit 位图；任务可等“任意一位/所有位”，可自动清位；
- 适合**多个条件同时满足**才继续，例如：
  - `LINK_UP | TCP_CONNECTED | SENSOR_SELFTEST_OK` → 才允许真实数据导出；
- ISR 用 `xEventGroupSetBitsFromISR`（内部经 daemon 任务，不是直接在 ISR 做复杂操作）；
- 无数据 payload；不能替代队列。
- 本项目目前没有用：网络/客户端条件用 `net_is_connected()` 和队列判断即可；M4 接 IMU 后如果要“链路+客户端+传感器就绪”联合门控，事件组会很合适。

## 5. 流缓冲 Stream Buffer / 消息缓冲 Message Buffer

- Stream Buffer：**单写者/单读者**的字节流，无消息边界；适合 UART RX/DMA 这种连续字节；
- Message Buffer：在流缓冲上加“长度”，保留消息边界；
- 比“每字节一个队列元素”开销小，适合高速/连续数据；
- 但只有一个读者/写者，多个读者要额外加锁；
- 本项目 UART RX 现在用 `g_q_uart_rx`（32 深度、每字节一个元素）：115200 下够用、逻辑简单；
  如果以后提高波特率/用 DMA，可换成 stream buffer + 任务解析。

## 6. 软件定时器 Software Timer

- FreeRTOS 有一个 **timer daemon 任务**和命令队列；`xTimerStart` 只是给 daemon 发命令；
- 回调在 daemon 任务上下文运行，**必须短、不能阻塞**（不能在里面 `HAL_UART_Transmit` 23 KB、不能等信号量太久）；
- 适合：周期心跳、超时/重连退避、去抖计时、短状态机；
- 本项目：
  - `configUSE_TIMERS=1`，timer task 优先级 2、队列 8、栈 256，但**没有创建 app 定时器**；
  - health 的 1 Hz 周期用 `vTaskDelayUntil` 任务实现（要打 UART，不能在 timer 回调里做）；
  - 各种超时用阻塞 API 的 timeout（`xSemaphoreTake(..., 4000)` 等），不需要软件定时器。
- 如果以后要做 TCP 重连退避、传感器周期采样，可用软件定时器；但采样/日志这种带阻塞的工作仍应放任务。

## 7. 选择速查

| 需求 | 首选 |
|---|---|
| 传数据/保序/有边界 | 队列 |
| ISR 通知任务“一件事发生了” | 二进制信号量 |
| 统计 N 个资源/事件 | 计数信号量 |
| 保护共享外设/内存 | 互斥量 |
| 只唤醒某个任务、可合并 | 任务通知 |
| 等多个条件（AND/OR） | 事件组 |
| 高速连续字节流 | 流缓冲/消息缓冲 |
| 周期/延时短回调 | 软件定时器 |
| 长耗时/阻塞 I/O | 专门任务，不是 ISR/timer |

## 8. 自测（先别看答案）

1. `g_uart_tx_done` 如果换成计数信号量，会更好吗？为什么？
2. 为什么 `g_q_uart_rx` 不只用任务通知，而要多一个队列？
3. health 持锁时被 window 抢占，export 等锁；哪些机制能缩短 export 等待？
4. 事件组能否代替 `g_q_export`？为什么？
5. UART RX 若改 DMA + stream buffer，谁是 writer/reader？多任务读会怎样？
