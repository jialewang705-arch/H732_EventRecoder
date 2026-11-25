# M2 计划：RTOS 分工（草案 v1）

状态：**已完成（2026-11-25，tag `m2`；1 项验证/1 项观察留待后续）**。
上游依据：`docs/MILESTONES.md`（M2 闸门）、`references/planning/project_specs.md` §3/§6、
M1 验收报告（`records/acceptance/2026-11-25_M1_acceptance.md`）、ADR-0008/ADR-0009。
目标与实测分开记录；本文的任务/优先级/内存数字是**候选设计**，以实测与 map 为准。

## 实施进度

- [x] **T0 FreeRTOS 接入**（2026-11-25）：GCC/ARM_CM4F port 在 AC6 编译通过；FreeRTOSConfig；
      HAL 时基改 TIM7；最小任务（LED+串口心跳）跑通；0 error 0 warning；
      map：`ucHeap` 32,768 B、SysTick/PendSV/SVC 来自 port；证据
      `records/build/2026-11-25_m2t0_evidence.md`、`records/sessions/2026-11-25_07_m2_t0.md`
- [x] **T1 任务骨架/队列/资源**（2026-11-25）：5 任务（acq/cmd/window/export/health）+ 3 队列
      （trigger 4/uart 32/export 2）创建；健康任务每秒打印 heap/栈 HWM/队列/计数；
      构建 0/0，heap 空闲 20,184 B、5 任务栈 HWM 均有余量。证据
      `records/build/2026-11-25_m2t1_evidence.md`、`records/sessions/2026-11-25_08_m2_t1.md`
- [x] **T2 采集任务化**（2026-11-25）：新增 `g_q_sample_ts`（16 深，u64 时间戳）；
      TIM6 ISR→队列→acq 任务→`app_m1_produce_sample`；恢复 ring/synth 静态缓冲；
      8 s 平均 239.875 Hz、`isr==produced`、`ovw=0`、`drop=0`；ZI 156,600 B，AXI 余量 171,056 B。
      证据 `records/build/2026-11-25_m2t2_evidence.md`、`records/sessions/2026-11-25_09_m2_t2.md`
- [x] **T3 命令/触发路径**（2026-11-25）：USART3 RXNE 中断→`g_q_uart_rx`；B1 EXTI 钩子→通知 cmd；
      cmd 去抖→`g_q_trigger`；window 任务消费计数。UART `'T'`×3 → 3/3/0；B1 单次 → 1/1/0
      （180 s 窗口）；多次 5→5/5/0。证据 `records/build/2026-11-25_m2t3_evidence.md`、
      `records/sessions/2026-11-25_10_m2_t3.md`
- [x] **T4 窗口任务 + 双缓冲**（2026-11-25）：window 任务接窗口状态机（480+480）；
      `event_window_t[2]` + `s_storage[2][960]`（46,080 B）；free-slot 队列；READY→`g_q_export`；
      export 占位校验 960/seq 连续后归还。单次触发 `rd=1 ok=1 bad=0`（span 241..1200）；
      15 次风暴 → `uart b=15`、`trig q=5 drop=10`（深度 4 按设计丢弃）、`rd=5 ok=5 bad=0`；
      ZI 179,832 B，AXI 余量 147,824 B。证据 `records/build/2026-11-25_m2t4_evidence.md`、
      `records/sessions/2026-11-25_11_m2_t4.md`
- [x] **T5 导出任务（IT 非阻塞）**（2026-11-25）：`app_uart` 加 TXE/TC 中断异步发送 + 完成信号量 +
      发送互斥；`task_export` 静态 23,088 B 组帧（复用 frame/crc32），4 s 超时/错误计数，归还槽位。
      单帧解析 CRC ok、seq 241..1200、239.98 Hz；双帧均 ok；导出期间采集 `ovw=0`；
      AXI 余量 127,440 B。证据 `records/build/2026-11-25_m2t5_evidence.md`、
      `records/sessions/2026-11-25_12_m2_t5.md`
- [x] **T6 健康监测**（2026-11-25）：DWT CYCCNT runtime stats；health 自身/idle HWM、heap min、
      队列近似高水位（FromISR/任务侧采样）、任务状态、按 dt 的速率；健康行整行缓冲一次发送
      （修复 T5 的日志混帧隐患）；CPU 口径/局限已写明。Code 32,550 / ZI 203,624 B，
      AXI 余量 127,440 B。证据 `records/build/2026-11-25_m2t6_evidence.md`、
      `records/sessions/2026-11-25_13_m2_t6.md`
- [x] **T7 验收与回归**（2026-11-25）：新增 `host_tools/m2_accept.py`；复位 boot_id 递增；
      M1 host tool 3/3 PASS；风暴 15 触发（drop 可解释、2 帧 ok）；**601 s 长稳** 239.98 Hz、
      19 帧全 ok、heap 稳定；**物理 B1 触发帧 PASS**（trig=button/flags bit3/960/CRC，见
      `records/measurements/2026-11-25_B1_frame/`）；报告
      `records/acceptance/2026-11-25_M2_acceptance.md`。
      **待办**：超时注入（UNVERIFIED）；B1 帧后 cpu=92% 观察（ISSUE-0007）。
      证据 `records/sessions/2026-11-25_14_m2_t7.md`、`records/sessions/2026-11-25_15_b1_frame.md`
- [x] **T8 文档/归档/tag**（2026-11-25）：固件归档 `records/releases/M2_2026-11-25/`
      （hex/map/build log + SHA256，clean rebuild 哈希一致）；M2 总结见 §13；打 annotated tag `m2`。

> 说明：用户已确认 §12 的 6 个默认项（按默认开始 M2）。

## 1. 目标与完成定义（M2 DoD）

把 M1 的单线程数据通路拆成 **FreeRTOS 任务**，让“慢消费者”不再影响采集，并让资源/超时可观测：

1. 任务划分：采集、命令/触发、窗口、导出、健康监测；ISR 只做通知，不做重活；
2. 慢消费者隔离：导出慢/主机不读时，**采集仍按 240 Hz 运行**（seq 连续，无丢样或可解释的丢弃计数）；
3. 资源有界：任务栈、队列、heap 在初始化时定好，运行期不动态增长；有栈高水位/队列水位统计；
4. 超时可定位：UART 导出有超时/错误处理与计数，不把主循环卡死；
5. **M1 回归**：窗口 960 条、帧 CRC/seq/ts、复位/长稳关键项仍通过；
6. 记录齐全（session/measurements/ADR），打 tag `m2`。

## 2. 范围 / 非范围

**做**：FreeRTOS 接入（已补 V10.3.1，ADR-0009）、任务/队列/通知、UART RX 中断命令、
UART 导出非阻塞（DMA 优先、IT 备选）、健康监测、M2 验收与 M1 回归。

**不做**（留给后续）：以太网/lwIP（M3）、真实 IMU（M4）、DMA/Cache 深度对比（M3/M5）、
低功耗、看门狗正式策略（可先不做）。

## 3. 依赖与关键前置

- FreeRTOS **V10.3.1**（ST STM32CubeH7 v1.12.1，commit `f5c0b7a2…`）已补：
  167 文件 / 3,009,492 B；manifest `records/environment/2026-11-25_freeRTOS_manifest.txt`
  （`95BD733A…37A1`）。ISSUE-0003 部分关闭（Projects/BSP 仍缺，M2 不需要）。
- Port：优先 `Source/portable/GCC/ARM_CM4F`（AC6/armclang，ST H7 示例的 CM4F 等价），
  T0 编译验证；失败则试 `GCC/ARM_CM7/r0p1`。
- **HAL 时基**：FreeRTOS 接管 SysTick（1 kHz tick），HAL 的 `HAL_GetTick/HAL_Delay` 必须改用
  另一个定时器（拟 **TIM7**，直接寄存器配置，ADR-0007 风格），否则 tick 冲突。
- NVIC 优先级：`configMAX_SYSCALL_INTERRUPT_PRIORITY = 5`（数值越大优先级越低）；
  TIM6（采集节拍）、USART3（RX）、EXTI（按键）等调用 FromISR API 的中断优先级必须 ≥5；
  TIM2 时间基准不调用 RTOS API，保持优先级 5 也可。
- 现有协议/帧/环/窗口/主机工具全部复用；M1 的 A1–A8 作为回归基线。

## 4. 架构与任务设计

```text
TIM6 240Hz IRQ ──notify──► acq_task ──push──► ring_buffer(4096×24B)
USART3 RX IRQ ──queue──► cmd_task ──trigger──► trigger_queue
B1 EXTI IRQ ───────────► cmd_task            │
                                             ▼
                                       window_task（状态机，2×窗口缓冲）
                                             │ READY + 槽位
                                             ▼
                                       export_queue(depth 2, 丢最旧+计数)
                                             │
                                       export_task ──DMA──► USART3 TX
health_task（1 s）：heap/stack HWM、队列水位、丢弃/超时、速率
```

| 任务 | 优先级（数值越大越高） | 栈（word） | 触发/阻塞 | 职责 |
|---|---|---|---|---|
| `acq_task` | 6 | 512 | TIM6 通知 | 取时间戳 → synth 填充 → `ring_buffer_push`；统计通知溢出 |
| `cmd_task` | 5 | 384 | UART RX 队列 / 按键通知 | 解析 `'T'/'B'`、去抖、发 trigger_queue；不做长打印 |
| `window_task` | 4 | 512 | trigger_queue / 轮询 | 窗口状态机；READY 后把快照交给 export 槽位 |
| `export_task` | 3 | 512 | export_queue | 组帧（静态 TX 缓冲）、DMA 发送、等待完成/超时、ack 窗口 |
| `health_task` | 1 | 384 | 1 s 定时（`vTaskDelayUntil`） | 打印/汇总健康指标；可扩展看门狗喂狗 |

- **ISR 极短**：TIM6 只 `vTaskNotifyGiveFromISR(acq_task)`；UART RX 只把字节放进 RX 队列；
  EXTI 只置事件/通知。所有业务在任务上下文。
- **双窗口缓冲**：`window[2]`（各 960×24 B），window_task 用一个、export_task 用另一个；
  导出期间可继续捕获下一窗口（最多 2 个，超出丢弃最旧并计数）。
- **导出策略**：静态 `tx_frame[FRAME_TOTAL_MAX]`（23,088 B）由 export_task 组帧；
  DMA 发送 + 信号量/超时（例如 3 s）；超时/错误 → 丢帧计数 + 继续（不阻塞采集）。
- **采集节拍**：TIM6 240 Hz 仍由 ISR 触发；acq_task 若来不及（通知溢出）→ 计数并记录，
  不静默丢样。

## 5. 内存/资源预算（候选，最终以 map 与实测为准）

| 项 | 大小 | 说明 |
|---|---|---|
| 环形缓存 | 98,304 B | 4096×24 B（M1 已有） |
| 窗口缓冲 ×2 | 46,080 B | 2×960×24 B（M1 单缓冲 23,040 B，M2 +1） |
| 导出 TX 帧缓冲 | 23,088 B | 静态，DMA 发送 |
| FreeRTOS heap（heap_4） | 32,768 B | 任务/队列/TCB；创建后不再分配 |
| 任务栈合计 | ≈ 9.5 KiB | 5 个任务（见上表） |
| 其他（HAL/协议/栈等） | ≈ 10 KiB | 以 map 为准 |
| **合计（估）** | **≈ 220 KiB** | AXI SRAM 320 KiB，余量约 100 KiB |

- 若余量不足：先减 heap、再考虑窗口单缓冲 + 导出期间忽略触发（但会削弱 M2 目标）。
- 所有任务/队列在 `app_rtos_init()` 创建；运行期禁止 `pvPortMalloc`（代码审查 + 统计）。
- 栈高水位：`uxTaskGetStackHighWaterMark()`；heap：`xPortGetFreeHeapSize()`/`xPortGetMinimumEverFreeHeapSize()`。

## 6. 关键策略与故障处理

1. **慢消费者隔离**：export_task 低优先级 + DMA 非阻塞；主机不读/波特率低时，导出超时 →
   丢弃该帧并计数；acq_task 继续运行，seq 连续性可验证。
2. **触发风暴**：trigger_queue depth 4，满时丢最旧 + 计数；export_queue depth 2，满时丢最旧 + 计数；
   health 行报告 `trig_drop/exp_drop`。
3. **UART 错误**：ORE/FE/超时 → 清标志、计数、继续；不进入死循环。
4. **HAL 时基**：TIM7 1 ms；FreeRTOS tick 1 kHz；两者独立，`HAL_Delay` 不再与调度冲突。
5. **调试可见性**：health 每秒打印一行（可关），包含 heap/stack/queue/drop/rate；
   保留 UART `'T'` 触发与 `'B'` 诊断命令（诊断命令在 M2 可移除/保留）。
6. **不引入网络/传感器**：M2 仍用 synthetic 源，明确标记。

## 7. 文件与构建布局

```text
firmware/app/
  app_rtos.c          # 任务/队列创建、启动调度
  task_acq.c/.h
  task_cmd.c/.h
  task_window.c/.h
  task_export.c/.h
  task_health.c/.h
  app_m1.c            # 保留纯 C 逻辑（环/窗口/synth），被任务调用
firmware/protocol/
  frame_io.c/.h       # 帧组包 + DMA 发送状态机（或并入 task_export）
firmware/bsp/
  hal_timebase_tim7.c/.h  # HAL 时基（TIM7）
  uart3_irq.c/.h      # RX 中断 + TX DMA 完成回调（如用 HAL DMA）
firmware/config/FreeRTOSConfig.h  # 或 Inc/FreeRTOSConfig.h（按 Keil include 路径）
```

- 继续用 `tools/keil_sources.json` 注入新组（M2/App、M2/RTOS、M2/Config），
  `build_firmware.cmd` 自动同步；FreeRTOS 源码组加入 `Middlewares/Third_Party/FreeRTOS/...`。
- `FreeRTOSConfig.h` 由我们按预算重写（参考 ST 示例但不照抄）：tick 1 kHz、
  `configMAX_PRIORITIES` 7~8、heap 32 KiB、`configCHECK_FOR_STACK_OVERFLOW=2`、
  `configUSE_TRACE_FACILITY=1`、`configGENERATE_RUN_TIME_STATS=0`（先关，必要时再开）。

## 8. 任务分解（建议顺序）

| ID | 任务 | 产出 | 验证 | 预估 |
|---|---|---|---|---|
| M2-T0 | FreeRTOS 接入：port 编译验证、FreeRTOSConfig、TIM7 HAL 时基、最小任务（LED/串口心跳） | 工程可构建，调度运行 | AC6 0 error；串口见任务心跳；map 有 FreeRTOS 段 | 4 h |
| M2-T1 | 任务骨架与资源创建：5 任务/队列/通知、健康任务首版 | `app_rtos.c` + tasks | 启动顺序、优先级、栈/堆统计可打印 | 3 h |
| M2-T2 | 采集任务化：TIM6 ISR→通知→acq_task 生成样本入环 | `task_acq.c` | 240 Hz 速率、seq 连续、通知溢出计数 | 3 h |
| M2-T3 | 命令/触发路径：USART3 RX 中断 + 按键→队列→cmd_task | `task_cmd.c`、`uart3_irq` | `'T'`/B1 触发、触发队列满丢弃计数 | 3 h |
| M2-T4 | 窗口任务：状态机 + 双缓冲 + export 槽位 | `task_window.c` | 960 条窗口、双缓冲不覆盖、队列水位 | 4 h |
| M2-T5 | 导出任务：DMA 组帧发送 + 超时/错误 + ack | `task_export.c`、`frame_io` | 帧 CRC 通过、超时恢复、acq 不受影响 | 4 h |
| M2-T6 | 健康监测：heap/stack HWM、队列/丢弃/超时、速率 | `task_health.c` | 1 s 行可解析；HWM 合理 | 2 h |
| M2-T7 | 验收与回归：慢消费者、触发风暴、10 分钟、复位、M1 回归 | 原始日志/报告 | §9 全表 | 4 h |
| M2-T8 | 文档/记录/ADR/tag `m2` | 记录齐全 | 复查可复现 | 2 h |
| **合计** | | | | **约 29 h ≈ 2 周（15 h/周）** |

## 9. 验收标准（目标，实测另填）

| # | 测试 | 方法 | 合格条件 |
|---|---|---|---|
| M2-A1 | 采集速率 | RTOS 下 10 分钟 SRC/统计 | 240 Hz ±1%，seq 连续 |
| M2-A2 | 慢消费者隔离 | 导出波特率降到 9600 或人为每块延迟 50 ms，持续 2 分钟 | acq seq 连续；导出超时/丢帧有计数；acq 任务不被饿死 |
| M2-A3 | 队列有界 | 主机 10 s 内连发 50 个 `'T'` | trigger/export 队列按策略丢最旧并计数；heap 不增长 |
| M2-A4 | 栈水位 | 运行后读取每个任务 HWM | 每个任务余量 ≥30%（记录数值） |
| M2-A5 | 超时恢复 | 主机停止读取/拔串口数据（可用端口占用模拟） | 导出超时 → 丢帧计数；恢复后继续工作 |
| M2-A6 | M1 回归 | 10 帧 + 960 条 + CRC/seq/ts；3 次复位；10 分钟长稳 | 全部通过（同 M1 A1–A8 关键项） |
| M2-A7 | 健康日志 | 1 s 行解析 | heap/stack/queue/drop/rate 字段齐全、可脚本解析 |
| M2-A8 | 资源 | map + 运行时统计 | 无运行期动态分配；heap 最低水位有记录；RAM 不超预算 |

## 10. 时间安排（15 h/周）

- 第 1 周（~15 h）：T0–T4 → 采集/命令/窗口任务跑通，串口可见健康行；
- 第 2 周（~14 h）：T5–T8 → 导出非阻塞、验收、文档/tag `m2`；
- 若 T0 port 兼容性受阻，先停一天定位（备选：GCC/ARM_CM7 port 或 CMSIS-FreeRTOS），不硬推 T5。

## 11. 风险与对策

| 风险 | 影响 | 对策 |
|---|---|---|
| AC6 不能编译 GCC port（`__attribute__`/内联汇编差异） | T0 阻塞 | 先做最小 port 编译试验；备选 ARM_CM7 port / CMSIS-FreeRTOS（另立 ADR） |
| SysTick 与 HAL 时基冲突 | `HAL_Delay` 卡死/调度异常 | T0 就把 HAL 时基改 TIM7，并用串口心跳验证 |
| UART DMA 与 HAL 配置 | 导出卡住/丢数据 | 先用 `HAL_UART_Transmit_IT` 跑通，再换 DMA；保留超时与错误计数 |
| 优先级反转/死锁 | 系统卡死 | 只用队列/通知，不用复杂互斥；优先级按设计表；health 监控队列水位 |
| heap/栈不足 | 运行期失败 | 初始化后不再分配；HWM 验收；必要时减任务栈或窗口缓冲 |
| 窗口/导出缓冲占 RAM 过多 | 余量不足 | 先算 map；必要时单窗口缓冲 + 明确丢弃策略 |
| 调试变难（RTOS 上下文） | 定位慢 | 保留 health 日志、`configASSERT`、栈溢出检查、Keil RTX/FreeRTOS 视图（可选） |

## 12. 需要你确认的默认选择（确认后开工 M2-T0）

1. **Port**：`GCC/ARM_CM4F`（AC6，推荐；失败再试 ARM_CM7）；
2. **API 风格**：FreeRTOS 原生 API（推荐，学习价值高），CMSIS-RTOS2 暂不用；
3. **内存**：`heap_4` **32 KiB**；任务栈按 §4 表（共约 9.5 KiB）；运行期不动态分配；
4. **导出方式**：静态 23,088 B TX 缓冲 + **DMA 非阻塞**（失败退回 IT）；
5. **窗口/队列策略**：双窗口缓冲；trigger_queue 4、export_queue 2，满时**丢最旧并计数**；
6. **任务优先级**：acq 6 / cmd 5 / window 4 / export 3 / health 1（数值越大越高）。

如无异议，回复“按默认开始 M2”，我从 **M2-T0** 开始（先只做 FreeRTOS 接入 + 最小任务 + TIM7 时基，
不一次性改全部数据通路），每完成一个可验收小步停下给你看证据。

## 13. 实施总结（2026-11-25）

**完成内容**

- T0–T8 全部完成；FreeRTOS V10.3.1（ST 源，`GCC/ARM_CM4F` port，AC6）接入，SysTick 归 RTOS，
  HAL 时基改 TIM7；构建 **0 error 0 warning**，Code 32,550 / ZI 203,624 B，AXI 余量 127,440 B；
- 5 任务（acq 6 / cmd 5 / window 4 / export 3 / health 1）+ 4 队列（trigger 4 / uart_rx 32 /
  export 2 / sample_ts 16）；ISR 只做入队/通知；
- 采集：TIM6 ISR → 时间戳队列 → acq → synth → 96 KiB 环；601 s 长稳 239.98 Hz、`isr==produced`；
- 命令/触发：USART3 RXNE 中断 + B1 EXTI → cmd 去抖 → trigger 队列；`'T'`/B1 均验证；
- 窗口：双缓冲（2×23,040 B）+ free-slot 队列，960 条窗口校验通过；
- 导出：静态 23,088 B 组帧（M1 协议），UART TX 中断非阻塞 + 完成信号量/发送互斥，超时/错误计数；
  主机 `m1_frame_parser.py` 与 `m1_host_tool.py` 校验 CRC/seq/ts/pattern 通过；
- 健康：每秒原子输出 CPU 参考/栈 HWM/队列近似高水位/任务状态/全部计数；
- 验收：M2-A1–A8 中 7 项 PASS、A5 UNVERIFIED；物理 B1 帧 PASS；报告
  `records/acceptance/2026-11-25_M2_acceptance.md`；归档 `records/releases/M2_2026-11-25/`。

**与计划的主要偏离**

- 导出用 **UART TX 中断（IT）** 而非 DMA：USART3 TX DMA 需额外 DMAMUX/流配置；先用 IT 跑通
  “非阻塞 + 完成/超时”，实测每帧 2.0 s、不影响 240 Hz 采集。DMA 优化留到 M3/M5；
- TIM6→acq 用 **16 深时间戳队列**而非任务通知：通知无法携带 64 位时间戳（已在 T2 记录）。

**已知限制/待办**

- A5 UART 发送超时恢复 **未实测**（无法制造真实 TX 停滞）；
- ISSUE-0007（开放）：B1 触发帧后 health `cpu` 显示 92%，原因待排查，不影响帧数据；
- 导出 2 s 内健康日志丢 1 条/帧（logdrop），属设计；
- trigger 队列深度 4、窗口串行，突发触发会丢弃并计数；延迟触发的 pre 窗口会后移；
- 无窗口消费时环按设计覆盖最旧（`ovw` 增大），窗口内 seq 仍连续。

**M2 相对 M1 的变化**：M1 单线程阻塞导出约 2.01 s；M2 改为任务化 + 非阻塞发送，
采集在导出期间不受影响（`ovw=0`，速率 239.98 Hz），并有健康监测与丢弃计数可解释。
