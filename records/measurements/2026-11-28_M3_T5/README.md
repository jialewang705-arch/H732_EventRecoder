# M3-T5 测量：scatter + MPU + D-Cache，消除 Partial 烧录（2026-11-28）

## 目标

- 用 **scatter 文件**把 ETH DMA 描述符/RX 池正式放到 **D2 SRAM**（不再用绝对地址；
  不再出现 `No Algorithm found`/Partial 烧录）；
- 配 **MPU non-cacheable**，启用 **I/D-Cache**，验证 ping/TCP 帧不坏；
- 保持 M2 采集 240 Hz。

## 实现

### Scatter 文件（`MDK-ARM/h723_event_recorder.sct`）

```text
Flash  ER_IROM1 0x08000000      : 向量表 + code/RO
D2     ETH_RX_DESC 0x30000000  : 96 B   RX 描述符
D2     ETH_TX_DESC 0x30000080  : 96 B   TX 描述符
D2     ETH_RX_POOL 0x30000100  : ~12.7 KB  lwIP RX 池
DTCM   RW_IRAM1 0x20000000     : s_frame 23,088 B
AXI    RW_IRAM2 0x24000000     : startup STACK/HEAP + ring/window/ucHeap/net
```

- ETH 段改名为 `.bss.RxDescripSection/.bss.TxDescripSection/.bss.Rx_PoolSection`（ZI，不是加载数据）；
- `ETH_*` 区域标 **UNINIT**，hex 没有 0x3000... 加载段；
- Keil 工程：`<ScatterFile>.\h723_event_recorder.sct</ScatterFile>`，**`<umfTarg>0</umfTarg>`**
  （否则 Keil 仍用 Target Dialog 的自动布局，scatter 不生效——这是调试中踩到的点）。

### MPU（`main.c MPU_Config()`）

| 区域 | 地址/大小 | 属性 |
|---|---|---|
| region1 | `0x30000000` / **16 KB** | Normal non-cacheable、**shareable**（描述符 + RX 池） |
| region2 | `0x30004000` / **16 KB** | Normal non-cacheable、**not shareable**（lwIP heap/TX） |

- **region2 设为 shareable 时 TCP 23 KB 帧发送失败**（约 13 KB 处截断/超时）；
  改为 **not shareable** 后 10/10 通过；具体机制尚未完全定位，先作为“实测配置要求”记录；
- 启用 `SCB_EnableICache()` / `SCB_EnableDCache()`；
- DTCM（`s_frame`）不参与 Cache；ETH D2 区 non-cacheable，DMA 一致性由属性保证。

### 调试中发现的两个布局约束（经验）

1. **startup STACK/HEAP 放 DTCM 时健康/串口会停**（尝试过 `*startup...` 放 RW_IRAM1）；
   移到 AXI 后稳定。结论：保持 startup 栈/堆在 AXI，DTCM 只放 `s_frame`；
2. **D2 里 ETH 描述符/RX 池的地址要按 T1b 可用组合**（`0x30000000/0x30000080/0x30000100`）；
   把 TX 描述符排到 RX 池之后（`0x30003200`）时 ping/TCP 失败，按原地址布局恢复。
   说明 ETH DMA 对描述符/RX 池布局敏感，T5 固定用这组地址。

## 结果

| 项目 | 结果 |
|---|---|
| 构建 | 0 error 0 warning |
| 尺寸 | Code 83,174 / RO 1,354 / RW 56 / ZI 255,124 B |
| hex SHA256 | `3FC60E4E1096F995314D9A08A78FD38DF30EA14F51316D0115B65CFA2B56ED21` |
| 烧录 | **Erase Done / Programming Done / Verify OK**（无 Partial、无 No Algorithm） |
| map | 描述符 `0x30000000/0x30000080`、RX 池 `0x30000100`；RW_IRAM1 0x5A30；RW_IRAM2 0x35858 |
| ping | **5/5** |
| TCP | **10/10 帧** 23,088 B，CRC/seq/ts 全通过，`nok=13/nerr=0` |
| 采集 | 240 Hz；heap 10,064 B（min 9,864） |
| Cache | I/D-Cache 已启用；D2 ETH 区 non-cacheable |

## 文件

| 文件 | 内容 |
|---|---|
| `cache_run1..cache_run10/` | T5 终态（scatter+MPU+cache）的 TCP 帧/报告 |
| `health_cache_10.txt` | 10 帧后的健康行 |
| `ping_t5.txt` | T5 后 ping |
| `map_t5.txt` | scatter/map 摘录（D2 地址、区域大小） |
| `run1..run10/` | 中间（MPU off）对比数据，保留作过程证据 |

## 结论

- **M3-T5：PASS（条件）**：scatter 正式化、烧录干净、MPU non-cacheable、Cache 开启、
  ping + TCP 10/10 + 采集 240 Hz；
- 条件/遗留：MPU shareable 对 lwIP heap 的 TCP 发送影响只做了配置层验证，机制待查；
  D2 描述符布局是实测可用组合，T7 长稳再压测；T3 还要做网线拔插。
