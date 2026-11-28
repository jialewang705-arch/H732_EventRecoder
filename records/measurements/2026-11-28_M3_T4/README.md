# M3-T4 测量：慢消费者/不读 TCP，发送有界、采集不受影响（2026-11-28）

## 目标

- 主机连上 TCP 后**故意不读**（并连续触发多帧），验证板子发送不会无限阻塞；
- 采集仍 240 Hz、不丢采集；
- 发送失败/超时有计数（有界），断开后能重连并正常收帧。

## 固件改动

1. `lwipopts.h`：`LWIP_SO_SNDTIMEO 1`；
2. `net_task.c`：accept 后 `netconn_set_sendtimeout(conn, 2000)`；
3. **关键**：lwIP 在 `send_timeout != 0` 时把 `netconn_write()` 当成 non-blocking，
   而 `netconn_write()` 没有 `bytes_written` 参数，会直接返回 `ERR_VAL`。
   改用 `netconn_write_partly()` 分块 + 循环（`net_write_all()`），每次最多等 2 s；
4. 发送失败路径补 `xSemaphoreGive(s_net_tx_done)`，避免 export 等 5 s 超时后
   net 任务才失败、结果指针失效。

## 测试

`host_tools/m3_slow_consumer.py`：

1. 连接 TCP，设 `SO_RCVBUF=4096`；
2. 连续发 5 个 UART `'T'`，**10 s 不读**；
3. 期望：板子发送超时/连接被关闭，发送失败有界；
4. 重连、再触发、正常收一帧并校验。

## 结果

| 项目 | 结果 |
|---|---|
| phase1 | 不读 10 s；板子关闭连接；主机侧缓存 **14,316 / 23,088 B** |
| 板子计数 | `exp done=5 ok=3 nerr=2`；`net ntx=4/1/1`（ok/err/timeout） |
| 采集 | **240 Hz** 全程（`ring p` 持续增长） |
| 窗口触发 | `win drop=3`（5 个触发快于处理，有界丢弃） |
| phase2 | 重连后一帧 23,088 B，CRC/seq/ts 全通过 |
| ping | 5/5 |
| 构建 | 0 error 0 warning；Code 83,486 / RO 1,354 / RW 56 / ZI 255,140 B |
| hex SHA256 | `8E5A1C19D8F0EBF101B61B62BEEE0B27C42EC4FE2D174D1692656F85D439A2DF` |
| 烧录 | Erase/Programming/Verify OK（无 Partial） |

健康行（慢消费者之后）：

```
... exp done=5 ok=3 to=0 nok=3 nerr=2 ...
... net L=1 C=1 srv=1 conn=0 ntx=4/1/1 ...
... ring p=18478 ... hz=240 ...
```

## 结论

- **T4：PASS**：慢消费者/不读不会拖死采集；发送失败有界（2 s send timeout + 连接关闭）；
  重连后正常收帧；
- 说明：`nerr=2` 是 5 次触发里的两次发送失败；`win drop=3` 是触发快于窗口处理的正常有界丢弃；
  `tx_timeout=1` 是 netconn 层的一次等待超时，未导致采集/任务挂死；
- 遗留：更极端“长时间持续发帧 + 主机完全不读”的长稳留到 T7；DWT 指标仍有观察项。

## 文件

| 文件 | 内容 |
|---|---|
| `slow2/slow_consumer_report.json` | 慢消费者两阶段结果 |
| `slow2/phase2_raw.bin` | 恢复后的 TCP 帧 |
| `health_after_slow3.txt` | 慢消费者后的健康行 |
| `sanity/` | 正常 TCP 对照（1 帧） |
| `ping_after_t4.txt` | 测试后 ping |
