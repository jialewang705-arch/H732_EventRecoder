---
id: KB-S1-001
stage: S1
tags: [MCU, H723, clock, startup, memory, build, project-overview]
status: draft
evidence: [records/build/firmware_build.log, MDK-ARM map, boot log, h723_event_recorder.ioc]
---

# S1：项目全景 + H723 启动/时钟/内存/构建链

> 学习方式：先顺着读一遍，**合上文档**回答最后的自测题；答不出的地方标记，再回来看。
> 本阶段目标不是背寄存器，而是建立“芯片—时钟—内存—启动—构建—数据流”的整体地图。

## 0. 本阶段结束后你应该能

1. 用 2 分钟讲清项目做什么、数据怎么流、每个关键数字怎么来的；
2. 画出 H723 的启动顺序，并解释 `__main`、HAL_Init、SystemClock_Config、FreeRTOS 的位置；
3. 解释 192 MHz / 96 MHz / 48 MHz / 96 MHz 分别是什么时钟，为什么 DWT 是 192 MHz；
4. 看懂 map：Code/RO/RW/ZI、DTCM/AXI、栈/堆、`s_frame`/`s_ring_storage`/`ucHeap` 在哪；
5. 解释 CubeMX 生成代码和自写代码如何共存、构建脚本为什么存在；
6. 回答 8 道自测题（不看资料）。

## 1. 项目到底是什么

一句话：**一个 240 Hz 采样的“事件记录终端”**——持续采样，发现触发后把触发前 2 s + 触发后 2 s
的数据打包成二进制帧，通过串口（M3 起加以太网/TCP）送给主机，主机校验并保存。

当前数据源是**合成数据**（没有真实 IMU/传感器扩展板），帧 flags 里明确标了 `synthetic`；
不能在简历/报告里写“真实传感器验证”。M4 才计划接真实传感器。

<所以这个项目的理由可不可以是我用linux工控机控制电机的时候都会有日志，所以查问题很方便，所以为了32端的控制也能很好的保留现场方便查询问题，所以设计出了这版程序设计呢？>

**答：可以这样类比，但要补上“MCU 的限制”才是完整答案。**

- 工控机/PLC 上写日志很直接：RAM/磁盘大、有文件系统、有操作系统，日志可以先缓存再落盘；
- MCU 端没有磁盘、RAM 只有几百 KB，而且控制/采样是实时的，不能因为“写日志”把 240 Hz 采样卡住；
- 所以这版设计的核心不是“打印日志”，而是：**用有限 RAM 保留触发前的现场**（环形缓存），
  触发后截取“前 2 s + 后 2 s”，打包成可校验的二进制帧，再通过串口/以太网送到主机归档。
- 更准确的一句话：**借鉴工控机“保留现场”的日志思路，在 MCU 上做实时、有限内存、可校验的事件记录终端。**
- 简历/面试表述可以说：面向电机控制/边缘设备的现场问题定位，设计事件触发式记录：环形缓存保留历史、
  触发窗口、CRC 帧、非阻塞导出；当前数据源为合成信号（M4 再接真实传感器），不要写成“已实测真实电机”。


### 1.1 里程碑

| 里程碑 | 做了什么 | 状态 |
|---|---|---|
| M0 | CubeMX + Keil + AC6 最小工程、时钟、串口 | 完成（tag `m0`） |
| M1 | 240 Hz 合成源、96 KiB 环、960 条窗口、23,088 B 帧 + CRC、主机工具 | 完成（tag `m1`） |
| M2 | FreeRTOS 5 任务、双缓冲窗口、UART 非阻塞导出、健康监测、验收/归档 | 完成（tag `m2`） |
| M3 | 板载 RJ45 + lwIP + TCP 帧传输 + 断连恢复 + Cache/DMA | 进行中（T0/T1a 完成，T1b 等网卡） |

<环形缓冲区是一种数据结构吗？还是MCU里专门就设计了这个东西来存储数据？还是我们在MCU的存储空间中构造了例如链表一样的数据结构呢？>
<什么是双缓冲区窗口，是缓冲区前再加一个缓冲区吗？>
<lwIP是什么呢？是否和RTOS一样都是别人以及封装写好的函数库呢，我们可以直接调用，是否需要搞清楚其中的原理呢？>
<TCP和UDP有什么区别？为什么我们选择TCP呢？Cache是什么？我记得之前程序需要给lwip地址偏移是否和Cache有关？>

**答（环形缓冲区）：它是“数据结构”，不是 MCU 专门硬件。**
本质就是一块**固定大小的数组 + 读/写索引（或头尾指针）**，放在 SRAM 里；写满后新数据覆盖最旧数据。
本项目的 `s_ring_storage` 就是 98,304 B 的数组（4096×24 B），不是链表、不 malloc。
- 和链表的区别：环形缓存是连续内存 + 索引，读写 O(1)、无碎片、对 Cache 友好；缺点是容量固定。
- 硬件也有“循环模式”（如 DMA circular），但那是外设搬运数据的机制；我们是**软件环形缓存**。
- 为什么用它：采样一直在写，触发时还要能回看“触发前 2 s”，固定数组+覆盖最旧最合适。

**答（双缓冲窗口）：不是“前面再加一个”，而是两个槽位轮流用（ping-pong）。**
窗口数据 960×24 = 23,040 B，双缓冲就是 2×23,040 = 46,080 B（`s_storage`）。
- 没有双缓冲时：window 写窗口 → export 要花 ~2 s 发 UART → 这 2 s 内 window 不能写下一窗，容易丢触发；
- 有双缓冲时：window 写 A 槽，写满后把 A 交给 export；export 发 A 的同时，window 可以写 B 槽；
  export 发完归还 A 的“空闲令牌”，window 再用 A。项目里用 **2 个 free slot 令牌** + export 队列管理。
- 一句话：双缓冲是**用空间换时间**，把“生产窗口”和“发送窗口”解耦。

**答（lwIP）：是别人写好的 TCP/IP 协议栈库，和 FreeRTOS 一样是“可复用的中间件”，不是硬件。**
- FreeRTOS 提供任务/队列/信号量；lwIP 提供 ARP/IP/ICMP/UDP/TCP/DHCP 等协议；
- 我们通过 netconn/socket/raw API 调用它，ST 还提供 `ethernetif.c` 把 lwIP 接到 ETH DMA；
- 需要搞清的是**架构和使用边界**：netif、pbuf、tcpip 线程、netconn、内存池、DMA/Cache，
  以及“哪个线程能调哪个 API”；不需要一上来读透 TCP 拥塞控制每一行。
- 面试可答：lwIP 是轻量 TCP/IP 协议栈，NO_SYS=0 时配 RTOS 跑 tcpip 线程，应用用 netconn；
  我们负责 netif/PHY/DMA 适配和内存/缓存配置。

**答（TCP/UDP、Cache、地址偏移）：**
- **TCP**：面向连接、按序、重传、流量控制；适合“23 KB 帧必须完整到达 PC”的场景，所以 M3 选 TCP；
- **UDP**：无连接、不保证顺序/到达，开销小、延迟低；如果只追求实时、允许丢帧可用 UDP；
- **Cache**：CPU 与 SRAM 之间的高速缓冲。开了 D-Cache 后，CPU 可能读到 DMA 写之前的旧数据，
  或 DMA 读到还在 Cache 里没写回的数据 → 需要 non-cacheable 区或 clean/invalidate；
- **给 lwIP 的地址偏移**（如 `LWIP_RAM_HEAP_POINTER=0x30004000`）：首先是**内存放置**（把 lwIP 堆放到
  D2 SRAM，避开 ETH 描述符），不是“Cache 的地址偏移”；但放置区域是否 cacheable 由 MPU/SCB 决定，
  所以两者相关。当前 D-Cache 关闭，T5 再正式处理 non-cacheable/MPU。


### 1.2 数据流（先记这张图）

```text
TIM6 (240 Hz 中断)
   │  只做 timestamp 入队 + 任务通知
   ▼
acq 任务 (prio 6)：从 sample_ts 队列取时间戳 → 生成 24 B 样本 → 写入环形缓存
   │
   ▼
环形缓存 ring：4096 条 × 24 B = 98,304 B（≈96 KiB，17.07 s 历史）
   │
   ├── 触发源：UART 'T'（cmd 任务）或 B1 按键（EXTI→cmd）
   ▼
window 任务 (prio 4)：从环里取 480 条 pre + 等 480 条 post = 960 条（4.0 s）
   │  写入双缓冲槽位（2 × 46,080 B）
   ▼
export 任务 (prio 3)：组帧 44 B 头 + 960×24 B + 4 B CRC32 = 23,088 B
   │  UART 非阻塞发送（TXE/TC 中断 + 完成信号量，约 2.0 s）
   ▼
host_tools/m1_host_tool.py：收帧、独立校验 CRC/长度/seq/ts、保存
```

M3 在 export 之后加一条网络路径：`net_task` + lwIP netconn TCP server，把同一帧发给 PC；
当前 T1a 只把 lwIP/netif 启动起来（link down，未接网线）。

### 1.3 关键数字（必须会算）

| 数字 | 来源/算法 | 含义 |
|---|---|---|
| 240 Hz | TIM6 配置 | 采样周期 4.1667 ms |
| 4096 条 | 98,304 / 24 | 环形缓存容量 |
| 17.07 s | 4096 / 240 | 环能存多久历史 |
| 960 条 | 480 pre + 480 post | 一个事件窗口 |
| 4.0 s | 960 / 240 | 窗口时间跨度 |
| 23,088 B | 44 + 960×24 + 4 | 一帧大小 |
| ≈2.004 s | 23,088×10 / 115,200 | UART 8N1 理论发送时间 |
| 4 s | `APP_EXPORT_DONE_WAIT_MS` | 发送完成等待上限（2 倍余量） |
| 32 KiB | heap_4 | FreeRTOS 堆 |

> 面试常问：“为什么环是 4096？”答：至少覆盖窗口 4 s + 触发前历史，同时受 RAM 预算约束；
> 96 KiB 在 AXI SRAM 里，4096 条提供 17 s 历史，给触发/调度留余量。

## 2. H723 芯片：先建立“地址地图”

NUCLEO-H723ZG 上的 MCU 是 **STM32H723ZGT6**：Cortex-M7 内核（最高 550 MHz），
1 MB Flash，564 KB RAM，LQFP144；板载 ST-LINK/V3、LAN8742A 以太网 PHY、用户按键 B1、LED。

本项目**没有跑最高频**：当前 192 MHz（下面时钟树解释），这是 M0 为简化 HSI PLL 的选择，
不是芯片上限。H7 的“快”不只是主频，还有 TCM/AXI 多总线、Cache、DMA、双精度 FPU 等。

### 2.1 用到的地址区域（当前固件 map 实测）

| 区域 | 起始地址 | 大小/上限 | 本项目放了什么 |
|---|---|---|---|
| Flash (ER_IROM1) | `0x08000000` | 0x12024 ≈ 73.8 KB（Max 1 MB） | 代码、常量、启动向量表 |
| DTCM (RW_IRAM1) | `0x20000000` | 0x6234 ≈ 25.1 KB（Max 128 KB） | `s_frame` 23,088 B 等 |
| AXI SRAM (RW_IRAM2) | `0x24000000` | 0x36238 ≈ 221.8 KB（Max 320 KB） | ring 98,304、双窗口 46,080、FreeRTOS heap 32,768、栈等 |
| D2 SRAM1 | `0x30000000` | M3 使用（lwIP heap 指针 `0x30004000`） | 规划 ETH 描述符/lwIP 堆；T5 再做 scatter/MPU |
| 外设 | `0x40000000` / `0x58000000` | — | GPIO/USART/TIM/ETH 等寄存器 |
| 内核调试 | `0xE0000000` | — | SysTick/NVIC/DWT/MPU 等 |

当前总 RAM 占用：**RW 248 + ZI 246,644 = 246,892 B（≈241.1 KiB）**；
AXI 余量 327,680 − 221,752 = **105,928 B（≈103.4 KiB）**；
DTCM 余量 131,072 − 25,140 = **105,932 B**。
Flash 余量 1,048,576 − 74,012 = **974,564 B**。

> 这些数字不是“感觉”，来源：`records/build/firmware_build.log` 的 Program Size，
> 以及 `MDK-ARM/h723_event_recorder/h723_event_recorder.map` 的 Execution Region。

<flash,sram一般都是存储什么的？为什么我们这里还分AXI\DTCM\D2,这些都是什么呢？以及是不是我们要根据项目的大小来计算内存占用，这样来计算应该给多少空间从而确定地址偏移啊？>

**答（先给结论，详细基础见 2.3）：**

- **Flash**：非易失，断电不丢；存**代码、常量、字符串、向量表**，CPU 从这里取指令；
- **SRAM**：易失，断电丢；存**运行时的变量、栈、堆、缓冲区**；
- **AXI/DTCM/D2 不是三种“新内存”**，而是 H7 内部 SRAM 的不同**总线域/访问路径**：
  DTCM 紧挨 CPU（快、无 Cache、部分 DMA 不能访问）；AXI SRAM 容量大、CPU/DMA 都能访问；
  D2 SRAM 靠近以太网等 D2 外设，适合 ETH DMA 描述符/缓冲；
- **地址偏移不是人先算出来再写死**：链接器（scatter/auto）按“各区域大小 + 段属性”自动分配地址；
  我们要做的是**预算**（缓冲区+栈+堆+协议栈 ≤ 区域上限），构建后用 map 核对实际地址/余量；
  需要把某个缓冲放到指定区域时，才用 scatter 文件或 section 属性（T0 的绝对地址踩过坑，见 5.2）。


### 2.2 为什么内存位置很重要

- **DTCM**：紧挨 CPU，访问快、无 Cache 问题；适合 CPU 频繁读写、不交给 DMA 的数据
  （如 `s_frame`、栈）。但它不是所有 DMA 都能访问，所以不能什么都放这里。
- **AXI SRAM**：容量大，CPU 和 DMA 都能访问；开了 D-Cache 后要注意一致性。
  本项目的 ring 和双窗口放这里（大块、CPU 读写）。
- **D2 SRAM**：以太网 DMA 在 D2 域，M3 的 ETH 描述符/RX 池通常放这里，并配 non-cacheable。
- 当前工程 **D-Cache/I-Cache 未启用**（M0 没调用 `SCB_EnableDCache`），所以 T0/T1a 的 `.bss`
  描述符没有 cache 问题；T5 若启用 Cache，必须重新设计 D2/MPU/维护策略。

> 面试点：能说清“TCM 快但 DMA 不一定能访问；D2 给 ETH DMA；Cache 打开后必须处理一致性”，
> 比背“H7 有 564 KB RAM”更有价值。

## 2.3 内存/堆/栈基础（重点补充）

这一节回答“这些内存到底装什么、栈和堆是什么、地址怎么定”。先记一句话：

> **Flash 存“程序”，SRAM 存“运行现场”；栈是自动的临时空间，堆是手动/动态分配的空间；
> 地址由链接器分配，程序员管的是“预算 + 放哪个区域”。**

### 2.3.1 Flash 与 SRAM 的角色

| 类型 | 掉电 | 典型内容 | 本项目 |
|---|---|---|---|
| Flash | 不丢 | 指令 `.text`、常量 `.rodata`、向量表、初始化值 | `0x08000000`，约 74 KB / 1 MB |
| SRAM | 丢 | 全局变量、栈、堆、缓冲区 | DTCM/AXI/D2，约 247 KB |

为什么不能把变量放 Flash？Flash 写寿命有限、写前要擦除、速度慢；变量要频繁改，必须在 SRAM。
为什么不能把代码全放 SRAM？SRAM 容量小、掉电丢，且 H7 从 Flash 取指有 Cache/预取，够用。

### 2.3.2 H7 为什么分 DTCM / AXI / D2

H7 不是“一块 SRAM 接所有东西”，而是多个域通过总线矩阵连接：

```text
Cortex-M7 CPU
  ├── DTCM (0x20000000, 128 KB)    紧耦合，CPU 访问最快，不经过 Cache
  ├── AXI SRAM (0x24000000, 320 KB) 大块 SRAM，经 AXI 总线；CPU/DMA 可访问，可 Cache
  ├── D2 SRAM (0x30000000 ...)      D2 域 SRAM，靠近 ETH 等 D2 外设
  └── Flash (0x08000000)            代码/常量
```

- **DTCM**：Tightly Coupled Memory，和 CPU 很近，访问延迟低、确定性强；但它是“CPU 专用快通道”，
  **不是所有 DMA 都能访问**。适合：主栈、频繁读写的热数据、CPU 自己用的帧缓冲。
- **AXI SRAM**：容量大，CPU 和外设 DMA 通常都能访问；开了 D-Cache 后要注意一致性。
  适合：大块环形缓存、双窗口、FreeRTOS heap。
- **D2 SRAM**：D2 域外设（以太网）的 DMA 访问更自然；M3 把 ETH 描述符/RX 池/lwIP 堆规划在这里，
  并计划配 non-cacheable（T5 正式做 scatter/MPU）。
- 当前工程 **D-Cache/I-Cache 没开**，所以这些区域暂时没有 Cache 一致性问题；
  T5 若开 Cache，必须重新设计 DMA 区属性，不能“开了再说”。

> 面试点：不要背“H7 有 564 KB RAM”，要能说“DTCM 快但 DMA 受限、AXI 大、D2 给 ETH DMA、
> Cache 开了要处理一致性”。

### 2.3.3 栈（Stack）到底存什么

栈是 **LIFO（后进先出）** 的自动内存，主要存：

1. **函数调用的返回地址**（谁调用了我，返回去哪）；
2. **局部变量**（函数内 `int x;`、数组等，除非被优化进寄存器）；
3. **函数调用时保存的寄存器**（调用约定要求保存的寄存器）；
4. **中断/异常现场**（Cortex-M 硬件自动压栈 R0–R3、R12、LR、PC、xPSR 等）。

特点：

- 由编译器自动分配/释放（函数返回就弹栈），不需要手动 free；
- 栈大小在链接/创建任务时确定；**溢出不会报错，可能直接跑飞/踩坏别的变量**；
- Cortex-M7 有 **MSP（主栈）** 和 **PSP（进程栈）**：
  - 复位后/中断里用 MSP；FreeRTOS 任务用 PSP，每个任务有自己的栈；
  - 本项目启动文件给主栈 1,024 B；5 个任务栈由 FreeRTOS 从 `ucHeap` 分配（如 acq 512 words = 2 KiB）。

本项目的任务栈（`xTaskCreate` 的 stack depth，单位 word=4 B）：

| 任务 | 配置 | 实际大小 | 健康行 HWM（剩余，words） |
|---|---|---|---|
| acq | 512 words | 2,048 B | A≈473 |
| cmd | 384 words | 1,536 B | C≈351 |
| window | 512 words | 2,048 B | W≈467 |
| export | 512 words | 2,048 B | E≈457 |
| health | 384 words | 1,536 B | H≈331 |

HWM（High Water Mark）越小说明栈用得越满；它是“历史最小剩余”，用来判断栈够不够。
健康行还打印 idle 栈 `I≈238`，idle 任务栈也要留够。

### 2.3.4 堆（Heap）到底存什么

堆是**动态分配**的区域，存“运行时才知道要多少、用完要还”的对象：

- C 库 `malloc/free`；
- FreeRTOS 的 `pvPortMalloc/vPortFree`（本项目 `heap_4`，32 KiB `ucHeap`）；
- FreeRTOS 创建任务/队列/信号量时，从它的 heap 里分配栈和对象；
- lwIP 自己的内存池/堆（`MEM_SIZE`，M3 里 `LWIP_RAM_HEAP_POINTER=0x30004000`）。

特点：

- 手动申请/释放，容易**内存泄漏、碎片**；
- 分配时间不固定（实时性差），所以嵌入式常用“静态分配/内存池”替代；
- 本项目 C 库 heap 只有 512 B 且基本不用；真正用的是 FreeRTOS heap（32 KiB）和 lwIP 自己的内存池。

当前 heap 账本（0.8.3 实测）：

- FreeRTOS `ucHeap` 32,768 B；创建 5 任务 + 队列 + 信号量 + lwIP 线程后，空闲 **12,624 B**，min 相同；
- 说明没有持续泄漏；但 T2 加 TCP 发送缓冲时要再核对余量。

### 2.3.5 `.data` / `.bss` / RW / ZI 与栈堆的关系

| 名称 | 内容 | 放哪 | 启动时谁处理 |
|---|---|---|---|
| `.text` | 指令 | Flash | 不需搬 |
| `.rodata` | const/字符串/向量表 | Flash | 不需搬 |
| `.data` | **有初值**的全局/静态变量 | SRAM | `__main` 从 Flash 拷贝初值 |
| `.bss` | **无初值/零初始化**的全局/静态变量 | SRAM | `__main` 清零 |
| Stack | 主栈 | SRAM | 启动文件分配，SP 指向栈顶 |
| Heap | C 库堆 | SRAM | 启动文件分配，`malloc` 用 |

Keil 的 Program Size：

- `Code` = 指令；`RO-data` = 只读常量；
- `RW-data` = `.data` 初值（运行时在 RAM，初值在 Flash）；
- `ZI-data` = `.bss` + 栈 + 堆 + 未初始化数组（Zero Init）。

所以 `RW+ZI` 才是运行时占的 RAM 总量；本项目 RW 248 + ZI 246,644 = **246,892 B**。
注意 `ucHeap` 是 `.bss` 里的一块 32 KiB 数组，`Stack_Mem`/`Heap_Mem` 也算在 ZI 里。

### 2.3.6 地址偏移怎么来的？需要自己算吗？

**不需要自己写死地址。** 链接器（Keil 的 auto scatter 或 `.sct` 文件）做三件事：

1. 把 `.text/.rodata` 放 Flash 区域；
2. 把 `.data/.bss/栈/堆` 放 SRAM 区域（本项目自动分到 DTCM/AXI）；
3. 按区域剩余空间依次分配，生成 map 里的具体地址。

程序员要做的：

- **预算**：大缓冲区、任务栈、heap、协议栈内存加起来 ≤ 区域上限，并留 20–30% 余量；
- **指定区域**：需要放 D2 时用 scatter 文件/section 属性，而不是 `0x30000000` 绝对地址乱写；
- **核对**：构建后看 map 的 `Execution Region`（base/size/max）和关键符号地址；
- **超限处理**：切缓冲、换区域、加外部 RAM、减功能。

当前预算例子：

```text
DTCM: 25,140 / 131,072 B   （s_frame 23,088 为主）
AXI : 221,752 / 327,680 B  （ring 98,304 + window 46,080 + heap 32,768 + 其他）
余量: AXI 105,928 B，DTCM 105,932 B
```

如果再加一个 32 KiB 缓冲：AXI 余量约 105,928 − 32,768 = 73,160 B，仍够，但 map 要复核对齐/碎片。

### 2.3.7 常见误区

1. **“ZI 就是 bss”**：不准确；Keil ZI 还包含栈/堆/未初始化数组。
2. **“栈越大越好”**：栈占 RAM，任务多了会挤爆 heap；要靠 HWM 实测，不是拍脑袋。
3. **“堆就是空闲 RAM”**：堆是管理区，分配有开销、会碎片；实时系统尽量少动态分配。
4. **“地址是我算的”**：地址是链接器输出；你控制的是区域大小/段属性和预算。
5. **“DTCM 最快所以都放 DTCM”**：DTCM 只有 128 KB，且 DMA 访问受限；大缓冲/ETH 必须放合适区域。
6. **“开了 Cache 更快，直接开”**：DMA 缓冲要 non-cacheable 或 clean/invalidate，否则数据错。

### 2.3.8 面试 30 秒版

- **栈**：自动的调用现场/局部变量/中断现场；每任务独立栈，靠 HWM 防溢出；
- **堆**：动态分配区，FreeRTOS heap_4 从这里给任务/队列分配；有碎片和实时性问题；
- **Flash/SRAM**：Flash 存代码常量，SRAM 存运行数据；
- **DTCM/AXI/D2**：不同总线域，速度/DMA/Cache 属性不同；地址由链接器分配，我们做预算和 map 核对。

## 3. 启动流程：从复位到 main，再到 RTOS

### 3.1 裸机启动顺序

```text
上电/复位
  → 从 0x08000000 取向量表：第 0 个字 = 初始 SP，第 1 个字 = Reset_Handler
  → Reset_Handler（startup_stm32h723xx.s）
  → SystemInit()（system_stm32h7xx.c：FPU、基础时钟等）
  → __main（ARM C 库）：
       初始化 .data（Flash→RAM 拷贝）、清零 .bss、初始化 C 库/堆栈
  → main()
        HAL_Init()                 // HAL 初始化 + HAL tick
        SystemClock_Config()       // HSI/PLL/总线分频
        MX_GPIO_Init() / MX_USART3_UART_Init()
        timebase_init()            // TIM2 1 MHz 64 位 µs
        boot_id_init()             // RTC BKP0R + UID
        打印 BOOT 行
        app_rtos_init()            // 队列/任务/lwIP/netif
        app_rtos_start()           // vTaskStartScheduler()，不返回
```

几个容易答错的点：

- **`__main` 不是 `main`**：它是 ARM C 库的启动入口，负责把 `.data` 从 Flash 搬到 RAM、
  把 `.bss` 清零、初始化库，然后才调用 `main()`；所以 `main()` 里全局变量已经是 0/初值。
- **向量表在 Flash 起始**：`startup_stm32h723xx.s` 定义 `__Vectors`；链接脚本/auto scatter
  把它放在 `0x08000000`。改 bootloader/偏移才需要改 `SCB->VTOR`，本项目没有。
- **HAL_Init 里的 tick**：CubeMX 默认用 SysTick；本项目 M2 改成 **TIM7 1 ms** 作为 HAL 时基，
  SysTick 交给 FreeRTOS——见 3.2。

<什么是向量表呢？有什么用呢？>

**答：向量表就是“异常/中断的入口地址数组”，放在 Flash 起始处。**

- 它是一张 32 位地址表：第 0 项 = 上电后的初始栈顶（SP），第 1 项 = `Reset_Handler`，
  后面依次是 NMI、HardFault、SVC、PendSV、SysTick、各外设中断的入口；
- CPU 复位时硬件自动从 `0x08000000` 取前两个值：SP 和 PC；发生中断时，NVIC 按中断号查表跳转；
- 表由启动文件 `startup_stm32h723xx.s` 的 `__Vectors` 定义，链接到 Flash 起始；
- 如果程序有 bootloader/偏移，需要改 `SCB->VTOR` 指向新表；本项目没有 bootloader，所以默认即可；
- 我们在 `stm32h7xx_it.c`/`button.c` 里写的 `USART3_IRQHandler`、`EXTI15_10_IRQHandler` 等，
  名字必须和启动文件里的向量表符号一致，否则中断不会进你的函数。

一句话：**向量表是“中断号 → 函数地址”的目录，CPU 靠它找入口；它本身是只读数据，放在 Flash。**


### 3.2 RTOS 启动后，谁提供“心跳”

| 时基 | 谁用 | 实现 |
|---|---|---|
| SysTick | FreeRTOS 调度 tick（1 kHz） | `port.c` 的 `SysTick_Handler`/`xPortSysTickHandler` |
| TIM7 | HAL 的 `HAL_GetTick()`/超时 | `bsp/hal_timebase_tim7.c` 强定义 `HAL_InitTick` |
| TIM2 | 应用 64 位 µs 时间戳 | `bsp/timebase.c`，1 MHz 自由运行 + 溢出扩展 |
| TIM6 | 240 Hz 采样节拍 | `bsp/tim6_sample.c`，ISR 只入队/通知 |
| DWT CYCCNT | runtime stats（health cpu） | `app_rtos.c` 的 `rtos_run_time_*`，CPU 192 MHz |

**为什么要拆开？** 如果 HAL 和 FreeRTOS 都抢 SysTick，HAL_Delay/超时和调度 tick 会互相影响；
M2 把 SysTick 交给 RTOS，HAL 用 TIM7，应用时间戳用 TIM2，职责清晰。

`stm32h7xx_it.c` 里原来的 `SVC_Handler/PendSV_Handler/SysTick_Handler` 被删掉，
由 FreeRTOS port 提供；CubeMX 重新生成后如果又出现，需要再删（这是“生成代码边界”问题）。

## 4. 时钟树：192/96/48/96 分别是什么

### 4.1 当前配置（来自 `SystemClock_Config()` 和 `.ioc`）

```text
HSI 64 MHz
  └─ PLL1: M=4, N=12, P=1
       VCO = 64/4 × 12 = 192 MHz
       SYSCLK = 192 MHz
         ├─ CPU/Cortex 时钟 = 192 MHz   （DWT CYCCNT 按这个计数）
         ├─ D1CPRE /1 = 192 MHz
         │    └─ HPRE /2 → HCLK/AXI = 96 MHz
         ├─ APB1 /2 = 48 MHz
         │    ├─ USART3 时钟 = 48 MHz（115200 波特率）
         │    └─ TIM2 定时器时钟 = 96 MHz（APB1 定时器 ×2）
         └─ APB2 /2 = 48 MHz
```

验证点：

- `BOOT ... tbclk=96000000`：TIM2 的输入时钟 = 96 MHz；
- `TIM2 PSC=95` → 96 MHz / (95+1) = **1 MHz** → 1 µs 计数；
- health 行 `rt t≈192,000,000`（1 s 的 DWT 增量）→ CPU 192 MHz；
- `.ioc` 里 `RCC.SYSCLKFreq_VALUE=192000000`、`RCC.HCLKFreq_Value=96000000`、
  `RCC.Tim2OutputFreq_Value=96000000`、`RCC.APB1Freq_Value=48000000`。

### 4.2 为什么不是 550 MHz？

- M0 的目标是“最小可验证工程”，HSI + 简单 PLL 就能到 192 MHz，不依赖外部晶振/ST-LINK MCO；
- 更高频要改 VOS/Flash latency/电源，M2 的时序/回归都要重跑；
- M3 ST 以太网例子用 HSE BYPASS 8 MHz → 520 MHz SYSCLK / 260 MHz HCLK；我们计划先保持 192 MHz
  验证 ETH，不行再评估切换（切换必须重跑 M1/M2 回归，不能默默改）。

### 4.3 HSI 与 HSE 的取舍（面试常问）

- **HSI**：内部 RC，省外部器件、启动快；精度/温漂比晶振差。本项目只要求 UART/定时器相对稳定，
  且 1 MHz 时间基准由 TIM2 分频得到，HSI 精度足够做功能验证；不能用来做高精度时间同步。
- **HSE**：NUCLEO 上可由 ST-LINK MCO 提供 8 MHz，精度高；但依赖调试器/板级配置。
- 当前选择是**工程折中**，不是“H7 只能 192 MHz”；面试要能说清“为什么现在这样、什么时候会换”。

## 5. 内存布局与 map：不要只看“编译通过”

### 5.1 ELF/map 里的段

| 段 | 放什么 | 当前大小 |
|---|---|---|
| `.text`/Code | 指令 | Code 72,494 B |
| `.rodata`/RO | 常量、字符串、向量表 | RO 1,270 B |
| `.data`/RW | 有初值的全局变量（Flash→RAM 拷贝） | RW 248 B |
| `.bss`/ZI | 无初值/零初始化全局变量 | ZI 246,644 B |
| Stack | 主栈（启动文件分配） | 1,024 B |
| Heap | C 库 heap（启动文件分配，项目基本不用） | 512 B |
| FreeRTOS heap | `heap_4` 的 `ucHeap` | 32,768 B |

<这里的大小和2.1 用到的地址区域是否有关系呢？>

**答：有直接关系，但两者是“段大小”和“物理区域”两个视角。**

- 2.1 的 Flash/DTCM/AXI/D2 是**物理区域（地址范围 + 容量上限）**；
- 5.1 的 Code/RO/RW/ZI 是**段的实际大小**；
- 链接器把段放进区域：
  - `Code + RO` → Flash（ER_IROM1）；
  - `RW + ZI`（含 `.data/.bss`、主栈、C heap、`ucHeap` 等）→ SRAM 区域（DTCM/AXI）；
- 例如：`s_frame` 23,088 B 被放进 DTCM（RW_IRAM1）；`s_ring_storage` 98,304 B、
  `s_storage` 46,080 B、`ucHeap` 32,768 B 被放进 AXI（RW_IRAM2）；
- 如果这些数组变大/变小，链接器会重新安排地址，region 的 `Size` 会变；超过 `Max` 就链接报错；
- D2 SRAM 目前还没进 map（T1a 只用了 lwIP 堆指针 `0x30004000`，尚未真正分配）；
  T5 用 scatter/MPU 把 ETH 描述符/RX 池正式放进去后，map 里才会出现 D2 区域。

所以：**先有区域的容量上限，再有段的实际大小；链接器按大小分配地址，map 是最终账本。**


### 5.2 当前关键符号（map 实测）

```text
s_frame          0x2000073c  23,088 B   DTCM（导出帧缓冲）
s_ring_storage   0x2400a828  98,304 B   AXI（环形缓存）
s_storage        0x24022828  46,080 B   AXI（窗口双缓冲）
ucHeap           0x2402dc29  32,768 B   AXI（FreeRTOS heap）
s_line           0x2400a5a8     640 B   AXI（health 整行缓冲）
Stack_Mem        0x24035e38   1,024 B   AXI（主栈）
Heap_Mem         0x24035c38     512 B   AXI（C 库 heap）
gnetif           0x24000318      52 B   AXI（lwIP netif）
```

注意 `s_frame` 在 DTCM，而 ring/window/heap 在 AXI：这不是随便放的，是链接器按段/大小自动分配的结果；
当前**没有 scatter 文件**，所以是“默认区域 + 段名”自动布局。M3-T0 曾用
`__attribute__((section(".ARM.__at_0x30000000")))` 想把 ETH 描述符放 D2，结果 Keil 生成
D2 的“加载段”，烧录报 `No Algorithm found for 0x30000000`、出现 Partial 编程——
这就是“地址不是想放就能放”的典型案例，T5 会用 scatter/MPU 正规处理。

### 5.3 怎么读 map（面试/排障都用）

1. 搜 `Execution Region`：看每个区域的 base/size/max，判断是否快满；
2. 搜 `Total RW Size`/`Total ROM Size`：和 build log 的 Program Size 对齐；
3. 搜大符号（如 `s_ring_storage`、`ucHeap`）：确认地址在哪个域；
4. 搜 `Stack_Mem`/`Heap_Mem`：确认主栈/堆位置和大小；
5. 链接报错 `L6406E/L6407E` 时，先看是哪个 region 超了，再决定拆缓冲/换区域/加 scatter。

## 6. 构建链：CubeMX + Keil + 脚本，为什么要这么绕

### 6.1 目录边界

```text
firmware/h723_event_recorder/   CubeMX 生成（main.c/it.c/MX_*.c/Drivers/Middlewares）
firmware/app/                   自写应用（app_m1/app_rtos/5 个 task）
firmware/protocol/              自写协议（crc32/frame）
firmware/bsp/                   自写板级（timebase/tim6/button/boot_id/hal_timebase_tim7）
firmware/net/                   M3 网络（lwipopts/ethernetif/net_task/eth_irq）
tools/                          构建脚本（setup/sync/set_ac6/build_firmware）
host_tools/                     主机 Python 工具
records/                        会话/验收/测量/决策/问题/学习
```

原则：**CubeMX 生成的文件不手改业务逻辑**，自写代码放 `USER CODE` 区或独立目录；
重新生成后靠脚本把自写源文件组注入 Keil 工程。

### 6.2 构建 5 步

`tools/build_firmware.cmd`：

1. `setup_freertos.ps1`：从 H7 包复制 FreeRTOS（项目内 vendor 目录 gitignore）；
2. `setup_m3_deps.ps1`：复制 lwIP/BSP（M3），并对 vendor 做可复现 patch；
3. `sync_keil_sources.ps1`：把 `M1/* M2/* M3/*` 源文件组和 include 路径注入 `.uvprojx`；
4. `set_ac6.ps1`：强制 Arm Compiler 6（本机无 AC5 license）；
5. `UV4 -r`：rebuild + link，日志写 `records/build/firmware_build.log`。

结果要求：**0 error 0 warning**；hex/map 记录 SHA256；两次 clean rebuild 哈希一致（可重复构建）。
当前构建：Code 72,494 / RO 1,270 / RW 248 / ZI 246,644；hex SHA256 `4F1B7697…001C`（0.8.3）。

### 6.3 为什么这些脚本必须存在

- CubeMX 重新生成工程会**丢掉自定义源文件组**（它只认自己生成的文件）；
- 本机 AC5 license 不可用，必须切 AC6；
- vendor 源码（FreeRTOS/lwIP/BSP）不提交 git，靠脚本从固定版本包复制，manifest 校验；
- 所以“构建通过”不是偶然，是 5 步可复现流程。面试问“你怎么保证可复现”，这就是答案。

## 7. 本阶段动手实验（约 30 min）

### 实验 A：从 build log 和 map 核对内存

```powershell
# 1) 构建日志里的 Program Size
Select-String -Path records\build\firmware_build.log -Pattern 'Program Size'

# 2) map 里的 region 和关键符号
$map = 'firmware\h723_event_recorder\MDK-ARM\h723_event_recorder\h723_event_recorder.map'
Select-String -Path $map -Pattern 'Execution Region|Total RW  Size|Total ROM Size'
Select-String -Path $map -Pattern 's_ring_storage|s_storage|s_frame|ucHeap|Stack_Mem'
```

要能回答：

- RW+ZI 是多少？和 map 的 `Total RW Size` 是否一致？
- AXI 余量多少？如果再加 32 KiB 缓冲会不会溢出？
- `s_frame` 为什么在 `0x2000...`（DTCM），而不是 AXI？

### 实验 B：从 `.ioc` 核对时钟链

```powershell
Select-String -Path firmware\h723_event_recorder\h723_event_recorder.ioc `
  -Pattern 'SYSCLKFreq_VALUE|HCLKFreq_Value|CpuClockFreq_Value|Tim2OutputFreq_Value|APB1Freq_Value'
```

要能算：

- 64 / 4 × 12 = ?（192 MHz）
- 192 / 2 = ?（96 MHz HCLK/AXI）
- 96 / (95+1) = ?（1 MHz TIM2 计数）
- 23,088×10/115200 = ?（≈2.004 s）

### 实验 C：看启动行和健康行

```text
BOOT H723_EventRecorder M2 fw=0.8.3-rtos-m2diag boot=0x... bk=1 tbclk=96000000 tb_rc=0
NET init rc=0 ip=192.168.1.50 link=0
HEALTH t=1000 ... cpu=4% rt i=184843688 t=191997892 ... hz=240 ...
```

要能指出：`fw`、`boot`、`tbclk`、`tb_rc`、`link`、`hz`、`rt i/t` 各是什么意思。

## 8. 面试问答（先练 30 秒版）

**Q1：介绍一下你的项目。**
A（骨架）：240 Hz 事件记录终端 → 环缓存/触发窗口 → 23 KB 帧 + CRC → UART（M3 加 lwIP/TCP）。
我负责 M0–M3：CubeMX/Keil/AC6、TIM2 时间基准、FreeRTOS 5 任务、双缓冲、非阻塞 UART、
以太网/PHY 集成；用 map/串口/主机工具做验收。重点不是“跑通”，是能解释每个数字和失败定位。

**Q2：H7 的启动流程？`__main` 做什么？**
A：向量表 → Reset_Handler → SystemInit → `__main`（拷贝 .data、清零 .bss、C 库初始化）→ main；
之后 HAL_Init/时钟/外设/RTOS。`__main` 是 C 库启动，不是用户 main。

**Q3：192 MHz、96 MHz、48 MHz、96 MHz 分别是什么？**
A：SYSCLK/CPU 192；HCLK/AXI 96（HPRE /2）；APB1 48（/2）；TIM2 时钟 96（APB1 定时器 ×2）。
DWT 按 CPU 192 MHz 计数，所以 health `rt t≈192M/s`；`tbclk=96M` 是 TIM2 输入。

**Q4：为什么用 HSI 不用 HSE？**
A：M0 求简化/不依赖 ST-LINK MCO，HSI + PLL 到 192 MHz 足够验证功能；精度不如晶振，
高精度时间同步场景要换 HSE；M3 若 ETH 需要再评估 HSE 520/260，并重跑回归。

**Q5：为什么 `s_frame` 在 DTCM，ring 在 AXI？**
A：链接器按段/大小自动布局；当前无 scatter。DTCM 快、无 cache，适合 CPU 写帧；
ring/window 大块放 AXI；ETH 描述符未来放 D2 并配 non-cacheable。位置不是“随便”，要看 DMA/cache。

**Q6：map 怎么看？**
A：Execution Region 看 base/size/max；Total RW/ROM 对齐 build log；大符号看地址判断域；
Stack/Heap 看主栈；超 region 报错先看哪个区域满。

**Q7：CubeMX 生成代码和自写代码怎么共存？**
A：自写代码在 `firmware/app/protocol/bsp/net`，不放生成文件；`sync_keil_sources.ps1`
把源文件组/IncludePath 注入 uvprojx；CubeMX 重新生成后重跑脚本；SysTick 等删除项要复查。

**Q8：这个项目最难/最有价值的问题是什么？**
A（选 1–2 个，按 STAR 讲）：例如 UART 非阻塞导出与超时恢复（A5）、DWT 未解锁导致
cpu=100% 的指标根因（ISSUE-0007）、T0 D2 绝对段导致 Partial 烧录、`_sys_open` semihosting 卡死。
每个都按“现象→假设→验证→结论→证据”讲。

## 9. 自测题（合上文档回答，答完再回看）

1. 一帧 23,088 B 在 115200 8N1 下理论发送时间是多少？为什么 export 等待上限设 4 s？
2. 960 条窗口对应多少秒？4096 条环对应多少秒？两者为什么都合理？
3. 192 MHz、96 MHz、48 MHz、96 MHz 分别指什么？DWT 为什么按 192 MHz 计数？
4. `__main` 和 `main` 的区别？上电后 `.data`/`.bss` 谁负责？
5. 当前 `s_frame`、`s_ring_storage`、`ucHeap` 分别在哪个内存区域？为什么？
6. 为什么 SysTick 从 `stm32h7xx_it.c` 删除？HAL 时基改用哪个定时器？
7. CubeMX 重新生成工程后，为什么必须重跑 `sync_keil_sources.ps1`？
8. T0 的 `No Algorithm found for 0x30000000` 是怎么产生的？T5 应该怎么正确做？

> 把答案直接回复我（可以只写关键词），我按你的答案补讲；答不出的标记出来，不用猜。

A：
（1）1s115200bit，一个字节包含起止2字节+8个数据字节=10字节，23088*10/115200=2.004s，2个缓冲区，所以上限设置为4s
（2）960/240 =4s ，4096 / 240 = 17.067s
（3）分别指系统时钟、TIM2时钟、APB2外设时钟、AXI时钟，因为DWT CYCCNT定义的是CPU的心跳
HSI 64 MHz
  └─ PLL1: M=4, N=12, P=1
       VCO = 64/4 × 12 = 192 MHz
       SYSCLK = 192 MHz
         ├─ CPU/Cortex 时钟 = 192 MHz   （DWT CYCCNT 按这个计数）
         ├─ D1CPRE /1 = 192 MHz
         │    └─ HPRE /2 → HCLK/AXI = 96 MHz
         ├─ APB1 /2 = 48 MHz
         │    ├─ USART3 时钟 = 48 MHz（115200 波特率）
         │    └─ TIM2 定时器时钟 = 96 MHz（APB1 定时器 ×2）
         └─ APB2 /2 = 48 MHz
（4）`__main`（拷贝 .data、清零 .bss、C 库初始化）→ main；之后 HAL_Init/时钟/外设/RTOS
（5）DTCM、AXI、AXI，因为s_frame是状态需要读取和写入，DTCM 快、无 cache，适合 CPU 写帧，ring/window 大块放 AXI
（6）因为SysTick修改为RTOS时钟了不再是系统时钟，HAL 时基改用TIM7定时器
（7）`sync_keil_sources.ps1`把源文件组/IncludePath 注入 uvprojx，CubeMX 重新生成后需要重跑脚本
（8） 地址区域选择错误 ，T5 用 scatter/MPU 正规处理的


## 10. 本阶段必须记住的 6 句话

1. 项目是“240 Hz 采样 → 环缓存 → 触发窗口 → 23,088 B 帧 → UART/TCP”。
2. H7 的地址地图：Flash 0x08000000、DTCM 0x20000000、AXI 0x24000000、D2 0x30000000。
3. 启动：向量表 → Reset_Handler → SystemInit → `__main` → main → HAL/时钟/外设 → RTOS。
4. 时钟：HSI 64 → PLL 192；CPU 192、HCLK/AXI 96、APB1 48、TIM2 96 → PSC 95 → 1 MHz。
5. 内存：TCM 快但 DMA 不一定能访问；AXI 大；D2 给 ETH DMA；Cache 开了就要处理一致性。
6. 构建：CubeMX 生成 + 自写目录 + 5 步脚本 + 0/0 + map/hex 证据；不靠“我印象里能跑”。
