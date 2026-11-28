# M3-T6 测量：健康行 NET 扩展 + 主机解析（2026-11-28）

## 目标

- HEALTH 主行之外的网络健康信息：link/speed/duplex、IP、server/client、连接计数、
  TX/RX 字节、drop/error、ETH 计数器；
- 主机脚本解析成 CSV/JSON；
- 不影响 240 Hz。

## 实现

### 固件

`task_health.c` 每秒输出两行：

```
HEALTH t=...（原有主行，保持兼容）
NET t=... L=1 spd=100 fd=1 C=1 ip=192.168.1.50 srv=1 conn=0 acc=0 cls=0 aerr=0
    ntx=0/0/0 nerr=0 tdrop=0 txb=0 rxb=0 eth=64/0/0 irq=4 rf=3 rdrop=0
    tf=1 te=0 in=3 ee=0 hz=240 heap=10064
```

新增字段来源：

| 字段 | 含义 |
|---|---|
| `spd` / `fd` | PHY link 速度（10/100 Mbps）/ 全双工 |
| `C` | link down/up 次数 |
| `acc` / `cls` / `aerr` | TCP 连接总数 / 关闭数 / accept 错误 |
| `ntx = ok/err/timeout` | 网络发送成功/失败/超时 |
| `nerr` | export 网络失败计数 |
| `tdrop` | 发送队列满/发送丢弃 |
| `txb` / `rxb` | TCP 发送/接收字节 |
| `eth` | ETH gState/ErrorCode/DMAErrorCode |
| `rf` / `rdrop` / `tf` / `te` | ETH RX 帧/RX 分配丢弃/TX 帧/TX 错误 |
| `irq` / `in` / `ee` | ETH IRQ / input 调用 / error callback |
| `hz` / `heap` | 采集率 / FreeRTOS 剩余 heap |

`ethernetif.c` 增加 link status/speed/duplex、RX 分配丢弃计数；
`net_task.c` 增加连接/字节/发送丢弃计数。

### 主机

`host_tools/m3_health_parse.py`：解析 HEALTH/NET 行，输出 CSV/JSON，检查必需字段。

## 结果

- 4 s 空载抓包：`records=8 health=4 net=4`，`missing_fields: none`；
  `NET ... L=1 spd=100 fd=1 C=1 srv=1 conn=0 hz=240`；
- 发一帧 TCP 后：`acc=1 cls=1 ntx=1/0/0 nerr=0 txb=23088`，`hz=240`；
- 原有 HEALTH 行长度 537 B 不变；NET 行独立，避免超过 640 B；
- 构建 0/0：Code 84,390 / RO 1,418 / RW 56 / ZI 255,212 B；
- hex SHA256 `3C77AD764FAF752DBC6EF22F5BFF3A01D6D545FBF989F03AF8D45F77ABDBAD99`；
- 烧录 Erase/Programming/Verify OK（无 Partial）。

## 文件

| 文件 | 内容 |
|---|---|
| `t6_health.txt` | 空载 HEALTH/NET 原始串口抓包 |
| `health.csv` / `health.json` | 解析结果（空载） |
| `t6_health_after_tcp.txt` | 发一帧后的抓包 |
| `health_after.csv` / `health_after.json` | 解析结果（TCP 后） |
| `tcp_after/` | TCP 帧与报告 |

## 结论

- **T6：PASS**：网络健康字段齐全、主机可解析、health 仍是 1 Hz、采集 240 Hz；
- 遗留：更细的 lwIP 协议栈统计（memp/TCP stats）暂未打开；DWT 指标观察项仍在。
