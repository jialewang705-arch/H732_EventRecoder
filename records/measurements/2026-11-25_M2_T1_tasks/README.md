# M2-T1 测量记录：任务骨架/队列/资源（2026-11-25 14:47）

固件：`0.7.1-rtos-t1`，hex SHA256
`0A3E476AF743B163794B7C759A65C2BF3BA0472713F21B1094768AAB5F272EF4`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。

## 文件

| 文件 | 内容 |
|---|---|
| `health_capture.txt` | 复位后 6 s 串口：BOOT 横幅 + 每秒 HEALTH 行 |

## 结果摘要

```
BOOT H723_EventRecorder M2 fw=0.7.1-rtos-t1 boot=0x65020013 bk=1 tbclk=96000000 tb_rc=0
HEALTH t=0    hal=10   heap=20184 min=20184 | acq=0(487) cmd=0(351) win=0(479) exp=0(479) | q trig=04 uart=032 exp=02 led=1
HEALTH t=1000 hal=1010 heap=20184 min=20184 | acq=1(487) cmd=1(351) win=1(479) exp=1(479) | q trig=04 uart=032 exp=02 led=0
...
```

- 5 任务全部存活；计数每秒 +1（T1 用 1 s 超时唤醒占位）。
- heap 空闲 20,184 B（32 KiB），最低值相同 → 无运行期增长。
- 栈 HWM：acq 487/512、cmd 351/384、win 479/512、exp 479/512（又：health 未打印自身，见下）。
- 队列空：trigger 4、uart_rx 32、export 2（空格数）。
- RTOS tick 与 HAL tick 均 1 kHz；LED 每秒翻转。

## 备注

- 健康任务未打印自己的 HWM（T6 会补），当前最大风险是 health 自身栈；T6 前会补上。
- 5 个任务 + 3 队列 + idle/timer 任务共占用 heap 12,584 B；M1 的 96 KiB 环/窗口仍是静态区（T4 迁移后加入）。
- T1 的计数只证明任务在跑，不代表真实吞吐；T2 起替换为生产/消费统计。
