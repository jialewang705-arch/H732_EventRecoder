# M2-T4 测量记录：窗口任务 + 双缓冲（2026-11-25 15:44）

固件：`0.7.4-rtos-t4`，hex SHA256
`36B63D85E2533CEC5E4F740AD0B264D25934C5BB56A9123DDF5D14F23F020F28`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。

## 文件

| 文件 | 内容 |
|---|---|
| `single_trigger_capture.txt` | 启动 3 s 后发 1 个 `'T'`，抓 10 s：窗口 READY/校验/槽位归还 |
| `storm_capture.txt` | 连发 15 个 `'T'`，抓 12 s：触发队列丢弃、窗口串行产出 |
| `map_rtos_t4.txt` | map 摘录：环/双窗口/heap 地址与 AXI 区域大小 |

## 结果摘要

### 单次触发

```
HEALTH t=3001 ... trig q=1 rx=1 drop=0 uart b=1 ... | win rd=0 ... free=11 ...
HEALTH t=5000 ... trig q=1 rx=1 drop=0 uart b=1 ... | win rd=1 ok=1 bad=0 drop=0 exp=1 last=241-1200 ... free=20
```

- 窗口 960 条连续 seq（241..1200），post_lost=0；
- 槽位 free：2 → 1（捕获中）→ 2（导出归还）。

### 触发风暴（15 个 `'T'`）

```
t=9000  trig q=5 rx=4 drop=10 uart b=15 | win rd=3 ok=3 bad=0 drop=0 exp=3 last=1201-2160
t=11000 trig q=5 rx=5 drop=10 uart b=15 | win rd=4 ok=4 bad=0 drop=0 exp=4 last=1681-2640
t=13000 trig q=5 rx=5 drop=10 uart b=15 | win rd=5 ok=5 bad=0 drop=0 exp=5 last=2161-3120
```

- 触发队列容量 4（+ 正在处理 1 个），其余 10 个按策略丢弃并计数；
- 窗口串行产出，每 ~2 s 一个；`bad=0`，`drop=0`（槽位未耗尽）；
- 每个窗口跨度 959（960 条连续）。

## 资源

- 环 98,304 B + 双窗口 46,080 B + heap 32,768 B；
- RW_IRAM2 179,856 / 327,680 B → **AXI 余量 147,824 B（≈144 KiB）**；
- 运行期 heap 19,840 B 空闲、min 相同；window 任务 HWM 474/512 words。

## 备注

- T4 的 export 任务只是“校验+20 ms 模拟+归还槽位”，没有实际串口帧输出（T5）。
- 风暴测试中的 `drop=10` 是设计内丢弃（trigger 队列满），不是采集/环丢样；
  采集侧 `ring ovw=0` 全程保持。
- 窗口捕获期间新触发排队，处理时用“当前环”取 pre，因此延迟触发的 pre 窗口会后移（已记录，T7 评估）。
