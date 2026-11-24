# M1-T3 测量记录：240 Hz 合成数据源（2026-11-24 20:13）

固件：T3 版本（`BOOT … M1 fw=0.4.0`），hex SHA256
`900F1DAB4F1A71F5E8AD45301B2C7E535F6E8DF14BF76508E9795A725E36037B`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1；烧录日志 `../../build/2026-11-24_m1t3_flash.log`。

## 文件

| 文件 | 内容 |
|---|---|
| `synth_source_capture.txt` | 跨复位串口采集：BOOT/SRCSTART + 12 条 SRC 统计（覆盖环满前后） |

## 原始统计（节选）

```
BOOT H723_EventRecorder M1 fw=0.4.0 boot=0x65020009 bk=1 tbclk=96000000 tb_rc=0
SRCSTART rc=0
SRC seq=360   ovw=0    cnt=360  isr=360  rate=239Hz t=1510972us
SRC seq=842   ovw=0    cnt=842  isr=842  rate=239Hz t=3519972us
SRC seq=1325  ovw=0    cnt=1325 isr=1325 rate=240Hz t=5528973us
...
SRC seq=3735  ovw=0    cnt=3735 isr=3735 rate=239Hz t=15573972us
SRC seq=4217  ovw=121  cnt=4096 isr=4217 rate=239Hz t=17582972us
SRC seq=4699  ovw=603  cnt=4096 isr=4699 rate=239Hz t=19591972us
SRC seq=5182  ovw=1086 cnt=4096 isr=5182 rate=240Hz t=21600972us
SRC seq=5664  ovw=1568 cnt=4096 isr=5664 rate=239Hz t=23609972us
```

## 核对

1. **速率**：统计行间隔 ≈2.0090 s，Δseq = 482~483 → 239.9~240.4 Hz；
   固件内 `rate=239/240`（整数），12 次平均 239.2；标称 239.98 Hz（PSC=95、ARR=4166），偏差 <0.4%。
2. **序号连续性**：seq 单调递增，每次恰好 +482/+483（≈2 s × 240 Hz），无跳号/重复。
3. **ISR 对齐**：`isr == seq` 每条都成立 → 每个 TIM6 更新中断恰好产生并压入一条记录，无丢失/重复。
4. **覆盖策略**：seq=4096 之前 `ovw=0`、`cnt=seq`；之后 `cnt=4096` 且 `ovw = seq − 4096`
   （4217→121，4699→603，5182→1086，5664→1568），与“满时覆盖最旧”一致。
5. **时间戳**：`t=` 与主机观察的 2 s 级间隔一致；时间基准速率此前测得 +0.38%。

## 限制

- 合成数据；不代表真实传感器。
- 2 s 统计窗口的 rate 是整数四舍五入，不能当精密频率计使用；需要更准可看 Δseq/Δt 或用示波器测 GPIO。
- 未做长时间（>1 h）频率漂移统计；M5 再补。
