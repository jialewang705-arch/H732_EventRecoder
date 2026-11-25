# M2-T5 测量记录：导出任务非阻塞发送（2026-11-25 16:11）

固件：`0.7.5-rtos-t5`，hex SHA256
`5AB0DF2A853F661F51D803F139D522A5C8BC8E2763C27D77F6C47F92647DAA8E`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。

## 文件

| 文件 | 内容 |
|---|---|
| `uart_frame_capture.bin` | 启动 3 s 后发 1 个 `'T'`，抓 6 s（含 23,088 B 帧） |
| `uart_frame.bin` / `uart_frame_summary.json` | 主机解析出的帧与摘要 |
| `two_frames_capture.bin` | 两次 `'T'`（间隔 3 s），抓 12 s（含 2 帧） |
| `two_frames_summary.json` | 两帧解析摘要 |
| `map_rtos_t5.txt` | map：s_frame/环/双窗口/heap 地址与 AXI 区域 |

## 结果

### 单帧

```
frames=1 errors=0
frame[0] boot=0x65020011 event=1 trig=uart count=960 seq=[241..1200]
         ts=[1012376..5008529] rate=239.98Hz flags=synthetic,trigger_uart
         crc=0x1ABC687F crc_ok=True seq_ok=True ts_mono=True
```

### 双帧

```
frames=2 errors=0
frame[0] seq=[241..1200]  crc_ok=True
frame[1] seq=[963..1922]  crc_ok=True
```

### 健康行（导出后）

```
... win rd=1 ok=1 bad=0 drop=0 exp=1 ok=1 to=0 err=0 logdrop=10 last=241-1200 ...
... ring p=1688 ovw=0 isr=1688 ... acq=1692(478) ...
```

- 导出 2 s 内采集继续（ring p 前进约 480，`ovw=0`）；
- `exp ok=1/2`、`to=err=0`；`logdrop` 表示健康日志因发送锁被丢弃（按设计）。

## 备注

- 单帧传输的理论时间 23,088×10/115,200 ≈ 2.00 s；实测窗口 READY 后到下一 HEALTH 约 2.03 s，一致。
- 两帧窗口 seq 有重叠（触发串行处理导致），不是数据错误；T7 再评估。
