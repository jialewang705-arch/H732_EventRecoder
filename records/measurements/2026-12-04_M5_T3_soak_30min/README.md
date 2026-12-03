# M5-T3：修复后 30 min 真实源 + 30/30 帧 **PASS**（2026-12-04）

## 结果

`host_tools/m4_soak_v2.py`（后台线程持续 drain 串口 + 写锁 + TCP 重连）：

```text
duration=1800s interval=60s
frames=30/30
reconnects=0
serial_bytes=1,362,908
DRDY seq=420452 q=420452 drop=0 drain=420452 ring=552413/256 qmax=1
pub=420445 rerr=0
dur_ms=1750654 rate_x100=24016 min_us=4159 max_us=4168
RESULT: PASS
```

- 30/30 周期 v2 帧全部 CRC/seq/ts 通过；
- 真实源连续约 **29.2 min**（首帧到最后 K 统计 29.18 min；测试窗口 30 min）；
- 队列丢 **0**、I2C 读错 **0**；
- 串口累计 drain **1.36 MB**（约 758 B/s），证明旧 harness 不读串口会长期积压；
- TCP 重连 0；写 `'T'` 耗时约 2.1 s（主要是帧接收/触发等待）。

## 与旧 harness 对比

| 项目 | 旧（不读串口） | 新（持续 drain） |
|---|---|---|
| 30 min 周期帧 | **15/30**（第16帧卡住） | **30/30** |
| 串口输出 | 不读，积压 | 1.36 MB 全部落盘 |
| TCP 重连 | 无 | 0（本可通过） |
| 板子 DRDY | 连续，未停 | 连续，0 丢 |

结论：ISSUE-0011 是**主机测试工具未 drain 串口**导致的饱和/阻塞；
不是 M4 固件丢样。修复为 `m4_soak_v2.py` 的串口 reader 线程 + 锁 + TCP 重连。

## 残余观察

- 第 8 帧触发从 t=480 推迟到 t=521（约 41 s 主机侧停顿），但之后恢复且 30/30 完成；
  说明主机/Windows 侧仍可能有调度/睡眠停顿，不能保证严格 60 s 节拍；
- 该停顿不丢板子数据；若做严格 60 s 节拍测试，需关闭主机睡眠/USB 选择性挂起。

## 文件

| 文件 | 内容 |
|---|---|
| `soak_report.json` | 30 帧统计、失败、DRDY 统计、serial bytes |
| `frames/frame_00..29.bin` | 30 个完整 v2 帧 |
| `serial.log` | 完整串口流（health + K 输出） |
