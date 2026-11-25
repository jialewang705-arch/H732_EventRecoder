# M1 计划：软件数据源 + 有限事件窗口（已完成）

状态：**M1 完成（2026-11-25 验收通过，tag `m1`）**。计划起草：2026-11-24。
上游依据：`docs/MILESTONES.md`（M1 闸门）、`docs/REQUIREMENTS.md`、`docs/ARCHITECTURE.md`、
`docs/PROTOCOL_DRAFT.md`、`references/planning/project_specs.md`（§3/§4/§6）。
本计划里的速率/窗口/缓存大小是**候选目标**，最终以实测与资源预算为准，目标与实测分开记录。

## 实施进度（每完成一项勾选并写证据）

- [x] **T0 工程脚手架**（2026-11-24）：`firmware/app` 骨架 + Keil 源码注入脚本 + 主机单测 runner；
      主机冒烟测试通过；Keil 0 error 0 warning；证据见 `records/sessions/2026-11-24_03_m1_t0.md`
- [x] **T1 时间基准**（2026-11-24）：TIM2 1 MHz 64 位 µs（直接寄存器初始化，ADR-0007）+ boot_id
      （RTC 备份寄存器 + UID）；主机回绕单测通过；板上 `tbclk=96000000`、boot_id 每次复位 +1、
      时间戳 Δt≈501,984 µs；证据见 `records/sessions/2026-11-24_04_m1_t1.md`
- [x] **T2 环形缓存**（2026-11-24）：4096×24 B=96 KiB 固定环（覆盖最旧）+ 统计；
      `event_record.h` 编译期尺寸检查；主机单测覆盖参数/覆盖/统计边界；板上自检
      `prod=5000 ovw=904 cnt=4096 ok=1`，map 确认 98,304 B 落在 AXI SRAM。
      证据见 `records/sessions/2026-11-24_05_m1_t2.md`
- [x] **T3 240 Hz 合成源**（2026-11-24）：`synth_source`（确定性样本）+ TIM6 直接寄存器
      239.98 Hz；板上速率 239.2 Hz（12 条统计）、`isr==seq`、满环后 `ovw=seq-4096` 精确成立。
      证据见 `records/sessions/2026-11-24_06_m1_t3.md`
- [x] **T4 事件窗口 + 触发**（2026-11-24）：`event_window`（pre 480 + post 480，ACK 后可重复）；
      10 ms 主循环；**UART `'T'` 物理触发已通过**，EXTI 中断路径用 SWIER 软件中断验证通过；
      ⚠ 本板物理 B1 按下时 PC13/PA0 均无电平变化 → 硬件待确认（ISSUE-0006），不写入“已通过”。
      证据见 `records/sessions/2026-11-24_07_m1_t4.md`
- [x] **T5 帧协议 + CRC32 + UART 导出**（2026-11-25）：`crc32`（MPEG-2，向量 0x0376E6E7）+
      `frame`（44 B 头 + 960×24 B + CRC）；READY 时阻塞导出并打印 `EXPORT bytes/crc/dur`；
      主机解析器校验 CRC/seq/ts 通过；两帧 event_id 递增；坏帧可拒绝。
      证据见 `records/sessions/2026-11-25_01_m1_t5.md`
- [x] **T6 主机解析/采集工具**（2026-11-25）：`m1_host_tool.py` 自动触发/流式收帧/独立 CRC 校验/
      跨帧检查/保存 report；10 帧 10/10 PASS（boot_id 恒定、event_id +1、960 条、239.98 Hz、
      host_dt≈4.016 s）；修复流式 magic 同步坑；新增 `docs/HOST_TOOL.md`。
      证据见 `records/sessions/2026-11-25_02_m1_t6.md`
- [x] **T7 验收测试（A1–A8）**（2026-11-25）：10 分钟长稳 avg 239.982 Hz、`ovw=seq-4096` 0 违反、
      10 帧全 960、六轴模式 0 mismatch、坏帧拒绝、3 次复位 event=1、AXI 余量 204,344 B。
      验收报告 `records/acceptance/2026-11-25_M1_acceptance.md`；
      证据见 `records/sessions/2026-11-25_03_m1_t7.md`
- [x] **T8 文档/归档/tag `m1`**（2026-11-25）：更新 AI_HANDOFF/README/M1_PLAN；归档
      `records/releases/M1_2026-11-25/`（hex/map + SHA256，重建哈希一致）；ADR-0008；
      打 annotated tag `m1`。证据见 `records/sessions/2026-11-25_04_m1_close.md`

## 实施总结（M1 结果，2026-11-25）

| 项 | 计划目标 | 实测 | 结论 |
|---|---|---|---|
| 采样率 | 240 Hz ±1% | 239.98196 Hz（10 分钟） | ✅ |
| 环缓存 | 96 KiB 覆盖最旧 | 4096×24 B=98,304 B，覆盖关系 0 违反 | ✅ |
| 窗口 | pre 2 s + post 2 s | 480+480=960 条/帧 | ✅ |
| 触发 | 按键/UART | UART 物理；EXTI 软件中断；B1 硬件待确认 | ⚠ 部分 |
| 导出 | 二进制帧 + CRC | 23,088 B、CRC 设备/主机一致、坏帧可拒 | ✅ |
| 长稳 | 10 分钟无故障 | 598.7 s、0 BOOT、ignored=0 | ✅ |
| 资源 | 有界 | AXI 余量 204,344 B；栈 1 KB/堆 512 B | ✅ |
| 构建 | 可重复 | 0 error 0 warning；hex 重建哈希一致 | ✅ |

已知限制：导出阻塞约 2.01 s（ADR-0008）、无 ACK/重传、synthetic、32 位 seq 回绕未处理；
物理 B1 按键 ISSUE-0006。M2 起引入 RTOS 后重评估导出方式。

**后续修正（2026-11-25，M1 之后）**：B1 按键在 0.6.0 中的极性配置错误（实际为高电平有效），
已在 master 固件 0.6.2 修复并实测可触发；M1 验收当时使用 UART `'T'`，结论不变。
详见 `records/measurements/2026-11-25_B1_button_diag/`、ISSUE-0006、`records/sessions/2026-11-25_05_b1_diag_and_fix.md`。

---

## 1. 目标与完成定义（M1 DoD）

在 M0 的最小固件上，做出**单线程**（暂不引入 RTOS）的“软件数据源 → 固定环缓存 → 按键触发事件窗口 →
串口导出”的完整数据通路，并可用主机工具自动校验。

M1 完成 = 下面全部有证据：
1. 合成数据源按标称速率产生带序号/时间戳的样本，速率误差有实测值；
2. 固定容量环形缓存，覆盖策略明确，生产者/消费者分离，统计（产生/覆盖/丢弃）可读；
3. 按键（或串口调试命令）触发“事件前 N 秒 + 后 N 秒”窗口，样本数/时间戳范围可验证；
4. 事件窗口按**二进制帧 + CRC32**从 USART3 导出，主机工具能解析并拒绝坏帧；
5. 重复触发、复位后重复、10 分钟连续运行都有原始日志；
6. 记录：session/measurements/ADR/`docs/PROTOCOL_M1.md`，打 tag `m1`。

---

## 2. 范围 / 非范围

**做**：
- 合成源（synthetic）标记，绝不冒充实测传感器；
- 单线程主循环 + 短 ISR（定时器/EXTI/UART RX）；
- 环形缓存、事件窗口状态机、帧协议、主机 CLI 工具、主机单元测试；
- 沿用 M0 的 USART3/Keil/AC6 构建与记录体系。

**不做**（留给后续里程碑）：
- FreeRTOS、任务/队列（M2）；
- 以太网/lwIP/DMA/Cache（M3）；
- 真实 IMU/IKS4A1（M4）；
- 复杂主机 GUI、Linux 平台（P2）。

---

## 3. 架构（M1 单线程版）

```text
TIM6 240Hz IRQ ──► synth_source ──► ring_push()  (ISR，短)
                                      │
B1(PC13) EXTI / UART 'T' 命令 ──► 主循环 poll/debounce
                                      │
                             event_window 状态机
        (CAPTURE_PRE 拷贝 480 条 → COLLECT_POST 追加 480 条 → READY)
                                      │
                               frame_build + CRC32
                                      │
                        USART3 115200 二进制帧（阻塞发送，M1 允许）
                                      │
                              host_tools/m1_parser.py
```

- **单生产者**：TIM6 ISR 只做“取时间戳 → 填记录 → ring_push”，不做打印/长计算。
- **单消费者**：主循环做触发判定、窗口拷贝、帧发送。
- 记录不可变；窗口导出的是**快照拷贝**，环继续滚动。
- 所有跨上下文索引用短临界区（`__disable_irq` 只包索引读取，不包数据拷贝）。

### 文件布局（自定义代码与生成代码分离，呼应 `docs/ARCHITECTURE.md`）

```text
firmware/app/                    # 纯 C（不依赖 HAL 头），可在主机编译测试
  ring_buffer.{c,h}              # 固定容量记录环 + 统计
  event_window.{c,h}             # 窗口状态机（时间/触发由外部注入）
  synth_source.{c,h}             # 确定性合成样本（主机可复现）
  app_m1.{c,h}                   # 目标侧胶水：TIM6 ISR、EXTI、UART、主循环
firmware/protocol/               # 纯 C + 测试向量
  crc32.{c,h}
  frame.{c,h}                    # 头部序列化/解析（显式字节序，不 memcpy 结构体）
firmware/bsp/                    # HAL 相关薄封装
  timebase.{c,h}                 # TIM2 1MHz 64 位时间戳（含溢出扩展）
  boot_id.{c,h}                  # 启动标识（RTC 备份寄存器 + UID，见 §4）
firmware/h723_event_recorder/    # CubeMX 工程：只在 USER CODE 区接线
  Src/main.c                     # USER CODE 调用 app_m1_init/poll
tests/host/                      # MinGW gcc 编译纯 C 模块，无需打板
  test_ring.c / test_window.c / test_frame.c / test_crc.c / run_tests.cmd
host_tools/m1_parser.py          # pyserial 接收 + 帧校验 + 统计报告
tools/sync_keil_sources.ps1      # 幂等把 app/protocol/bsp 文件注入 uvprojx（CubeMX 重生成后可恢复）
tools/keil_sources.json          # 上面脚本的输入清单（组名/文件列表）
```

> CubeMX 重新生成会重写 `MDK-ARM/*.uvprojx`：**每次重新生成后要跑**
> `tools/set_ac6.ps1`（已有）+ `tools/sync_keil_sources.ps1`（新增）。这是 M1 的构建纪律。

---

## 4. 时间基准与启动标识

- **时间戳**：TIM2 自由运行 **1 MHz**（PSC=95，APB1 定时器时钟 96 MHz → 1 µs 计数），
  32 位计数 + 更新中断溢出扩展为 64 位微秒；读取顺序：读 overflow → 读 CNT → 再读 overflow 校验。
  71.6 min 一次溢出，10 分钟测试碰不到，但扩展逻辑从第一天就做（主机单测覆盖回绕）。
- **采样节拍**：TIM6 更新中断，目标 **240 Hz**（ARR=4166 → 实测约 240.04 Hz，或 ARR=4167 → 239.98 Hz；
  实现时统一取一个值并在文档记录“标称 vs 实测”）。样本时间戳取 TIM2 的 µs 值。
- **boot_id**：区分“设备重启”。建议用 RTC 备份寄存器 `BKP0R` 自增（VDD 保持时跨复位保留），
  与 UID 低 16 位组合；若备份域不可用则置 `0xFFFFFFFF` 并让主机报告“不可区分重启”。
  M1 验收只要求“同一 boot 内稳定 + 能区分复位”，断电后的行为写清限制。
- **event_id**：每次成功触发自增（每个 boot 从 1 开始）；触发被忽略也计数。

---

## 5. 数据模型与环缓存

**内部记录（24 B，显式序列化）**：

| 字段 | 类型 | 说明 |
|---|---|---|
| sample_seq | u32 | 从 1 单调递增，回绕另记 |
| ts_us | u64 | TIM2 扩展后的微秒时间戳 |
| ax, ay, az | i16×3 | 合成六轴数据（M4 换成真实量） |
| gx, gy, gz | i16×3 | 同上 |

**环形缓存**：容量 **4096 条 = 98,304 B（96 KiB）**，放 AXI SRAM（默认 .bss），
按 `seq & (cap-1)` 定位；满时**覆盖最旧**。
统计：`produced`、`overwritten`、`read`、`max_used`（高水位），全部 u32。
另提供 `ring_get_by_seq(seq, &rec)`（仅当仍在环内）。

**窗口缓冲**：`pre_ms=2000`、`post_ms=2000`、标称 240 Hz → pre/post 各 480 条，共 **960 条 = 23,040 B**。
早期（开机不足 2 s）触发时 pre 不足：置 `pre_truncated` 标志、`sample_count` 变少，主机接受并标注。

---

## 6. 事件窗口状态机与触发

```text
IDLE/ARMED ──trigger──► CAPTURE_PRE ──(拷贝 480 条)──► COLLECT_POST ──(追加 480 条)──► READY ──► EXPORT ──► ARMED
     ▲                                                                                   │
     └──────────────── 导出完成 / 导出期间新触发计数（trigger_ignored++） ◄──────────────┘
```

- **触发源**：B1 用户键（PC13，EXTI 下降沿，主循环去抖 ≥50 ms）；
  **另加 UART 单字节调试命令 `'T'`**（M1 临时，便于主机脚本自动重复触发；M2/M3 并入正式协议）。
- **EXPORT 期间**：允许新触发但记 `trigger_ignored`（M1 简化；不排队），窗口不覆盖；文档写明。
- 触发时刻记录 `trigger_ts_us`，窗口 READY 记录 `ready_ts_us` → 主机可算内部延迟；
  导出起止时间也记入帧（便于分析 UART 阻塞）。

---

## 7. M1 帧协议（二进制，小端）

```text
偏移  长度  字段            说明
0     2    magic            'E','R' (0x45,0x52)
2     1    version          0x01
3     1    msg_type         0x01 = EVENT_WINDOW
4     4    boot_id
8     4    event_id
12    2    sample_rate_hz   标称 240
14    2    pre_ms
16    2    post_ms
18    2    sample_count     实际导出样本数
20    4    seq_first        窗口第一个样本的 sample_seq
24    8    ts_first_us
32    2    flags            bit0 pre_truncated；bit1 synthetic；bit2 export_during_wrap
34    4    payload_len      = sample_count * 24
38    4    frame_len        整个帧字节数（含尾部 CRC）
42    ...  samples          sample_count × 24 B
结尾   4    frame_crc32      对 frame[0..frame_len-5] 计算（CRC-32/MPEG-2，poly 0x04C11DB7）
```

- 全部字段显式按小端写入/读取；**禁止直接 memcpy C 结构体**。
- 解析顺序：先校验 `frame_len` 合理范围 → magic/version/type → `payload_len == sample_count*24` →
  读 payload → CRC。任何一步失败丢弃并计数，不越界访问。
- 固定测试向量（16 进制）写进 `docs/PROTOCOL_M1.md` 与主机单测，作为“协议冻结”的回归。

---

## 8. 主机工具与测试策略

- `host_tools/m1_parser.py`（Python + pyserial，安装在本机 Python）：
  - `--port COM5`：发送 `T` 触发、接收帧、校验、打印统计（sample_count、seq 连续、ts 单调、速率=Δseq/Δts）；
  - `--file xxx.bin`：离线解析已保存的原始日志；
  - 返回码非 0 表示帧错误，可被脚本/我后续自动调用。
- **共享纯 C 逻辑在主机跑单测**（MinGW gcc）：ring 覆盖/回绕、窗口状态机边界、CRC 已知向量、
  帧头字段边界与截断/坏 CRC/未知版本拒绝。
- 目标侧测试：重复触发 N 次、复位 3 次、覆盖策略（约 17 s 填满环后触发）、10 分钟连续运行。

---

## 9. 任务分解（建议执行顺序）

| ID | 任务 | 产出 | 验证方式 | 预估 |
|---|---|---|---|---|
| M1-T0 | 工程脚手架：目录骨架、`sync_keil_sources.ps1`+清单、主机单测 runner、构建验证 | 空模块可编译；uvprojx 注入成功 | Keil 0 error；`run_tests.cmd` 能跑空测试 | 3 h |
| M1-T1 | 时间基准：TIM2 1 MHz 64 位 + boot_id | `timebase.*`、`boot_id.*` | 主机回绕单测；板上串口打印时间戳递增/复位计数 | 3 h |
| M1-T2 | 环形缓存 | `ring_buffer.*` + 单测 | 覆盖/回绕/统计单测；map 中确认 96 KiB 占用 | 3 h |
| M1-T3 | 合成数据源 240 Hz（确定性模式） | `synth_source.*` + TIM6 ISR 接线 | 板上 seq/ts 串口抽查；主机核对模式值 | 2 h |
| M1-T4 | 事件窗口状态机 + B1 触发 + UART `T` 触发 | `event_window.*`、`app_m1.*` | 单次窗口 pre/post 计数与边界单测；板上触发一次 | 4 h |
| M1-T5 | 帧协议 + CRC32 + USART3 二进制导出 | `frame.*`、`crc32.*`、导出路径 | 固定测试向量；坏帧拒绝单测；板上导出帧被主机解析 | 3 h |
| M1-T6 | 主机解析工具（pyserial） | `m1_parser.py` | 自动触发 10 次、全部 CRC 通过、统计报告 | 2 h |
| M1-T7 | 验收测试 | 原始日志/报告（measurements） | §10 全表；目标 vs 实测分开 | 3 h |
| M1-T8 | 文档与记录：`PROTOCOL_M1.md`、ADR（时间基准/环/窗口）、session、STATUS、tag `m1` | 记录齐全 | 复查可复现命令 | 2 h |
| **合计** | | | | **约 25 h ≈ 1.5–2 周（按 15 h/周）** |

依赖关系：T0 → T1 → T2 → T3 → T4 → T5 → T6 → T7 → T8（T1/T2 可在 T0 后并行，但单人串行更稳）。

---

## 10. 验收标准（目标值，实测填表；未测不写通过）

| # | 测试 | 方法 | 目标/合格条件 | 证据 |
|---|---|---|---|---|
| A1 | 采样速率 | 10 分钟内帧/日志的 Δseq/Δts 统计 | 240 Hz 标称，实测偏差 ≤1% | 原始日志 + 统计输出 |
| A2 | 环覆盖 | 不触发运行 >17 s 后触发 | 窗口完整（pre 未被截断或按标志处理）；`overwritten` 与 seq 差一致 | 帧 + 串口统计 |
| A3 | 窗口长度 | 主机脚本自动触发 10 次 | 每次 `sample_count=960±2`；pre/post 边界正确 | 10 帧原始数据 |
| A4 | 数据完整性 | 合成模式（seq/时间戳/六轴模式）逐样本校验 | 无跳号/重复/错位；CRC 全通过 | m1_parser 报告 |
| A5 | 坏帧拒绝 | 单测构造截断/坏 CRC/未知版本/超长 | 全部拒绝且不越界/不崩溃 | 主机单测输出 |
| A6 | 复位重复 | 复位 3 次，每次触发一次 | 每次成功；boot_id 变化；event_id 从 1 开始 | 3 帧 + 说明 |
| A7 | 10 分钟连续 | 每 60 s 自动触发一次 | 无 HardFault/无死锁；统计合理；导出阻塞时间有记录 | 原始日志 |
| A8 | 资源 | map + 运行时统计 | 环 96 KiB、窗口 23 KiB 有明确段位置；栈余量有估计 | map 摘录 |

> 不把“没有错误日志”当成“零丢样”：能检测的范围（seq/CRC/计数）和不能观测的部分都要写清。

---

## 11. 时间安排（按 15 h/周）

- **第 1 周（15 h）**：T0（3）+ T1（3）+ T2（3）+ T3（2）+ T4 开始（4）→ 目标：板上能看到 240 Hz 样本流、
  按键触发一次并打印窗口统计（可能先文本暂代，T5 换成二进制）。
- **第 2 周（10 h）**：T4 收尾（2）+ T5（3）+ T6（2）+ T7（3）→ 目标：主机自动触发 10 次全部校验通过。
- **收尾（2 h）**：T8 文档/记录/tag。若实际超时，先保证 A1–A5，A6/A7 可缩为 3 次/5 分钟并注明。

---

## 12. 风险与对策

| 风险 | 影响 | 对策 |
|---|---|---|
| UART 115200 导出 960×24B≈23 KB 约 2 s 阻塞 | 主循环停顿，期间触发被忽略 | M1 明确记录阻塞时间与忽略计数；M2 改非阻塞/RTOS |
| ISR 与主循环对环索引竞争 | 数据错位/崩溃 | 索引短临界区；单生产者/单消费者；主机单测 + 板上日志核对 |
| CubeMX 重新生成丢自定义文件/组 | 构建中断 | `sync_keil_sources.ps1` 幂等注入 + 构建验证清单 |
| HSI 时钟误差使 240 Hz 偏离 | A1 超差 | 实测速率并记录；必要时改 HSE（M0 已记录 ST-LINK MCO 8 MHz 选项），M1 不在时钟上冒险 |
| 窗口/环 RAM 挤压栈 | 隐性问题 | 先查 map 再定容量；窗口 23 KiB/环 96 KiB 在 320 KiB AXI 内，栈仍在 AXI |
| 时间戳 32 位回绕 | 长运行错时间 | 64 位扩展 + 回绕单测；10 分钟测试覆盖不到回绕，靠单测 |

---

## 13. 需要你确认的默认选择（确认后我开工 T0）

1. **数据率/窗口/容量**：合成源 **240 Hz**、窗口 **前 2 s + 后 2 s**、环 **4096 条（96 KiB）**。
2. **导出格式**：USART3 用**二进制帧 + CRC32**（非文本 CSV），主机用 Python 解析。
3. **代码组织**：`firmware/app`、`firmware/protocol`、`firmware/bsp` 独立目录 + `sync_keil_sources.ps1`
   注入 Keil 工程（CubeMX 重生成后可一键恢复）；主机单测用 MinGW gcc。
4. **调试触发**：除 B1 按键外，临时支持 UART 单字节 `'T'` 命令触发（仅 M1，便于自动重复验收）。
5. **boot_id**：RTC 备份寄存器自增 + UID 混合；若备份域不可用则回退并标注“重启不可区分”。

如无异议，回复“按默认开始”，我就按 §9 的 T0→T1 开始，并在每完成一个可验收小步时停下来给你看证据（约 1–2 小时一个检查点）。
