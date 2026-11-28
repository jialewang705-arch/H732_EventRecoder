# host_tools

主机侧工具（PC 上运行）。M1 阶段用于**自动触发事件窗口、接收串口二进制帧、独立校验并保存**。

| 文件 | 用途 |
|---|---|
| `m1_host_tool.py` | **实时采集/校验**：自动发 `'T'` 触发，逐帧接收、校验 CRC/长度/seq/ts、保存 frame + `report.json`，支持 10 帧连续跑 |
| `m1_host_tool.cmd` | 上面的 Windows 包装（依次尝试 `py -3` → `python` → 本机 DSH Python） |
| `m1_frame_parser.py` | **离线解析**：从原始抓包里按 magic 扫描帧，校验并输出摘要/JSON/提取 frame |
| `m1_analyze_raw.py` | **raw log 统计**：从 `--raw-log` 文件统计 SRC 速率/覆盖关系/EVT/EXPORT/BOOT（T7 验收用） |
| `m3_tcp_frame.py` | **M3-T2 TCP 收帧/校验**：连接板子 TCP server（192.168.1.50:5000），发 UART `'T'`，接收并校验 23,088 B 帧（复用 `m1_frame_parser`） |
| `m3_slow_consumer.py` | **M3-T4 慢消费者**：连接后不读 10 s + 多触发，验证发送有界/连接关闭，再重连收帧 |
| `m3_health_parse.py` | **M3-T6 健康行解析**：HEALTH/NET 行 → CSV/JSON，缺失字段检查 |
| `m3_soak.py` | **M3-T7 长稳**：单进程持有 COM5 抓 HEALTH/NET，并每 30 s 连接 TCP/触发/校验一帧，跑 10 min |
| `capture_serial_raw.ps1` | 抓原始串口字节（可选发一个触发字节），保存为 `.bin` 供离线解析 |

## 依赖

- Python 3.8+；
- `pyserial`：`python -m pip install pyserial`（本机已装 3.5）；
- 串口：NUCLEO-H723ZG 的 ST-LINK VCP，M1 实测为 **COM5** @115200 8N1。

## 常用命令

```bat
:: 实时跑 10 帧（自动触发、校验、保存到 out\）
python host_tools\m1_host_tool.py --port COM5 --frames 10 --out-dir out

:: T7 长稳：先空跑 20 s，再每 60 s 触发一帧，共 10 帧（约 10 分钟），并保存完整串口流
python host_tools\m1_host_tool.py --port COM5 --frames 10 --interval 60 ^
    --initial-delay 20 --raw-log soak_raw.bin --out-dir soak_frames

:: 离线解析已抓到的原始字节
python host_tools\m1_frame_parser.py raw_capture.bin --out-frame frame.bin --json summary.json

:: 抓原始字节并自动触发一次（PowerShell）
powershell -NoProfile -ExecutionPolicy Bypass -File host_tools\capture_serial_raw.ps1 -Port COM5 -Out raw.bin -Trigger T -Seconds 10
```

主要选项：`--frames`（帧数）、`--interval`（帧间隔秒）、`--initial-delay`（首次触发前空跑秒数）、
`--raw-log`（保存完整串口流）、`--no-pattern-check`（关闭六轴模式校验）、`--timeout`（单帧超时）。

## 退出码

| 工具 | 0 | 1 | 2 |
|---|---|---|---|
| `m1_host_tool.py` | 所有帧通过 | 超时/坏帧/跨帧不一致 | 缺 pyserial |
| `m1_frame_parser.py` | 至少 1 个合法帧 | 无帧或校验失败 | — |

## 已知坑（实际踩过）

1. **串口逐字节到达时的 magic 同步**：若找不到 `'ER'` 就把整个缓冲丢掉，会把单独到达的 `'E'`
   丢掉，导致永远同步不上。`m1_host_tool.py` 现在只丢到倒数第 1 个字节，保留半截 magic。
2. **ST-LINK VCP 偶发 `ClearCommError / device not recognized`**：工具会自动重开串口并重试当前帧一次。
3. **串口被占用**：Keil 调试会话/其他终端占用 COM5 时工具会打开失败；先关闭占用者。
4. **打开串口可能引起目标复位**（M0 已记录）：如果看到 boot_id 变化，先确认是不是串口打开造成的。
