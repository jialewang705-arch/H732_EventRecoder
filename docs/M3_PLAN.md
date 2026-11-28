# M3 计划：以太网与缓存一致性（草案 v1）

状态：**进行中（M3-T0 已完成，2026-11-26；T1 起待做）**。原起草日期：2026-11-25。
上游依据：`docs/MILESTONES.md` M3 闸门（板载 RJ45、lwIP、DMA 内存、断连与恢复；
“断网/限速可解释，保存 map/日志/抓包”）、`references/planning/project_specs.md`、
ADR-0011（依赖来源）、ADR-0010（FreeRTOS 集成）。
目标与实测分开；文中的任务/内存数字是候选，以 map 与实测为准。

## 实施进度

- [x] **M3-T0 依赖集成/PHY/最小 lwIP 编译**（2026-11-26）：lwIP 2.1.2 + BSP 注入工程；
      AC6 **0 error 0 warning**；ETH 初始化 `rc=0`、PHY addr=0、ID `0x0007_0xC131`（LAN8742A）、
      link=0（网线未接）；M2 回归 240 Hz/cpu 4% 正常；
      Code 36,982 / ZI 205,036 B；hex 107,061 B SHA256 `AE99B93B…4863`。
      证据 `records/build/2026-11-26_m3t0_evidence.md`、`records/sessions/2026-11-26_01_m3_t0.md`
- [x] **T1a lwIP 启动 + 静态 IP netif**（2026-11-26）：`tcpip_init` + netif（192.168.1.50/24）+
      `EthLink` 线程；`NET init rc=0 ip=192.168.1.50 link=0`（无网线）；M2 240 Hz 回归正常；
      Code 72,310 / ZI 246,644 B，hex 207,698 B SHA256 `90DC3535…5950`。
      证据 `records/build/2026-11-26_m3t1a_evidence.md`、`records/sessions/2026-11-26_02_m3_t1a.md`
- [x] **T1b link up + ping/ARP**（2026-11-28）：USB-Ethernet 直连，主机 `192.168.1.10/24`，
      板子 `192.168.1.50/24`；ping **20/20**、ARP 正常；`net L=1`、`eth=STARTED`；
      临时把 ETH 描述符/RX 池放 D2（绝对段），**烧录 Partial 待 T5 scatter/MPU 修**（ISSUE-0008）。
      证据 `records/measurements/2026-11-28_M3_T1b/`、`records/sessions/2026-11-28_01_m3_t1b.md`
- [x] **T2 TCP server + 帧传输**（2026-11-28）：netconn server 5000；export 有客户端时走 TCP
      （与 UART 互斥），UART 保留 fallback；`host_tools/m3_tcp_frame.py` 接收/校验；
      **10/10 帧** 23,088 B，CRC/seq/ts 全通过，`nok=10/nerr=0`，可重连；采集 240 Hz。
      遗留：烧录仍 Partial（T5 scatter）、网线拔插（T3）。
- [x] **T3 断连/恢复**（2026-11-28）：物理拔/插网线 3 s；`net C` 1→3、`L=1`，
      服务器继续监听；ping 5/5、TCP 23,088 B 帧通过、采集 240 Hz（板子未复位）。
      边界：未持续抓 `L=0` 行；TCP 保持连接时拔线未单独测（T2 已测客户端 close 重连）。
      证据 `records/measurements/2026-11-28_M3_T3/`、`records/sessions/2026-11-28_04_m3_t3.md`。
- [x] **T4 限速/慢消费者**（2026-11-28）：`LWIP_SO_SNDTIMEO=1` + `netconn_set_sendtimeout(2000)`；
      lwIP 要求 `netconn_write_partly` 分块（send_timeout 下 `netconn_write` 会 ERR_VAL）；
      主机不读 10 s + 5 触发：`exp done=5 ok=3 nerr=2`、`ntx=4/1/1`、`win drop=3`；
      采集 **240 Hz** 不中断；重连后帧 CRC/seq/ts 通过。
      证据 `records/measurements/2026-11-28_M3_T4/`、`records/sessions/2026-11-28_05_m3_t4.md`。
- [x] **T5 Cache/DMA（scatter + MPU + D-Cache）**（2026-11-28）：scatter 文件把 ETH 描述符/RX 池
      正式放 D2（UNINIT，hex 无 0x3000 加载段）；`umfTarg=0` 使 scatter 生效；
      MPU region1/2 non-cacheable；启用 I/D-Cache；烧录 **无 Partial**；
      ping 5/5、TCP **10/10** 帧 CRC/seq/ts 全通过、采集 240 Hz。
      关键坑：lwIP heap 的 MPU 区域 shareable 时 TCP 大帧失败，改 not shareable；
      D2 描述符布局需用 0x30000000/0x80/0x100；startup 栈/堆留 AXI。
      证据 `records/measurements/2026-11-28_M3_T5/`、`records/sessions/2026-11-28_03_m3_t5.md`。
- [x] **T6 健康监测扩展**（2026-11-28）：HEALTH 后新增 `NET` 行（link/speed/duplex、IP、srv/conn、
      conn total/closed/accept err、ntx ok/err/timeout、txb/rxb、drop、ETH irq/rf/rdrop/tf/te）；
      `host_tools/m3_health_parse.py` → CSV/JSON；空载/TCP 后字段齐全，采集 240 Hz。
      证据 `records/measurements/2026-11-28_M3_T6/`、`records/sessions/2026-11-28_06_m3_t6.md`。
- [x] **T7 验收/回归**（2026-11-28，**PASS**，T7 复验后关闭 A1/A6 条件）：A2 ping 100/100、
      A3 TCP 10/10、A4 拔插 5 s（C 1→3）、A5 慢消费者 30 s、A6 插紧后 10 min soak **20/20**、
      A7 UART/240 Hz/960 条、A8 资源/map；A1 插紧后 **100M/FD**。
      验收报告 `records/acceptance/2026-11-28_M3_acceptance.md`；
      测量 `records/measurements/2026-11-28_M3_T7/`、`2026-11-28_M3_T7_reseat/`；
      会话 `2026-11-28_07_m3_t7.md`、`2026-11-28_08_t7_reaccept.md`；
      ISSUE-0009/0010 关闭。**可进入 T8**。
- [x] **T8 文档/tag `m3`**（2026-11-28）：归档 `records/releases/M3_2026-11-28/`
      （hex/map/验收/build/flash/SHA256SUMS），annotated tag `m3` 指向本 T8 归档提交；
      详见 `records/sessions/2026-11-28_09_m3_t8.md`。

## 1. 目标与完成定义（M3 DoD）

1. **lwIP 在 FreeRTOS 上跑通**：NUCLEO-H723ZG 板载 LAN8742A（RMII）link up，能 ping/ARP；
2. **TCP 传输事件帧**：复用 M1/M2 的 23,088 B 帧协议，主机经 TCP 接收并用
   `m1_frame_parser.py` 校验 CRC/seq/ts；UART 保留为调试/回退路径；
3. **断连/恢复可解释**：拔/插网线、TCP 断开能被检测，有计数与日志；恢复后重新服务；
4. **限速/慢消费者隔离**：主机慢读/限速时，采集 240 Hz 不被打断；发送超时/丢弃有界且可计数；
5. **DMA/缓存正确性**：ETH DMA 描述符/缓冲位置与 MPU/Cache 属性明确；高负载下帧 CRC 无误；
6. **M1/M2 回归**：240 Hz、960 条窗口、帧 CRC、B1 触发、长稳关键项仍通过；
7. 证据：map、串口日志、网络抓包/主机日志、验收报告。

## 2. 范围 / 非范围

**做**：lwIP 2.1.2（ST）+ BSP LAN8742A；FreeRTOS sys_arch 适配；TCP server 传输事件帧；
link 状态/断连恢复；速率限制/超时；MPU/Cache/DMA 审计；M3 验收与回归。

**不做**：HTTP/Web 服务器、MQTT、IPv6、PPP、WiFi；双 IMU/传感器（M4）；OTA；
不重构 M2 的采集/窗口逻辑（只加网络输出路径）。

## 3. 依赖与关键前置（已补齐）

- `records/environment/2026-11-25_lwip_bsp_manifest.txt`：
  lwIP **2.1.2**（370 文件）、BSP（Nucleo 15 / LAN8742 15 / Common 16）、Utilities/CPU 7、
  NUCLEO-H723ZG LwIP 示例 92 + Templates 24；合计 **539 文件 / 7,524,111 B**，
  manifest SHA256 `8B3FC371…50D8`；来源/子模块 commit 见 ADR-0011。
- 参考工程：**`Projects/NUCLEO-H723ZG/Applications/LwIP/LwIP_HTTP_Server_Netconn_RTOS`**
  （NO_SYS=0 + FreeRTOS + netconn + LAN8742A）；**不要用**裸机 `LwIP_TCP_Echo_Server`（NO_SYS=1）。
- RTOS 适配：ST `system/OS/sys_arch.c` + FreeRTOS 包内 **CMSIS-RTOS V2 wrapper**
  （`Source/CMSIS_RTOS_V2/cmsis_os2.c/.h`；T0 已验证编译/链接）；应用任务继续用 FreeRTOS 原生 API。
  为兼容 wrapper：`configMAX_PRIORITIES=56`、`INCLUDE_xSemaphoreGetMutexHolder=1`、
  `USE_CUSTOM_SYSTICK_HANDLER_IMPLEMENTATION=1`（SysTick 仍由 FreeRTOS port 提供）。
- 硬件/主机条件：NUCLEO-H723ZG 板载 RJ45；需要网线 + 电脑网口（或 USB 网卡）。
  **开始 T0 前需用户确认电脑有可用有线网口/网卡**，否则 M3 无法验收。

## 4. 网络/硬件事实（T0 逐项核对）

- PHY：LAN8742A（RMII）；STM32 引脚（参考 ST 例子）：
  PA1 REF_CLK、PA2 MDIO、PC1 MDC、PA7 CRS_DV、PC4 RXD0、PC5 RXD1、PG2 RXER、
  PG11 TX_EN、PG13 TXD0、PB13 TXD1；PHY 地址/复位脚以原理图与 BSP 为准（T0 读回确认）。
- 速率：100 Mbps 全双工（LAN8742A 自协商）；线序/直连或交换机 T0 确认。
- 默认网络参数（待确认）：设备静态 IP `192.168.1.50/24`，主机 `192.168.1.10/24`，
  无网关/或 `192.168.1.1`；也可用 DHCP（需路由器）。首选静态，便于直连与可重复测试。
- TCP 端口：默认 **5000**（可改），设备为 server，主机连接后接收帧流。

## 5. 架构与任务设计（候选）

```text
M2 现有：acq(6) / cmd(5) / win(4) / export(3) / health(1)
M3 新增：net_task(2)（lwIP netconn server + 发送），lwIP tcpip_thread（ST sys_arch 创建）
export 的帧输出：可选择“UART 模式”或“TCP 模式”（默认按链路/配置二选一，不同时发，避免双倍时延）
```

- `net_task`：栈 1024 words、优先级 2；启动 lwIP（`tcpip_init`）→ 创建 netconn TCP server →
  accept → 逐帧 `netconn_write`（23,088 B）→ 处理断开/重连；维护 `g_net_*` 计数与状态。
- **传输选择**：默认 UART（保持 M1/M2 验收路径）；当网线 link up 且主机连接时切 TCP；
  两种模式互斥，避免同一帧发两遍导致导出时延翻倍（是否要“同时双发”作为可选项，见 §12）。
- **零拷贝**：export 任务组好 `s_frame` 后，把 `{ptr,len}` 交给 `q_net_frame`（深度 2）并等待
  `g_net_done` 信号量（超时 3 s）；net_task 发送完成归还 credit。这样不额外占 23 KB，
  但 TCP 慢时 export 会等待——需保证不阻塞采集（export 优先级低，acq 可抢占；超时丢帧计数）。
- **断连检测**：PHY link callback + netconn 错误；断线时关闭连接、清计数、重新 listen；
  health 行加 `net link/ip/conn/tx/rx/drop/err`。
- **限速/慢消费者**：主机不读 → `netconn_write` 超时/错误 → 丢帧计数；采集继续 240 Hz；
  用 `TCP_SND_BUF`/`TCP_WND` 限流，避免无界内存。
- **缓存/DMA**：ETH 描述符/RX 池放 **D2 SRAM1（0x30000000）**，MPU 配 **non-cacheable/Device**；
  TX 帧缓冲来自 AXI SRAM（cacheable）时需在发送前 clean D-Cache，或复制到 non-cacheable 区；
  T0 先审 our MPU/Cache（当前工程未启用 D-Cache？以 map/代码为准），再决定“non-cacheable 区 + 不做维护”
  或“cacheable + 维护”策略，写 ADR。
- **时钟**：先保持当前 HSI PLL 192 MHz，验证 RMII/ETH 是否正常；
  若失败再评估切到 ST 例子的 HSE BYPASS 8 MHz → 520 MHz SYSCLK / 260 MHz HCLK；
  切换会改变 M2 时序，必须重跑 M1/M2 回归，不允许默默改。

## 6. 内存/资源预算（候选）

| 项 | 估算 | 说明 |
|---|---|---|
| M2 现有 ZI | 203,624 B | 环/双窗口/heap/栈 |
| lwIP 代码/常量 | ~30–40 KB Flash | 以 map 为准 |
| lwIP pools/pbuf | 16–32 KB | `MEM_SIZE`/`PBUF_POOL` 可调 |
| lwIP tcpip 线程栈 + net_task 栈 | 4–6 KB | ST 例子 TCPIP_THREAD_STACKSIZE 1024 words |
| ETH DMA 描述符 + RX 池 | ~14 KB | 放 D2 SRAM1（0x30000000），不占 AXI |
| **AXI 预计** | **约 240–250 KB / 327,680 B** | 余量 ~75–85 KB，T0 用 map 复核 |

## 7. Keil 工程集成（T0 工作）

- 新增源码组：`LwIP/Api`、`LwIP/Core`、`LwIP/Netif`、`LwIP/System`、`LwIP/Arch`、
  `CMSIS_RTOS`（cmsis_os.c）、`BSP/Nucleo`、`BSP/LAN8742`、`App_Net`（ethernetif.c、lwipopts.h、net_task.c）。
- include：`Middlewares/Third_Party/LwIP/src/include`、`.../system`、BSP、CMSIS_RTOS、
  `Projects/.../LwIP/.../Inc` 的参考头（只复制需要的，不整目录塞）。
- `stm32h7xx_hal_conf.h` 打开 `HAL_ETH_MODULE_ENABLED`；ETH IRQ 优先级必须
  ≥ `configMAX_SYSCALL_INTERRUPT_PRIORITY`(5)（lwIP 在中断里调 FromISR）。
- linker/MPU：`.RxDescripSection/.TxDescripSection/.Rx_PoolSection` 放 D2 SRAM1；
  MDK 用 `#pragma location` 或 scatter；`build_firmware.cmd`/`sync_keil_sources.ps1` 纳入新组。

## 8. 任务分解（建议顺序）

| ID | 任务 | 产出 | 验证 | 预估 |
|---|---|---|---|---|
| M3-T0 | 依赖集成/时钟/PHY/最小 lwIP：编译链接、ETH 初始化、PHY 读 ID、MPU/Cache 审计 | lwIP 构建通过、PHY ID 正确 | 0/0；串口打印 PHY ID/link；map | 6 h |
| M3-T1 | FreeRTOS sys_arch + tcpip_thread + netif 跑通；ping/ARP | netif up、ping 通 | 主机 ping；`netif` 状态 | 4 h |
| M3-T2 | TCP server（netconn）+ 帧传输：export→net_task→主机 parser | TCP 收帧、CRC/seq/ts 通过 | `m1_frame_parser.py` | 5 h |
| M3-T3 | 断连/恢复：拔插网线、TCP 断开、重新 listen | 计数/日志/恢复 | 拔插 + 重连测试 | 4 h |
| M3-T4 | 限速/慢消费者：主机慢读/不读、发送超时、丢帧计数 | 采集不中断、有界 | 脚本化测试 | 3 h |
| M3-T5 | 缓存/DMA 正确性：D2 SRAM 属性、TX cache 维护/一致性、压力测试 | 帧 CRC 无误、map 说明 | 长稳 + 抓包 | 4 h |
| M3-T6 | 健康监测扩展：net link/ip/conn/tx/rx/drop/err；日志 | health 行 | 串口/主机解析 | 2 h |
| M3-T7 | M3 验收 + M1/M2 回归：ping/TCP/断连/限速/240 Hz/960 条/B1 | 验收报告/抓包 | §9 表 | 4 h |
| M3-T8 | 文档/归档/tag `m3` | 记录 | 可复现 | 2 h |
| **合计** | | | | **约 34 h ≈ 2.5 周（15 h/周）** |

## 9. 验收标准（目标，实测另填）

| # | 测试 | 方法 | 合格条件 |
|---|---|---|---|
| M3-A1 | 链路/PHY | PHY ID、link up/down、速率/双工 | LAN8742A 识别、100M 全双工、link 状态可读 |
| M3-A2 | 网络基础 | 主机 ping、ARP | 连续 ping 无丢包（≥100 包），ARP 正常 |
| M3-A3 | TCP 帧传输 | 触发 `'T'`/B1，主机接收并解析 | 每帧 23,088 B，CRC/seq/ts 全通过；≥10 帧 |
| M3-A4 | 断连/恢复 | 拔网线 5 s、TCP 断开、重插 | 检测到断开、计数/日志；恢复后可再传帧 |
| M3-A5 | 限速/慢消费者 | 主机不读/限速读取 30 s | 采集 240 Hz 不中断；发送超时/丢帧计数有界；无死锁 |
| M3-A6 | 缓存/DMA | 高负载连续帧 + 长稳 | 帧 CRC 零错误；D2 SRAM 区域与 MPU 属性有 map/代码证据 |
| M3-A7 | M1/M2 回归 | 240 Hz 长稳、960 条窗口、UART 帧、B1、复位 | 关键项全过 |
| M3-A8 | 资源/可观测 | map + health | RAM/Flash 在预算内；net 计数完整可解析 |

## 10. 时间安排（15 h/周）

- 第 1 周：T0–T2（依赖/PHY/ping/TCP 帧）；
- 第 2 周：T3–T5（断连/限速/cache）；
- 第 3 周前段：T6–T8（健康/验收/归档）。

## 11. 风险与对策

| 风险 | 影响 | 对策 |
|---|---|---|
| 电脑只有 WiFi（无有线网口） | 无法直连/验收 | 见 §13：USB-Ethernet 有线网卡（推荐直连）或“板子接路由器 LAN + 电脑 WiFi 同网段”；T0 可先离线做编译/PHY/MPU 审计 |
| HSI 192 MHz 下 ETH 不工作 | T0 阻塞 | 先查 RMII/PHY/时钟；必要时切 HSE BYPASS 520/260，并重跑 M1/M2 回归 |
| lwIP sys_arch/CMSIS-RTOS V1 与 FreeRTOS V10.3.1 不兼容 | 编译/运行失败 | T0 最小例子验证；失败则写原生 sys_arch（记录 ADR） |
| D-Cache/DMA 一致性 | 帧损坏、难定位 | 描述符/RX 池 non-cacheable；TX 前 clean 或复制；压测 CRC |
| lwIP 内存/队列不足 | 连接/发送失败 | 预算 + map；调 MEM_SIZE/PBUF；有界丢弃 |
| 网络环境不可控（防火墙/网段） | 验收失败 | 直连静态 IP；关闭主机防火墙对应规则；记录配置 |
| GitHub 网络不稳（已遇到 git fetch 被重置） | 依赖获取慢 | 已有 manifest/包；后续版本用 jsDelivr/raw/codeload 固定 commit |

## 12. 需要你确认的默认选择（确认后开始 M3-T0）

1. **传输模式**：默认 UART（保回归），TCP 作为网络模式二选一；不做同时双发（可选后续加）；
2. **TCP 参数**：设备 server、端口 **5000**、静态 IP `192.168.1.50/24`（主机 `192.168.1.10`）；
3. **lwIP API**：**netconn**（推荐，RTOS 友好），不用 raw API；
4. **sys_arch**：ST `sys_arch.c` + **CMSIS-RTOS V2 wrapper**（推荐；T0 已编译验证，不重写移植层）；
5. **时钟**：先保持 HSI 192 MHz；ETH 不通再评估 HSE BYPASS 520/260（切换必须回归）；
6. **Cache/MPU**：ETH 描述符/RX 池放 **D2 SRAM1** 并配 non-cacheable；TX 按需维护；
7. **网络条件**：电脑需要有可用有线网口/USB 网卡与网线（**这是 M3 验收前提**）；当前主机只有
   Intel Wi-Fi 6 AX201（无有线网口），可选方案见 §13。

## 13. 网络连接方案（当前主机只有 WiFi，待选）

当前主机实测：只有 `Intel(R) Wi-Fi 6 AX201`（WLAN，10.22.98.24）+ VMware 虚拟网卡；
**没有物理有线以太网口**。NUCLEO-H723ZG 只有 RJ45 有线以太网，**USB 无线网卡无法直接与它通信**。
可选方案（按推荐排序）：

| 方案 | 做法 | 优点 | 限制 |
|---|---|---|---|
| **A. USB 转 Ethernet 有线网卡（推荐）** | 买/借 USB3.0 千兆网卡；板子与 PC 网卡直连（或经交换机）；PC 网卡静态 IP `192.168.1.10/24`，板子 `192.168.1.50/24` | 直连、无路由器依赖；可在该网卡上 Wireshark 抓包；可复现 | 需要额外硬件（几十元）；直连时 PC 该网卡不能上网（不影响 WLAN 上网） |
| **B. 路由器/交换机 + PC WiFi** | 板子 RJ45 接路由器 LAN 口；PC 用 WiFi 连同一路由器；板子 DHCP 或静态 IP（同网段）；PC 通过局域网访问板子 | 不需要额外买网卡（有路由器即可）；能上网 | 依赖路由器允许客户端互访（多数默认允许）；需查板子 IP；抓包只能在 PC 的 WiFi 侧（受无线环境影响） |
| **C. 另一台带网口的设备** | 借用笔记本/旧路由器/树莓派等；板子与它直连或同交换机；PC WiFi 访问该设备/转发 | 无需买网卡 | 需要额外设备与配置；转发/桥接复杂 |
| D. 仅 USB 无线网卡 | — | — | **不可行**：NUCLEO 无 WiFi，USB 无线网卡不能替代 RJ45 链路 |

**建议**：优先 A（最稳、可抓包、可复现）；若家里有路由器则 B 也可行。
采购需求与给购物 AI 的提示词：`records/environment/2026-11-26_usb_ethernet_purchase.md`
（USB-A 3.0、RJ45、10/100/1000M、RTL8153 或 AX88179A、Win11 免驱、Auto MDI-X、40–100 元）。
**与校园网/WiFi 的关系**：不需要另买 USB 无线网卡；校园 WiFi 保留上网，USB-Ethernet 设
`192.168.1.10/24` 且**不设网关**，板子 `192.168.1.50/24`；直连链路与校园网隔离，互不影响。
不建议用“校园 WiFi + 路由器”模式（802.1X/客户端隔离可能挡访问）；防火墙把该网卡设为“专用网络”。
**M3-T0 可以先开始**（依赖集成、编译链接、PHY ID 读取、MPU/Cache 审计不需要网线）；
ping/TCP/断连/限速等验收必须等 A/B/C 任一有线路径就绪。

如无异议，回复“按默认开始 M3”，我从 **M3-T0** 开始（先只做依赖集成 + PHY/最小 lwIP + MPU/Cache 审计，
不一次性改传输路径），每完成一个可验收小步停下给你看证据。
