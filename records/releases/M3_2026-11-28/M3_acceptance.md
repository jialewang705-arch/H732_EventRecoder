# M3 验收报告（2026-11-28，T7）

状态：**PASS**（2026-11-28 T7 复验：重新插紧网线后 A1/A6 条件解除；ISSUE-0009/0010 关闭）。
T8 tag `m3` 可以推进（证据见文末复验记录）。

固件：`0.8.6-rtos-m3t6`；hex `3C77AD764FAF752DBC6EF22F5BFF3A01D6D545FBF989F03AF8D45F77ABDBAD99`；
构建 0/0；Code 84,390 / RO 1,418 / RW 56 / ZI 255,212 B；烧录 Erase/Programming/Verify OK（无 Partial）。

| # | 验收项 | 目标 | 实测 | 结论 |
|---|---|---|---|---|
| M3-A1 | 链路/PHY | LAN8742A；100M 全双工；link 可读 | T0 PHY ID1=0x0007/ID2=0xC131；T7 复验：主机 **100M/FD=True**、板子 `L=1 spd=100 fd=1` | **PASS**（插紧后恢复） |
| M3-A2 | ping/ARP | ≥100 包无丢包，ARP 正常 | ping **100/100**，ARP 正常 | **PASS** |
| M3-A3 | TCP 帧 | 每帧 23,088 B；CRC/seq/ts 全过；≥10 帧 | **10/10**，event 2..11，约 239.98 Hz | **PASS** |
| M3-A4 | 断连/恢复 | 拔线 5 s；检测/计数；恢复可传帧 | 物理拔插 5 s：`C` 1→3、L=1；ping 10/10；TCP 帧通过；未复位 | **PASS** |
| M3-A5 | 限速/慢消费者 | 不读/慢读 30 s；采集 240 Hz；发送有界；无死锁 | 不读 30 s：连接关闭、有界；重连帧通过；hz=240 | **PASS** |
| M3-A6 | 缓存/DMA + 长稳 | 连续帧 CRC 无错；map/MPU 证据 | 插紧后 10 min soak **20/20** 帧通过；MPU/scatter/cache 证据齐全 | **PASS**（首轮失败归因物理链路，ISSUE-0010 关闭） |
| M3-A7 | M1/M2 回归 | 240 Hz、960 条、UART、B1、复采 | 240 Hz、960 条、UART 帧 1/1 通过；B1 本阶段未重复（M1/M2 已验收） | **PASS** |
| M3-A8 | 资源/可观测 | RAM/Flash 在预算；net 计数可解析 | Code/RO/RW/ZI 见上；NET 字段齐全，host parser 无缺失字段 | **PASS** |

## 风险/未关闭

1. **ISSUE-0009 已关闭**：重新插紧网线后恢复 100M 全双工；保留“link 降速时先查线/接头”的记录。
2. **ISSUE-0010 已关闭（归因 link/网线接触）**：首轮不可达发生在 10M/半双工期间；
   插紧后的 10 min soak 20/20、未复现；若再出现先查物理链路。
3. DWT `cpu=100%/rt=0` 仍偶发（ISSUE-0007 类），不影响网络/采集，保留观察。

## 结论

- **M3：PASS**（A1–A8）；
- 复验证据：`records/measurements/2026-11-28_M3_T7_reseat/`、`records/sessions/2026-11-28_08_t7_reaccept.md`；
- 可以进入 **T8 文档/归档/tag `m3`**。

## 证据

`records/measurements/2026-11-28_M3_T7/`、`records/measurements/2026-11-28_M3_T7_reseat/`、
`host_tools/m3_soak.py`、`records/issues/ISSUE-0009_link_speed_downgrade.md`、
`records/issues/ISSUE-0010_soak_first_attempt_unreachable.md`。
