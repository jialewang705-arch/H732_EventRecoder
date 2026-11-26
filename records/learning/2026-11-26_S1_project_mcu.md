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

### 1.1 里程碑

| 里程碑 | 做了什么 | 状态 |
|---|---|---|
| M0 | CubeMX + Keil + AC6 最小工程、时钟、串口 | 完成（tag `m0`） |
| M1 | 240 Hz 合成源、96 KiB 环、960 条窗口、23,088 B 帧 + CRC、主机工具 | 完成（tag `m1`） |
| M2 | FreeRTOS 5 任务、双缓冲窗口、UART 非阻塞导出、健康监测、验收/归档 | 完成（tag `m2`） |
| M3 | 板载 RJ45 + lwIP + TCP 帧传输 + 断连恢复 + Cache/DMA | 进行中（T0/T1a 完成，T1b 等网卡） |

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

## 10. 本阶段必须记住的 6 句话

1. 项目是“240 Hz 采样 → 环缓存 → 触发窗口 → 23,088 B 帧 → UART/TCP”。
2. H7 的地址地图：Flash 0x08000000、DTCM 0x20000000、AXI 0x24000000、D2 0x30000000。
3. 启动：向量表 → Reset_Handler → SystemInit → `__main` → main → HAL/时钟/外设 → RTOS。
4. 时钟：HSI 64 → PLL 192；CPU 192、HCLK/AXI 96、APB1 48、TIM2 96 → PSC 95 → 1 MHz。
5. 内存：TCM 快但 DMA 不一定能访问；AXI 大；D2 给 ETH DMA；Cache 开了就要处理一致性。
6. 构建：CubeMX 生成 + 自写目录 + 5 步脚本 + 0/0 + map/hex 证据；不靠“我印象里能跑”。
