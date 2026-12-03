# M5-T4：基线对比（synthetic vs real；M3 vs M4）

## 1. 同一固件（M4 `0.9.3-rtos-m4t6`）synthetic vs real

| 指标 | synthetic | real | 说明 |
|---|---|---|---|
| health | 240 Hz | 240 Hz | 两者均正常 |
| CPU（health `cpu=`） | **8%** | **42%** | real 路径每 4 ms 做一次 12 B I2C 轮询读；CPU 明显升高 |
| heap `=min` | 7,816 / 7,616 B | 7,816 / 7,616 B | 无明显差异 |
| 队列 | `q smp=0/1` | `q smp=0/1` | 采样队列无积压 |
| 帧 | v1 240 Hz | v2 240 Hz | 协议/长度不同 |

**解释**：real 路径的 I2C 是**阻塞轮询**，在 100 kHz 下每样本约 1.2–1.3 ms，
占 4.17 ms 周期的约 30%，CPU=42% 与此量级一致；这不是“采样失败”，是 M4 的实现代价。
M5 若继续优化，优先考虑 400 kHz 或 I2C DMA（尚未做，不写成已优化）。

## 2. M3（synthetic v1）vs M4（真实 v2）

| 指标 | M3 | M4 |
|---|---|---|
| 数据源 | synthetic（TIM6） | LSM6DSV16X（DRDY） |
| 协议 | v1 23,088 B | v2 23,104 B（+16 B meta） |
| 帧率 | 239.98 Hz | UART 240.27 Hz / TCP 240.10 Hz（实测） |
| Code | 84,390 B | 118,862 B |
| RO | 1,418 B | 1,670 B |
| RW | 56 B | 60 B |
| ZI | 255,212 B | 255,392 B |
| 实时源 CPU | — | 42%（100 kHz 轮询 I2C） |

- CPU 的 “real 42%” 不能和 M3 的 synthetic 8% 直接当作效率退化：
  数据源/总线工作不同；但可从 400 kHz/DMA 方向优化；
- ZI 仅 +180 B，主要代码/驱动增加；
- M4 协议 v2 仍是同一窗口路径，v1 回归保留。

## 3. 结论

- 基线差异可解释，没有发现内存泄漏/帧率退化；
- 真实源 CPU 约 42%，作为 M5 记录与后续优化候选；
- 未做 400 kHz/DMA，不在本报告声称优化。

## 证据

- `health_real.txt`（real）
- M5-T0 `health_baseline.txt`（synthetic）
- M3 验收报告资源字段
- M4 T6/T7 帧率证据
