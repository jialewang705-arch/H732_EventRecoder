# M4-T4：DRDY → EXTI11 → 时间戳/队列/任务/时间戳环 **PASS**（2026-12-03）

## 目标

把 LSM6DSV16X 的 DRDY 接到 PE11/EXTI11，在 ISR 只取 TIM2 时间戳并入队；
任务 drain 队列并写入诊断时间戳环；验证 60 s 以上速率/时间戳/丢样计数。

## 硬件/配置

| 项目 | 内容 |
|---|---|
| RC INT1 | **PE11 / CN10-6（D5）** |
| EXTI | PE11 上升沿，NVIC `<EXTI15_10_IRQn>` 优先级 6 |
| 传感器 INT1 | `INT1_CTRL=0x03`（DRDY_XL + DRDY_G） |
| DRDY 模式 | `CTRL4.drdy_pulsed=1`（脉宽约 75 µs） |
| ODR/量程 | 240 Hz / ±4 g / ±500 dps |
| ISR | 只读 TIM2 时间戳、`xQueueSendFromISR`、更新统计；不读 I2C |
| 队列 | 64 × `uint64_t` 时间戳 |
| 任务 | `drdy`，优先级 6，栈 384 words；drain 队列写 256 项时间戳环 |
| 命令 | `'G'` 开始、`'K'` 运行中统计、`'H'` 停止并统计、`'J'` 诊断 INT1_CTRL/PE11/EXTI pending |

### 关键问题：默认 DRDY 是 latched

第一次测试 `seq=0`、PE11 一直为高：默认 DRDY 是**锁存**的，未读输出寄存器就不会产生新上升沿。
改为 **pulsed（~75 µs）** 后正常；ISR 可以只拿时间戳，不必每次在 ISR 里读 I2C。

## 实测

### 短测（约 2.5 s）

```text
DRDY seq=602 q=602 drop=0 drain=602 ring=602/256 qmax=1
     dur_ms=2502 rate_x100=24016 min_us=4161 max_us=4166
```

### 长测（停止时约 94.5 s）

```text
DRDY seq=22711 q=22711 drop=0 drain=22711 ring=22711/256 qmax=1
     dur_ms=94535 rate_x100=24022 min_us=4160 max_us=4165
```

| 指标 | 结果 |
|---|---|
| DRDY 边沿数 | **22,711** |
| 时间跨度 | 94.535 s |
| 平均速率 | **240.22 Hz**（rate_x100=24022） |
| 队列丢弃 | **0** |
| 任务取走 | 22,711 = seq |
| 队列最大深度 | 1（深度 64） |
| 时间戳间隔 | min 4160 µs / max 4165 µs |
| 时间戳环 | 22,711 次写入 / 256 容量（滚动） |

- 时间戳来自 TIM2 1 MHz；无负间隔/乱序（max 仅 4165 µs）；
- 队列没有丢；任务能及时 drain；
- 这是 DRDY 节拍验证，**不是** 240 Hz 样本数据接入；样本读取/进 M1 ring 留 T6。

## 构建/回归

| 项目 | 结果 |
|---|---|
| Keil | **0 error 0 warning**；Code 116,494 / RO 1,594 / RW 60 / ZI 255,368 B |
| 烧录 | **Verify OK** |
| 固件 | `0.9.2-rtos-m4t4` |
| 主机测试 | **18/18 PASS** |
| health | 240 Hz |
| UART 帧回归 | 1/1 PASS |
| hex SHA256 | `5AC896734E1A0AD8C450174BAD1EB5EF046B6C3C5F9254C47AE1F15BADAC48A0` |

## 边界

- ISR 只时间戳，不读样本；诊断环只有时间戳，T6 才接真实样本到 M1 ring；
- 未做 FIFO（T5）；
- 当前 I2C 100 kHz；T4 不涉及 I2C 采样；
- `'J'` 仅诊断；`'K'` 长时间测试用；`'H'` 停止并打印。

## 文件

| 文件 | 内容 |
|---|---|
| `t4_short_pulsed.txt` | 短测（602 edges, 240.16 Hz） |
| `t4_60s_clean.txt` | 60 s 测试原始串口（health 与统计可能交错） |
| `t4_stop_after60s.txt` | 停止时完整统计（94.5 s，22,711 edges） |
| `drdy_longrun_extracted.txt` | 提取出的长测统计行 |
| `health_t4.txt` | 长测后 health |
| `uart_frame/` | UART 帧回归 |
| `host_tests.log` | 18/18 主机测试 |
| `build_size.txt` / `hex_sha.txt` | 构建尺寸 / hex 哈希 |
