# M3-T3 测量：网线拔插 / link down/up / 恢复（2026-11-28）

## 方法

- 基线：链路正常，健康行 `net L=1 C=1 srv=1 conn=0`（C=link 变化次数）；
- 用户**物理拔掉 USB 网卡 ↔ NUCLEO 的网线，约 3 s 后插回**；
- 板子不复位（boot_id 不变），抓健康行、ping、TCP。

## 结果

| 项目 | 拔插前 | 拔插后 |
|---|---|---|
| `net L` | 1 | **1** |
| `net C`（link 变化） | **1** | **3**（down + up 各一次） |
| `srv` | 1 | 1 |
| `conn` | 0 | 0（客户端已断开） |
| ping | 3/3 | **5/5** |
| TCP | — | **23,088 B 1 帧，CRC/seq/ts 全通过** |
| 采集 | 240 Hz | 240 Hz（boot/event 连续） |

健康行（拔插后）：

```
... net L=1 C=3 rc=0 ip=192.168.1.50 srv=1 conn=0 ...
... ring p=127429 ... hz=240 ... heap=10064 ...
```

TCP 主机报告：

```
tcp_bytes=23088 frames=1 errors=0
frame[0] ... boot=0x6502003F event=1 count=960 ... crc_ok=True seq_ok=True ts_mono=True
RESULT: PASS
```

## 结论

- **T3：PASS（条件）**：物理 link down/up 被检测（`C` 从 1→3）、链路恢复、
  服务器继续监听、ping/TCP 恢复；采集未中断；
- 边界：没有在 3 s 断线期间持续抓 `L=0` 的行（靠 `C` 增量 + 物理动作证明两次 link 变化）；
  也没有在“TCP 连接保持打开时拔线”的强断连场景（T2 已单独验证客户端 close 后重连）；
- DWT `cpu=100%/rt=0` 观察项仍偶发，不影响网络/采集。

## 文件

| 文件 | 内容 |
|---|---|
| `baseline_health.txt` | 拔插前健康行（C=1） |
| `after_replug_health.txt` | 拔插后健康行（C=3、L=1） |
| `ping_after_replug.txt` | 拔插后 ping 5/5 |
| `tcp_after_replug/` | 拔插后 TCP 帧与报告 |
| `adapter_after.txt` | 主机网卡状态 |
