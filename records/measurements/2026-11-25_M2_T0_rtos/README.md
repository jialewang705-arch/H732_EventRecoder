# M2-T0 测量记录：FreeRTOS 接入与最小任务（2026-11-25 14:36）

固件：`0.7.0-rtos-t0`，hex SHA256
`64A2D4CCFCEEDD127C0358D55F2EE8C73355797BD4DE0464E17751DC0BAB2D2D`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。

## 文件

| 文件 | 内容 |
|---|---|
| `boot_banner_capture.txt` | 复位后完整串口输出（BOOT 横幅 + RTOS t0 心跳） |
| `boot_rtos_serial.txt` | 8 s 连续心跳采集（tick 连续、led 翻转） |
| `boot_across_reset.txt` / `boot_across_reset2.txt` | 尝试“边抓边复位”的原始记录（未能捕获复位，仅作过程记录） |
| `map_rtos.txt` | map 摘录：`ucHeap`/`SysTick_Handler`/`TIM7_IRQHandler`/`HAL_InitTick` 等 |

## 结果摘要

```
BOOT H723_EventRecorder M2 fw=0.7.0-rtos-t0 boot=0x6502000F bk=1 tbclk=96000000 tb_rc=0
RTOS t0 tick=1    hal=10    heap=29136 min=29136 hwm=232 led=1
RTOS t0 tick=1001 hal=1011  heap=29136 min=29136 hwm=227 led=0
RTOS t0 tick=2001 hal=2011  heap=29136 min=29136 hwm=227 led=1
RTOS t0 tick=3001 hal=3011  heap=29136 min=29136 hwm=227 led=0
...
```

- RTOS tick 1 kHz；HAL tick（TIM7）1 kHz；两者独立且稳定；
- heap 空闲 29,136 B（32 KiB heap），最低值与当前一致 → 无运行期持续分配；
- t0 任务栈 HWM 227 words（共 256），余量约 11%…实际“空闲 227/256”即已用 29 words；
- LED 每秒翻转，串口连续采集 8 s 无断点；
- 抓复位后横幅的方法：pyocd `reset_and_halt` → 打开串口 → `resume`（避免横幅在开端口前就打印完）。

## 备注

- `boot_across_reset*.txt` 里没有 BOOT，是因为 `pyocd reset` 在该时段没有真正复位目标；
  后来改用 pyocd API `reset_and_halt`+`resume` 并先开串口，才抓到横幅。过程保留，说明“复位抓包”方法很重要。
