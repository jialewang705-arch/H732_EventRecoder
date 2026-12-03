# M5-T1：长跑帧采集卡顿——串口持续 drain 修复（进行中）

## 现象（M4-T7 旧 harness）

- 2026-12-03 30 min 真实源复跑：
  - 真实源/DRDY 持续 **31.45 min**，453,359 边沿，published 453,352，0 队列丢/0 读错；
  - 但周期 TCP 帧只到 **15/30**；
  - 第 16 帧 `NO FRAME raw=5840`，之后脚本未再触发；
  - 旧脚本**运行期间不读取串口 health 输出**。
- 另一次 24 帧后 COM5/ST-LINK/Ethernet 同时消失，是物理/USB 断连，另记。

## 候选根因

- 板子每秒输出 HEALTH/NET 文本；旧 harness 只写 `'T'`、不读串口；
- 未读数据在主机 USB CDC/串口接收侧累积，可能造成流控/驱动阻塞；
- 这是**主机侧测试工具问题**，不是 M4 固件丢样（DRDY/发布统计连续）。

## 修复

`host_tools/m4_soak_v2.py`：

1. 后台线程持续读取串口，落盘 `serial.log`；
2. 串口写入加锁，记录每次 `'T'` 写耗时；
3. TCP 每帧接收；异常时重连并继续，不因单帧失败终止整个 soak；
4. 结束前 `K` 读 DRDY 统计、`S` 回合成。

## 5 min 验证（2026-12-04）

```text
frames=30/30, reconnects=0
serial_bytes=230631
DRDY seq=71095 q=71095 drop=0 drain=71095 pub=71088 rerr=0
dur_ms=295978 rate_x100=24019 min_us=4160 max_us=4167
write_ms≈2072–2165
RESULT: PASS
```

- 5 min 内 30/30 帧，CRC/seq/ts 通过；
- 串口持续 drain 230,631 B（约 769 B/s），说明旧 harness 不读时会积压；
- **30 min 验证进行中**（M5-T3），不能仅凭 5 min 宣布修复完成。

## 状态

- 修复/harness：已写；
- 5 min：PASS；
- 30 min：**进行中**；
- 根因仍是“候选”，30 min 通过后再确认。

## 证据

`records/measurements/2026-12-04_M5_T1_soak_v2_5min/`
