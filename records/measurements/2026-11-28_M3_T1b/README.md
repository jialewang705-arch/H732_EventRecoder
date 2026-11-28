# M3-T1b 测量：USB-Ethernet link up + ping/ARP（2026-11-28）

## 网络环境

- 主机 USB 网卡：**ASIX USB to Gigabit Ethernet Family Adapter**（“以太网 2”）；
- 主机 IP：`192.168.1.10/24`，**无默认网关**（默认路由仍走 WLAN）；
- 板子：NUCLEO-H723ZG，固件 `0.8.4-rtos-m3t1b`，静态 IP `192.168.1.50/24`；
- 直连网线：USB 网卡 RJ45 ↔ NUCLEO RJ45。

## 结果

```
ping -n 20 192.168.1.50
Packets: Sent = 20, Received = 20, Lost = 0 (0% loss)
min/max/avg = 0/0/0 ms

arp -a:
192.168.1.50  02-00-00-00-00-00  dynamic
```

板子健康行（节选）：

```
NET init rc=0 ip=192.168.1.50 link=0
HEALTH ... net L=1 C=1 rc=0 ip=192.168.1.50 eth=64/0/0 irq=... rx=... tx=... rf=... tf=... | ...
```

- `L=1`：netif link up（link 回调触发）；
- `eth=64/0/0`：`HAL_ETH_STATE_STARTED` / ErrorCode=0 / DMAErrorCode=0；
- 采集仍 240 Hz、heap 稳定（M2 功能未坏）。

## 过程中发现并处理的问题

### 1. link up 但没有 ARP/ping（根因：ETH DMA 描述符/RX 池放错区域）

第一次进 T1b 时：

- 主机网卡 link 100M、板子 `net L=1`，但 `arp -a` 没有板子 MAC、ping 全部失败；
- 查 map 发现自动 scatter 把 `DMARxDscrTab` 放到 **DTCM 0x20000000**，
  `memp_memory_RX_POOL_base` 放到 **AXI 0x24006898**；
- ETH DMA 访问这些区域受限，表现为“link up 但收不到/回不了帧”。

临时处理（T1b 验证用，T5 会用 scatter 正式做）：

| 符号 | 原地址 | 现地址 |
|---|---|---|
| `DMARxDscrTab` | 0x20000000（DTCM） | **0x30000000（D2）** |
| `DMATxDscrTab` | 0x24000000（AXI） | **0x30000080（D2）** |
| `memp_memory_RX_POOL_base` | 0x24006898（AXI） | **0x30000100（D2）** |

改后 ping 20/20、ARP 正常。

**代价/遗留**：用 `.ARM.__at_0x...` 绝对段会在 hex 里生成 D2 段，Keil Flash 算法没有
D2 SRAM 算法 → `No Algorithm found for 0x3000...` + **Partial 编程/验证**。
当前固件能跑（HAL 初始化描述符/RX 池，D2 内容不依赖烧录初值），但**不满足可复现烧录**；
T5 必须用 **scatter 文件**把 D2 定义为执行区（UNINIT），并配 MPU non-cacheable，消掉 Partial。

### 2. 线程栈/heap 压力（ping 初期出现任务异常）

第一次 ping/ARP 后出现健康任务停止、PC 落到 idle/异常路径；把 lwIP/ETH 线程栈和 FreeRTOS heap
加大后恢复稳定：

- `TCPIP_THREAD_STACKSIZE 2048 → 4096`（lwipopts）；
- `INTERFACE_THREAD_STACK_SIZE 512 → 1024`（EthIf 线程 4×1024=4096 B）；
- `EthLink` 线程栈 `2048 → 4096`；
- `configTOTAL_HEAP_SIZE 32K → 40K`。

之后 ping 20/20、健康行持续。该问题与“ETH 缓冲区区域”叠加，T2/T5 还要继续观察栈高水位。

### 3. DWT `cpu` 指标再次出现 100%/rt=0（观察项）

网络起来后部分 HEALTH 行出现 `cpu=100% rt i=0 t=0`（ISSUE-0007 同类现象），
但网络/采集正常。暂记录为**观察项**，不阻塞 T1b；后续要查 DWT 计数是否在 ETH IRQ/调试器交互后停止。

## 构建/烧录

| 项目 | 结果 |
|---|---|
| 构建 | 0 error 0 warning |
| 尺寸 | Code 72,966 / RO 1,326 / RW 12,924 / ZI 242,192 B；Total RW 255,116 B |
| hex | SHA256 `7E72AA1F779B45C9816A5F71B56C3AC53B068D7FA25CB418F73DA9A534B1EE4D` |
| 烧录 | `Erase/Programming/Verify` 的 D2 区域为 **Partial**（绝对段遗留，T5 修） |

## 文件

| 文件 | 内容 |
|---|---|
| `ping_20.txt` | 20 包 ping 结果 |
| `ping_eth_diag2.txt` | 带 ETH 计数器/健康行的抓包（link、rx/tx 计数） |
| `link_after_d2rx.txt` | 描述符/RX 池移 D2 后启动与 link 状态 |
| `health_now.txt` | 网络起来后的健康行（含 DWT 100% 观察） |
| `map_eth.txt` | map：描述符/RX 池地址与 D2 绝对段 |
| `adapter.txt` / `ipconfig.txt` / `arp.txt` | 主机网卡/IP/ARP |

## 结论

- **M3-T1b：PASS（条件）**：link up、ARP、ping 20/20；
- 条件/遗留：T1b 用绝对地址临时把 ETH 缓冲放 D2，烧录 Partial；**T5 必须 scatter/MPU 正式化**；
- DWT `cpu` 指标异常再次出现，需与网络场景一起排查（不阻塞 T1b/T2）。
