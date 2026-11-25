# M1-T6 测量记录：主机采集/校验工具（2026-11-25 11:00）

固件：0.6.0（T5 版本，T6 未改固件），hex SHA256
`2DC2592623A70AD4F75FF645C810A2B5E14FB11BFA332DF44DFEA1DEAC6A36AC`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1。
工具：`host_tools/m1_host_tool.py`（pyserial 3.5）。

## 文件

| 文件 | 内容 |
|---|---|
| `tool_run_10frames.txt` | 10 帧自动触发/接收/校验的完整终端输出 |
| `report.json` | 每帧结构：boot_id/event_id/sample_count/seq 范围/ts 范围/rate/CRC/host_dt/problems |
| `frame_00.bin` … `frame_09.bin` | 10 个通过校验的帧（各 23,088 B） |

## 结果（10/10 PASS）

```
[1/10] OK boot=0x65020004 event=10 count=960 seq=[59548..60507] rate=239.98Hz crc=0x0B838CF9 host_dt=4.016s
[2/10] OK boot=0x65020004 event=11 count=960 seq=[60523..61482] rate=239.98Hz crc=0x61E76D62 host_dt=4.016s
...
[10/10] OK boot=0x65020004 event=19 count=960 seq=[68326..69285] rate=239.98Hz crc=0xFFA8DB39 host_dt=4.016s

frames_ok=10/10 failures=0
RESULT: PASS
```

核对：
1. **boot_id 恒定** 0x65020004 → 10 帧来自同一次启动；
2. **event_id 10→19 逐帧 +1**（前面手动测试已触发到 9，故从 10 开始）；
3. **每帧 960 条**，`seq` 范围连续且帧间不重叠（如 59548..60507 → 60523..61482）；
4. **rate=239.98 Hz**（由首末时间戳算），与标称一致；
5. **CRC 由主机独立实现**（Python 版 CRC-32/MPEG-2）校验通过；
6. **host_dt≈4.016 s** = 2 s post 窗口 + 约 2.01 s 导出 + 轮询/处理开销；
7. 每帧 `flags` 含 synthetic + trigger_uart。

## 工具实现中实际踩到的坑（已修）

- **流式 magic 同步 bug**：pyserial 逐字节读取时，`'E'`、`'R'` 可能分两次到达；
  首版“找不到 magic 就丢弃整个缓冲”会把单独的 `'E'` 丢掉，导致永远同步不上（工具超时、0 字节）。
  修复：找不到 magic 时只丢到**倒数第 1 个字节**，保留可能是半截 magic 的字节。
- **ST-LINK VCP 偶发 `ClearCommError / device not recognized`**：工具现在会自动重开串口并重试当前帧一次。
- 详细说明见 `docs/HOST_TOOL.md` 与 `host_tools/README.md`。

## 限制

- 工具按 115200 串口设计，一帧约 2 s 导出；10 帧约 40 s（T7 长测需加间隔）。
- 只校验“帧结构 + 序号 + 时间戳 + CRC”，不校验六轴数值模式（T7 会补模式校验）。
- 主机 `host_dt` 是墙钟观察值，包含 post 窗口，不等于设备内部延迟。
