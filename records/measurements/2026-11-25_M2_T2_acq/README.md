# M2-T2 测量记录：采集任务化（2026-11-25 14:55）

固件：`0.7.2-rtos-t2`，hex SHA256
`66C2C34096F27DEE0630E85DBE49C1308638C8E5B4228EEB88E38D26D9F8CC49`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。

## 文件

| 文件 | 内容 |
|---|---|
| `acq_capture.txt` | 复位后 8 s 串口：BOOT 横幅 + 每秒 HEALTH 行（ring/acq/队列/heap） |
| `acq_summary.txt` | 解析后的逐秒 p/ovw/isr/acq/hwm/heap |
| `map_rtos_t2.txt` | map 摘录：ring/window/heap 地址与 AXI 区域大小 |

## 结果

```
BOOT H723_EventRecorder M2 fw=0.7.2-rtos-t2 boot=0x65020015 bk=1 tbclk=96000000 tb_rc=0
HEALTH t=0    ... ring p=0    ovw=0 cnt=0    isr=0
HEALTH t=1000 ... ring p=240  ovw=0 cnt=240  isr=240
HEALTH t=2000 ... ring p=479  ovw=0 cnt=479  isr=479
HEALTH t=3000 ... ring p=719  ovw=0 cnt=719  isr=719
HEALTH t=4000 ... ring p=959  ovw=0 cnt=959  isr=959
HEALTH t=5000 ... ring p=1199 ovw=0 cnt=1199 isr=1199
HEALTH t=6000 ... ring p=1439 ovw=0 cnt=1439 isr=1439
HEALTH t=7000 ... ring p=1679 ovw=0 cnt=1679 isr=1679
HEALTH t=8000 ... ring p=1919 ovw=0 cnt=1919 isr=1919
```

- **平均速率 239.875 Hz**（8 s，Δp/Δt）；
- `isr == produced`、`ovw=0`、队列 `smp=0/16`、`drop=0`；
- heap 空闲 19,968 B、min 相同；acq 栈 HWM 478/512 words；
- 每秒 p 增量 239/240 交替（239.875 平均），符合 240 Hz 标称与 TIM6 239.98 Hz 实际配置。

## 资源（T2 起 M1 静态缓冲恢复）

- 环 98,304 B @0x24000388；窗口 23,040 B @0x24018388；FreeRTOS heap 32,768 B @0x2401DD88；
- RW_IRAM2 156,624 B / 327,680 B → **AXI 余量 171,056 B（≈167 KiB）**。

## 备注

- `acq` 计数比 `produced` 多 2：启动时 1 s 超时唤醒占位 + 末尾统计窗口差异，不代表丢样；
  丢样看 `ovw`/`drop`/`isr` 对照。
