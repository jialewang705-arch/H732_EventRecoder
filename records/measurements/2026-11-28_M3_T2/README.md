# M3-T2 测量：TCP 帧传输（2026-11-28）

## 目标

板子作为 TCP server（端口 5000），export 任务在 TCP 客户端连接时通过 lwIP **netconn**
发送 23,088 B 事件帧；主机接收并用 `m1_frame_parser.py` 校验 CRC/seq/ts。

## 实现

- `net_task.c`：
  - `netconn_new(NETCONN_TCP)` → `netconn_bind(IP_ADDR_ANY, 5000)` → `netconn_listen()`；
  - 每个连接：`netconn_set_recvtimeout(100)` + `netconn_recv()` 检测客户端关闭；
  - 接收 `net_tx_msg_t` 队列消息 → `netconn_write(..., NETCONN_COPY)` → 给完成信号量；
  - `g_net_connected/srv_ready/tx_ok/err/timeout` 计数。
- `task_export.c`：
  - 有 TCP 客户端时走 `net_send_frame(s_frame, len, 5000ms)`（与 UART **互斥**，避免双发）；
  - 没有客户端时保持原 UART 路径（fallback）；
  - 成功计入 `g_export_net_ok` / `g_export_ok`，失败计入 `g_export_net_err`。
- 主机工具：`host_tools/m3_tcp_frame.py`（连接 → 发 UART `'T'` → 收 TCP 流 → 解析/保存）。

## 结果（10 次连续测试）

每次：连接 TCP → 发送 UART `'T'` → 收到 **23,088 B** 一帧 → 校验通过 → 断开。

| 次 | event | seq | 结果 |
|---|---|---|---|
| 1 | 1 | 1131..2090 | PASS（CRC/seq/ts/len 全 OK） |
| 2 | 2 | 2023..2982 | PASS |
| 3 | 3 | 2915..3874 | PASS |
| 4 | 4 | 5811..6770 | PASS |
| 5 | 5 | 6535..7494 | PASS |
| 6 | 6 | 7262..8221 | PASS |
| 7 | 7 | 7985..8944 | PASS |
| 8 | 8 | 8705..9664 | PASS |
| 9 | 9 | 9428..10387 | PASS |
| 10 | 10 | 10151..11110 | PASS |

健康行（10 帧后）：

```
... exp done=10 ok=10 to=0 nok=10 nerr=0 ...
... net L=1 C=1 rc=0 ip=192.168.1.50 eth=64/2/0 srv=1 conn=0 ntx=10/0/0 ...
... ring p=11279 ... hz=240 ... heap=10064 min=9864 ...
```

- `nok=10/nerr=0`：10 帧网络发送全部成功；
- `conn=0`：每次客户端断开后服务器回到 listen，可再次接受（基础重连）；
- ping 仍 3/3，采集 240 Hz；
- `eth=64/2/0`：STARTED；ErrorCode=2（HAL_ETH_ERROR_BUSY 的瞬时状态），DMAError=0，
  未影响收发（T5/T7 再核）。

## 构建

| 项目 | 结果 |
|---|---|
| 构建 | 0 error 0 warning |
| 尺寸 | Code 82,830 / RO 1,354 / RW 12,924 / ZI 242,256 B |
| hex SHA256 | `23A7645FCB7F6F2D2BDD319E53A25C827A5A92363B532C936913F8AA428C7530` |
| 烧录 | D2 区域仍 **Partial**（T1b 绝对段遗留，T5 修） |

## 文件

| 文件 | 内容 |
|---|---|
| `run1..run10/tcp_raw.bin` | 每次 TCP 原始字节（23,088 B） |
| `run1..run10/tcp_report.json` | 每帧校验摘要 |
| `run1..run10/tcp_frame.bin` | 提取的帧 |
| `health_after_10.txt` | 10 帧后的健康行 |
| `ping_after_t2.txt` | TCP 测试后的 ping |

## 结论

- **M3-T2：PASS**（10/10 帧 TCP 传输 + 主机独立校验，采集 240 Hz、可重连）；
- 遗留：烧录 Partial（T5 scatter/MPU）；T3 还要测**网线拔插/link down**；
  `eth ErrorCode=2` 瞬时值后续观察；DWT 指标仍有观察项。
