# 当前状态（每次会话结束更新）
更新：2026-12-04（**M5 验收 PASS**；tag `m5` 待确认；下一步收口/学习）
当前里程碑：**M1/M2/M3/M4 完成**（tag `m1`–`m4`）；**M5 验收 PASS（tag 待确认）**。

## 一句话状态
M0/M1/M2 已验收归档；**M3 完成（2026-11-28）**：FreeRTOS + lwIP 2.1.2 + LAN8742A，
TCP server 5000 传 23,088 B 事件帧；A1–A8 全通过（100M/FD、ping 100/100、TCP 10/10、
5 s 拔插恢复、30 s 慢消费者、10 min soak 20/20）；T5 scatter/MPU/Cache、烧录无 Partial；
T6 HEALTH+NET；验收报告 `records/acceptance/2026-11-28_M3_acceptance.md`；
release `records/releases/M3_2026-11-28/`，hex SHA256 `3C77AD76…AD99`。
**项目学习暂停**在 S2b（S1/S2 已通过，S2b 8 题待答）。
**M4 硬件已购（2026-11-29）**：主 **IMU660RC / LSM6DSV16XTR**、第二 **IMU660RB / LSM6DSRTR**
（M6 用）；Taobao 链接见 `records/purchases/2026-11-29_m4_imu_modules.md`。
**M4-T0A 完成（2026-11-30）**：`sensor_source` 抽象、`test_sensor_source`、
协议 v2 草案；构建 0/0、主机 **14/14 PASS**；板上烧录/240 Hz/UART/TCP 回归通过；
当前固件 `0.8.8-rtos-m4t0b`（含 RB 探测命令）。
**M4-T0B-RB 基本探测通过（2026-12-03）**：RB（IMU660RB/LSM6DSRTR）仅 **0x6A** 应答，
`WHO_AM_I(0x0F)=0x6B`；SA0 接 GND；未做 CTRL/ODR/数据/DRDY。
**M4-T4 DRDY/EXTI 通过（2026-12-03）**：长测 94.535 s，22,711 边沿，240.22 Hz，
队列丢弃 0、drain=22,711，时间戳 min/max 4160/4165 µs；主机 18/18、health 240 Hz。
**M4-T6 真实源/协议 v2 通过（2026-12-03，UART+TCP）**：真实样本→M1 ring；v2 帧 23,104 B、960 条，
UART 率 240.27 Hz、TCP 率 240.10 Hz；CRC/seq/ts/real_imu/meta 通过；v1 合成 UART/TCP 回归 PASS。
**M4-T7 静置 PASS（2026-12-03）**：5/5 v2 帧，|a|≈1001.3 mg，陀螺偏置约 -0.14~-0.36 dps（未标定）。
**T7 30 min 数据路径 PASS（2026-12-03）**：真实源连续 31.45 min：
DRDY 453,359、published 453,352、队列丢 0、读错 0、240.21 Hz、dt 4158/4168 µs；
周期帧采集 15 个完整（全通过），第 16 帧起主机侧触发/TCP 响应中断（非固件丢样）。
**T7 已知转动 PASS（2026-12-03）**：长边=X（+Z→-Y，86.9°）、短边=Y（+Z→-X，85.6°）、
yaw=Z（重力不变，陀螺 +Z 均值 11.25 dps/峰值约 58 dps）；未标定。
**T7 收口**：A1–A8 验收 PASS（A5 FIFO N/A/stretch；30 帧采集限制见验收报告）。
**M4 Release**：`records/releases/M4_2026-12-03/`，hex SHA256 `3074A455…E59C`；tag **`m4`**。
**M5 验收 PASS（2026-12-04）**：ISSUE-0011 根因=旧 soak harness 不读串口；新 harness 持续 drain，
30 min 周期帧 **30/30**、DRDY 420,452、published 420,445、0 丢/0 读错；
故障注入矩阵 PASS；基线 synthetic CPU 8% / real CPU 42%（100 kHz I2C 代价）。
**下一步**：确认 tag `m5`（不移动 `m1`–`m4`）；或先学习/复盘；M6 第二 IMU 需重评。
**遗留观察**：DWT 100%/rt=0 偶发；MPU heap shareable 机制；A5 物理中途断帧可选；第二 IMU 型号变更影响 M6。

## 已完成（有证据）
- 环境：CubeMX 6.16.1-RC2、Keil MDK 5.42、AC6.23；H7 固件包 V1.12.1；Keil H7 DFP 4.1.3（ADR-0001）。
- 工程：`firmware/h723_event_recorder`（USART3 VCP PD8/PD9 115200；LD1 PB0；HSI PLL 192 MHz；LDO/VOS2）。
- 构建：AC6.23，**0 error 0 warning**；Code 13,298 / RO 822 / RW 16 / ZI 1,792 B；
  hex SHA256 `368D4383…F811`；两次 clean rebuild 哈希一致（可重复构建）。
- 烧录：`UV4 -f` → `Erase Done. Programming Done. Verify OK.`（用户确认旧固件不需保留）。
- 串口：COM5 @115200 8N1，`BOOT H723_EventRecorder M0 fw=0.1.0` + 递增 `tick=`；60 s 墙钟平均周期 0.501 s。
- 断点：pyocd/SWD 停在 `main` 0x080033E8；**Keil GUI 在 main.c:147 命中**（PC=0x080035B0、Call Stack 顶部 `main`）。
- LED：寄存器采样 PB0 0/1 交替；用户目视确认“1S 亮灭一次”。
- 复位：pyocd ×3 与**物理 RESET 键 ×3** 均通过（每次重新 BOOT、tick 归 1）。
- 长稳：干净采集 600 s，0 次 BOOT、1239 条连续 tick、无跳号。
- 板卡识别：贴纸 `NUCLEO-H723ZG`/`NUH723ZG$AT2`、丝印 `MB1364E`（=UM2407 的 `MB1364-H723ZG-E01`）；
  STLINK-V3 序列号 `000400264D46500920373033`、固件 `V3J17M10B6S1`（未升级）。
- 测量与证据：`records/measurements/2026-11-24_M0_serial/`（README + 原始日志 + 3 张 Keil 截图）；
  构建证据 `records/build/`；固件归档 `records/releases/M0_2026-11-23/`。
- 版本库：git 仓库；**Git 2.56.1 已安装**（`D:\Tools\PortableGit`，用户 PATH），历史/提交/tag 已验证；
  里程碑 tag：`m0-build-only`（2026-11-23，仅构建，commit `51e886b4`）→
  **`m0`（2026-11-24，硬件验收通过；tag 对象 `1ee0be63` → commit `8218bd62`）**。
- **M1-T0（2026-11-24）**：`firmware/app` 骨架 + Keil 源码幂等注入脚本 + 主机单测 runner；
  `build_firmware.cmd` 改为 sync→AC6→rebuild 三步；Keil 0 error 0 warning，主机冒烟测试通过，
  19:33 已烧录并做板上回归（`Verify OK`、BOOT+tick、main 断点、PB0 翻转、map 证明 app 被调用）。
  证据：`records/build/2026-11-24_m1_t0_evidence.md`、`records/measurements/2026-11-24_M1_T0_flash/`。
- **M1-T1（2026-11-24）**：`firmware/bsp/timebase.{h,c}`（TIM2 直接寄存器 1 MHz 自由运行，读 hi/CNT/hi
  防回绕竞争，更新中断扩展 64 位）+ `timebase_math`（主机单测）+ `boot_id`（RTC BKP0R 自增 + UID）；
  main 版本升 0.2.0，横幅输出 `boot/bk/tbclk/tb_rc`，心跳行带 `t=us`。
  构建 0 error 0 warning（Code 15,122 B）；烧录 `Verify OK`；板上 `tbclk=96000000`、`bk=1`、
  boot_id 每次复位 +1、Δt≈501,984 µs（48 个间隔）、对主机墙钟 +0.38%。
  证据：`records/build/2026-11-24_m1_t1_evidence.md`、`records/measurements/2026-11-24_M1_T1_timebase/`；
  决策：定时器在 BSP 初始化、不回写 `.ioc` → ADR-0007。
- **M1-T2（2026-11-24）**：`event_record.h`（24 B 记录，编译期尺寸检查）+ `ring_buffer.{h,c}`
  （4096 条、覆盖最旧、produced/overwritten/reads/max_used）+ `app_m1_ring_selftest`；
  主机单测覆盖参数/空环/覆盖/统计；Keil 0 error 0 warning（ZI 100,144 B）；
  板上自检 `cap=4096 prod=5000 ovw=904 cnt=4096 max=4096 lo=905 hi=5000 ok=1`；
  map 确认 `s_ring_storage` 98,304 B @0x24000138（AXI SRAM）。
  证据：`records/build/2026-11-24_m1_t2_evidence.md`、`records/measurements/2026-11-24_M1_T2_ring/`。

- **M1-T3（2026-11-24）**：`synth_source`（确定性六轴样本）+ `tim6_sample`（TIM6 直接寄存器 239.98 Hz，
  ISR 回调）→ 环缓存；`app_m1_start_source/get_src_stats`；main 升 0.4.0，每 ~2 s 打印
  `SRC seq/ovw/cnt/isr/rate`。板上：rate 平均 239.2 Hz、`isr==seq`、seq 每次 +482/483、
  `ovw=seq-4096` 精确；Keil 0 error 0 warning（Code 17,346 B）；hex `900F1DAB…037B`。
  证据：`records/build/2026-11-24_m1_t3_evidence.md`、`records/measurements/2026-11-24_M1_T3_synth/`。
- **M1-T4（2026-11-24）**：`event_window`（pre 480 + post 480 = 960 条，ACK 后可重复触发）+
  `button`（PC13/PA0 双映射 EXTI）+ UART `'T'` 触发 + 10 ms 主循环；main 升 0.5.1，
  READY 打印 `EVT …` 摘要。板上：`'T'` 触发 `EVT trig=2 … total=960 lat=2.007 s`；
  SWIER 软件中断验证 `EVT trig=1 …`（EXTI 路径）。
  ⚠ **物理 B1 不通过**：按压/长按 5 s 后 PC13/PA0 电平不变、btn=0，寄存器配置已核对 → 硬件问题
  [ISSUE-0006](issues/ISSUE-0006_b1_button_not_connected.md)（后续 2026-11-25 定位为固件极性并修复）。
  证据：`records/build/2026-11-24_m1_t4_evidence.md`、
  `records/measurements/2026-11-24_M1_T4_window/`。
- **M1-T5（2026-11-25）**：`crc32`（CRC-32/MPEG-2，向量 0x0376E6E7）+ `frame`（44 B 头 +
  960×24 B 样本 + 4 B CRC，显式小端）+ READY 时阻塞导出；main 升 0.6.0；
  主机 `m1_frame_parser.py` 校验长度/CRC/seq/ts。板上两帧：`event=1 crc=0x503B70F5`、
  `event=2 crc=0x9700E203`，CRC 与设备 `EXPORT` 一致；960 条合成模式 0 mismatch；
  翻转 1 字节的坏帧被拒绝；导出耗时 2,013,395 µs。
  证据：`records/build/2026-11-25_m1_t5_evidence.md`、
  `records/measurements/2026-11-25_M1_T5_frame/`。
- **M1-T6（2026-11-25）**：`host_tools/m1_host_tool.py`（自动触发/流式收帧/独立 CRC/跨帧检查/
  report.json）+ `m1_host_tool.cmd` + `host_tools/README.md` + `docs/HOST_TOOL.md`；
  10 帧 **10/10 PASS**（boot_id 恒定、event_id 10→19、每帧 960、seq 不重叠、239.98 Hz、
  host_dt≈4.016 s）；修复流式 magic 同步坑与 VCP 偶发错误重试。
  证据：`records/build/2026-11-25_m1_t6_evidence.md`、
  `records/measurements/2026-11-25_M1_T6_host_tool/`。
- **M1-T7 验收（2026-11-25）**：A1–A8 全部达到合格条件——10 分钟长稳 avg **239.98196 Hz**
  （598.695 s/264 条）、`ovw=seq-4096` 0 违反、10 帧全 960、六轴模式 0 mismatch、坏帧拒绝、
  3 次复位 boot 变化且 event=1、延迟 1.998–2.009 s、导出 2.013394 s、AXI 余量 204,344 B。
  验收报告：`records/acceptance/2026-11-25_M1_acceptance.md`；
  证据：`records/measurements/2026-11-25_M1_T7_acceptance/`。
- **M1-T8 收尾（2026-11-25）**：归档 `records/releases/M1_2026-11-25/`（hex/map + SHA256，
  重新 clean rebuild 的 hex 哈希与归档一致）；重写 `AI_HANDOFF.md`（M1 状态/M2 入口）、
  更新 README 导航与目录、`docs/M1_PLAN.md` 完成并加实施总结；ADR-0008（单线程+阻塞导出取舍）；
  打 annotated tag **`m1`**（tag 对象 `15985dd3` → commit `32a471b5`）。
  证据：`records/sessions/2026-11-25_04_m1_close.md`。
- **B1 按键诊断与修复（2026-11-25，M1 之后）**：原理图（MB1364 page 3）确认 B1 **高电平有效**：
  SB51→PC13、R64 100k 下拉、R74 330R、C68 100nF、SB58(PA0) DNF；旧固件（0.6.0/0.6.1）配成
  “内部上拉+下降沿”，上拉与外部下拉分压后静止已是高，按下仍高 → 永远无边沿。
  诊断固件（分支 `diag/b1-button` commit `1f0fa7f`）验证：上拉阶段 edges=0，下拉/浮空阶段有边沿。
  修复：`button.c` 改内部下拉 + 上升沿，固件 **0.6.2**；物理按键实测 `EVT trig=1`、960 条、CRC/seq/ts 通过。
  ISSUE-0006 关闭。证据：`records/measurements/2026-11-25_B1_button_diag/`、
  `records/sessions/2026-11-25_05_b1_diag_and_fix.md`。
- **M2 准备（2026-11-25）**：补 FreeRTOS Middlewares（ST STM32CubeH7 v1.12.1，commit `f5c0b7a2…`，
  FreeRTOS **V10.3.1**，167 文件 / 3,009,492 B，manifest `95BD733A…37A1`，ISSUE-0003 部分关闭）；
  新增 ADR-0009（来源/版本/port 决策）与 `docs/M2_PLAN.md`（任务/队列/内存/验收/风险，约 29 h）。
  证据：`records/environment/2026-11-25_freeRTOS_manifest.txt`、
  `records/sessions/2026-11-25_06_m2_kickoff.md`。
- **M2-T0（2026-11-25）**：FreeRTOS V10.3.1 + **GCC/ARM_CM4F** port 在 AC6 编译/链接通过（0 error 0 warning）；
  `FreeRTOSConfig.h`（1 kHz tick、heap_4 32 KiB、栈溢出检查）；**HAL 时基改 TIM7**（强定义
  `HAL_InitTick`）；删除 `it.c` 里生成的 SVC/PendSV/SysTick 实现，交给 FreeRTOS port；
  最小任务 `t0` 每秒打印 `tick/hal/heap/min/hwm/led`。构建 Code 23,622 / ZI 35,100 B；
  hex 68,930 B SHA256 `64A2D4CC…2D2D`；map：`ucHeap` 32,768 B。
  证据：`records/build/2026-11-25_m2t0_evidence.md`、
  `records/measurements/2026-11-25_M2_T0_rtos/`；决策 ADR-0010。
- **M2-T1（2026-11-25）**：`app_rtos_internal.h`/`app_rtos.c` + `task_acq/cmd/window/export/health.c`；
  5 任务（acq6/cmd5/win4/exp3/health1）+ 3 队列（trigger 4/uart_rx 32/export 2）；
  健康任务每秒打印 heap/HWM/队列/计数。构建 Code 24,110 / ZI 35,148 B，hex 70,415 B
  SHA256 `0A3E476A…2EF4`；板上 5 任务计数每秒 +1，heap 空闲 20,184 B 且无增长，
  HWM acq 487/cmd 351/win 479/exp 479（word）。
  证据：`records/build/2026-11-25_m2t1_evidence.md`、
  `records/measurements/2026-11-25_M2_T1_tasks/`。
- **M2-T2（2026-11-25）**：TIM6 ISR→`g_q_sample_ts`（16 深 u64）→acq 任务→
  `app_m1_produce_sample`；恢复 ring/synth 静态缓冲；健康行加 ring/队列统计。
  8 s 平均 **239.875 Hz**、`isr==produced=1919`、`ovw=0`、`drop=0`、队列无积压；
  heap 空闲 19,968 B；ZI 156,600 B（环 98,304 @0x24000388 + 窗口 23,040 @0x24018388 +
  heap 32,768 @0x2401DD88），AXI 余量 171,056 B；hex 75,246 B SHA256 `66C2C340…CC49`。
  证据：`records/build/2026-11-25_m2t2_evidence.md`、
  `records/measurements/2026-11-25_M2_T2_acq/`。
- **M2-T3（2026-11-25）**：`app_uart.c`（USART3 RXNE 中断→`g_q_uart_rx`）、
  `button_set_irq_hook`（EXTI→通知 cmd）、`task_cmd`（`'T'`/B1 去抖→`g_q_trigger`）、
  `task_window` 消费计数；HEALTH 加 trig/uart/btn 统计。构建 Code 27,102 / ZI 156,632 B，
  hex 78,846 B SHA256 `A66D9529…868B`；测试：`'T'`×3→3/3/0；B1 单次→1/1/0（180 s）；
  多次 5→5/5/0；无空闲误触发；heap 稳定 19,968 B；cmd HWM 351–357/384 words。
  证据：`records/build/2026-11-25_m2t3_evidence.md`、
  `records/measurements/2026-11-25_M2_T3_cmd/`。
- **M2-T4（2026-11-25）**：app_m1 拆分 `init_streaming`/`ring()`；`task_window` 持有
  `event_window_t[2]` + 2×23,040 B 双缓冲，free-slot 队列 + `g_q_export`；export 占位校验
  960/seq 连续后归还。单次触发 `rd=1 ok=1 bad=0 last=241-1200`；15 次风暴 `uart b=15`、
  `trig q=5 drop=10`（深度 4 按设计）、`rd=5 ok=5 bad=0`；ZI 179,832 B，AXI 余量 147,824 B；
  hex 83,285 B SHA256 `36B63D85…0F28`。
  证据：`records/build/2026-11-25_m2t4_evidence.md`、
  `records/measurements/2026-11-25_M2_T4_window/`。
- **M2-T5（2026-11-25）**：`app_uart` 加 TXE/TC 中断异步发送 + `g_uart_tx_done` 信号量 +
  `g_uart_tx_mutex`（日志/帧互斥）；`task_export` 静态 23,088 B 组帧（复用 frame/crc32），
  4 s 超时/错误计数并归还槽位；HEALTH 加 `exp ok/to/err/logdrop`。
  单帧主机解析：CRC ok、seq 241..1200、239.98 Hz；双帧均 ok；导出期间采集 `ovw=0`；
  ZI 202,960 B，AXI 余量 127,440 B；hex 91,041 B SHA256 `5AB0DF2A…AA8E`。
  证据：`records/build/2026-11-25_m2t5_evidence.md`、
  `records/measurements/2026-11-25_M2_T5_export/`。
- **M2-T6（2026-11-25）**：DWT CYCCNT runtime stats；健康行整行 640 B 缓冲一次发送
  （修复 T5 日志与帧可能交错的问题）；新增 health/idle HWM、heap min、队列近似高水位、
  任务状态、按 dt 的速率；`cpu` 口径局限已写明。
  Code 32,550 / ZI 203,624 B，AXI 余量 127,440 B；hex 94,445 B SHA256 `44C681A9…7234`；
  空闲 `cpu=4% hz=240`，导出 `logdrop=1`，风暴 `trig max=3 win drop=3`。
  证据：`records/build/2026-11-25_m2t6_evidence.md`、
  `records/measurements/2026-11-25_M2_T6_health/`。
- **M2-T7（2026-11-25）**：新增 `host_tools/m2_accept.py`（soak/storm/reset）；
  3 次复位 boot_id 递增（`0x6502001B→1D→1F`，pyocd 双复位 +2）；M1 host tool 3/3 PASS；
  风暴 15 触发（trig drop=10、win drop=3、win ok=2、exp ok=2，无 bad）；
  **601 s 长稳**：568 行 HEALTH、144,228 样本、239.98 Hz、19/19 帧 CRC/seq/ts 通过、
  heap 最低 19,664 B、HWM 六项有余量、to/err=0；验收报告
  `records/acceptance/2026-11-25_M2_acceptance.md`。**待补**：物理 B1 帧、UART 超时注入。
  证据：`records/measurements/2026-11-25_M2_T7_accept/`。
- **物理 B1 帧（2026-11-25 18:41，补测）**：按一次 B1 → 主机解析 23,088 B 帧：
  `trig=button`、`flags=synthetic,trigger_button`、960 条 seq 2962..3921、CRC/seq/ts 通过、
  239.98 Hz；HEALTH `btn=1/trig q=1/rx=1`、`win ok=1`、`exp ok=1`。
  证据：`records/measurements/2026-11-25_B1_frame/`、验收报告补充章节。
  观察：该帧后 `cpu` 显示 92%（同 boot 空闲 4%、UART 同帧后 4%），已开 ISSUE-0007 待查。
- **M2-T8（2026-11-25）**：固件归档 `records/releases/M2_2026-11-25/`
  （hex 94,445 B SHA256 `44C681A9…7234`、map SHA256 `2958EE6E…4BA0`、build log；
  clean rebuild 哈希一致）；M2 总结写入 `docs/M2_PLAN.md` §13；打 annotated tag `m2`。
- **M3 准备（2026-11-25）**：补齐 lwIP 2.1.2 + BSP + Utilities + NUCLEO-H723ZG LwIP 示例/Templates
  （539 文件/7,524,111 B，manifest `8B3FC371…50D8`；BSP 子模块固定 commit）；
  ADR-0011（来源/版本/sys_arch 路线）、`docs/M3_PLAN.md`（T0–T8、M3-A1–A8、风险、待确认项）；
  ISSUE-0003 更新为基本解决。证据：`records/environment/2026-11-25_lwip_bsp_manifest.txt`、
  `records/decisions/ADR-0011_m3_lwip_bsp_source.md`、`records/sessions/2026-11-25_16_m3_kickoff.md`。
- **M3-T0（2026-11-26）**：lwIP 2.1.2 + BSP 注入工程（`tools/setup_m3_deps.ps1`）；
  Keil 组 `M3/{Eth,LwIP,RtosPort,Net}`；CMSIS-RTOS V2 wrapper + FreeRTOSConfig 适配
  （MAX_PRIORITIES=56、xSemaphoreGetMutexHolder、自定义 SysTick）；
  ETH 初始化 `rc=0`、PHY 0、ID `0x0007_0xC131`、link=0（未接线）；M2 回归 240 Hz/cpu 4%；
  Code 36,982 / ZI 205,036 B，hex 107,061 B SHA256 `AE99B93B…4863`；烧录 `Verify OK`。
  证据：`records/build/2026-11-26_m3t0_evidence.md`、
  `records/measurements/2026-11-26_M3_T0_eth/`、`records/sessions/2026-11-26_01_m3_t0.md`。
- **M3-T1a（2026-11-26）**：ST `ethernetif.c` 适配 + `net_task.c`（tcpip_init/netif/静态 IP/link 线程）+
  `eth_irq.c`；`LWIP_DHCP=0`；修复 lwIP `cc.h` printf/assert 拉入 stdio/semihosting 导致
  `main()` 前卡 `_sys_open` 的问题（改为 trap 循环，可复现 patch）。
  `NET init rc=0 ip=192.168.1.50 link=0`；240 Hz、heap 12,624 B 稳定；
  Code 72,310 / ZI 246,644 B，hex 207,698 B SHA256 `90DC3535…5950`。
  证据：`records/build/2026-11-26_m3t1a_evidence.md`、
  `records/measurements/2026-11-26_M3_T1a_lwip/`、`records/sessions/2026-11-26_02_m3_t1a.md`。
- **M3-T1b（2026-11-28）**：USB-Ethernet（ASIX）直连；主机 `192.168.1.10/24`、板子 `192.168.1.50/24`；
  **ping 20/20、ARP 正常、`net L=1`、`eth=STARTED`**；发现自动 scatter 把 ETH RX 描述符放到 DTCM、
  RX 池放 AXI → link up 但无 ARP/ping；临时把它们移到 D2 后恢复（ISSUE-0008）。
  临时绝对段导致 **烧录 Partial**，T5 必须 scatter/MPU 正式化。hex SHA `7E72AA1F…EE4D`。
  证据：`records/measurements/2026-11-28_M3_T1b/`、`records/sessions/2026-11-28_01_m3_t1b.md`、
  `records/issues/ISSUE-0008_eth_dma_memory_placement.md`。
- **M3-T2（2026-11-28）**：netconn TCP server 5000；`net_send_frame` + 完成信号量；export 有客户端时
  走 TCP（与 UART 互斥），无客户端保持 UART；`netconn_set_recvtimeout` 检测客户端关闭并重新 accept。
  **10/10 帧** 23,088 B，CRC/seq/ts/长度全通过，`nok=10/nerr=0`；ping 3/3、采集 240 Hz。
  构建 0/0：Code 82,830 / RO 1,354 / RW 12,924 / ZI 242,256 B；hex SHA `23A7645F…7530`。
  证据：`records/measurements/2026-11-28_M3_T2/`、`host_tools/m3_tcp_frame.py`、
  `records/sessions/2026-11-28_02_m3_t2.md`。
- **M3-T5（2026-11-28）**：`MDK-ARM/h723_event_recorder.sct` 把 ETH 描述符/RX 池正式放 D2
  （UNINIT）；Keil `<umfTarg>0</umfTarg>` 使 scatter 生效；MPU D2 non-cacheable；
  启用 I/D-Cache。烧录 **Erase/Programming/Verify OK（无 Partial）**；ping 5/5、TCP 10/10、
  采集 240 Hz；Code 83,174 / RW 56 / ZI 255,124 B；hex `3FC60E4E…ED21`。
  关键坑：lwIP heap MPU 区 shareable 时 TCP 大帧失败，改 not shareable；
  startup 栈/堆留 AXI；D2 描述符 0x30000000/0x80/0x100 布局敏感。
  证据：`records/measurements/2026-11-28_M3_T5/`、`records/sessions/2026-11-28_03_m3_t5.md`、
  `records/issues/ISSUE-0008_eth_dma_memory_placement.md`（已解决）。
- **M3-T3（2026-11-28）**：物理拔网线约 3 s 再插回（板子未复位）；`net C` **1→3**、`L=1`，
  `srv=1`，ping 5/5、TCP 23,088 B 帧通过、采集 240 Hz。
  边界：未持续抓 `L=0`；TCP 保持连接时拔线未单独测（T2 已测客户端 close 重连）。
  证据：`records/measurements/2026-11-28_M3_T3/`、`records/sessions/2026-11-28_04_m3_t3.md`。
- **M3-T4（2026-11-28）**：`LWIP_SO_SNDTIMEO=1` + `netconn_set_sendtimeout(2000)`；
  lwIP 限制要求 `netconn_write_partly` 分块（`netconn_write` 在 send_timeout 下 ERR_VAL）；
  主机不读 10 s + 5 触发：`exp done=5 ok=3 nerr=2`、`ntx=4/1/1`、`win drop=3`；
  采集 240 Hz 不中断；重连后帧 CRC/seq/ts 通过。hex `8E5A1C19…A2DF`。
  证据：`records/measurements/2026-11-28_M3_T4/`、`records/sessions/2026-11-28_05_m3_t4.md`。
- **M3-T6（2026-11-28）**：HEALTH 后新增 `NET` 行：link/speed/duplex、IP、srv/conn、
  acc/cls/aerr、ntx ok/err/timeout、tdrop、txb/rxb、eth/irq/rf/rdrop/tf/te、hz/heap；
  `host_tools/m3_health_parse.py` 解析 CSV/JSON；空载/TCP 后字段齐全，采集 240 Hz。
  构建 0/0：Code 84,390 / RO 1,418 / RW 56 / ZI 255,212 B；hex `3C77AD76…AD99`。
  证据：`records/measurements/2026-11-28_M3_T6/`、`records/sessions/2026-11-28_06_m3_t6.md`。
- **M3-T7（2026-11-28，PASS）**：A2 ping 100/100；A3 TCP 10/10；A4 拔插 5 s（C 1→3、
  ping 10/10、TCP 通过、未复位）；A5 慢消费者 30 s（有界、240 Hz）；A7 UART 1/1、240 Hz、960 条；
  A8 资源/可观测。A1 **插紧后 100M/FD**；A6 **插紧后 10 min soak 20/20**；
  ISSUE-0009/0010 关闭。
  验收报告：`records/acceptance/2026-11-28_M3_acceptance.md`；
  测量：`records/measurements/2026-11-28_M3_T7/`、`2026-11-28_M3_T7_reseat/`。
- **M3-T8（2026-11-28）**：归档 `records/releases/M3_2026-11-28/`（hex/map/验收/build/flash/
  SHA256SUMS/README）；annotated tag **`m3`**（不移动 `m1`/`m2`）。hex SHA256 `3C77AD76…AD99`。
  证据：`records/sessions/2026-11-28_09_m3_t8.md`。
- **M4 硬件采购（2026-11-29）**：主 **IMU660RC / LSM6DSV16XTR**、第二 **IMU660RB / LSM6DSRTR**
  （M6 用）；已购买，**未到货/未上板**。链接与限制见
  `records/purchases/2026-11-29_m4_imu_modules.md`。
- **M4-T0A（2026-11-30，板上回归完成）**：新增 `sensor_source` 抽象（默认 synthetic；IMU 源占位
  返回“未实现”）、`test_sensor_source`、`docs/PROTOCOL_V2_DRAFT.md`；固件 `0.8.7-rtos-m4t0a`；
  Keil **0/0**、主机 **14/14 PASS**；2026-12-01 板上：烧录 **Verify OK**、health **240 Hz**、
  UART 帧 **1/1 PASS**；适配器接回后 ping **20/20**、TCP **1/1 PASS**；当前 link 100M 半双工。
  证据：`records/measurements/2026-11-30_M4_T0A/`、`records/sessions/2026-11-30_01_m4_t0a.md`。
- **M4-T0B-RB（2026-12-03，基本探测）**：临时 `sensor_probe`（PB8/PB9 软件 I2C，命令 `'P'`）；
  RB 仅 **0x6A** ACK，`WHO_AM_I(0x0F)=0x6B`（SA0→GND）；未做 CTRL/ODR/输出数据/INT/自检；
  RC 未接。固件 `0.8.8-rtos-m4t0b`，烧录 Verify OK。
  证据：`records/measurements/2026-12-03_M4_T0B_RB/`、`records/sessions/2026-12-03_01_m4_t0b_rb.md`。
- **M4-T0B-RC（2026-12-03，基本探测 PASS）**：正面丝印核对并重新接线后，RC 仅 **0x6A** ACK，
  `WHO_AM_I(0x0F)=0x70`；CS=3V3、SA0=GND；未做 CTRL/ODR/输出数据/INT/自检；health 240 Hz。
  证据：`records/measurements/2026-12-03_M4_T0B_RC/`、`records/sessions/2026-12-03_03_m4_t0b_rc_pass.md`。
- **M4-T1（2026-12-03，正式 HAL I2C PASS）**：新增 `bsp/i2c1` + `sensors/lsm6dsv16x`；命令 `'I'`；
  `rc=0x00 who=0x70 ctrl3=0x44 ok=0x01`；烧录 Verify OK、health 240 Hz、UART 1/1、主机 14/14；
  当前 100 kHz；ODR/量程/自检/DRDY 留 T2–T4。build 0/0；hex `45A872CC…9EA4`。
  证据：`records/measurements/2026-12-03_M4_T1/`、`records/sessions/2026-12-03_04_m4_t1.md`。
- **M4-T2（2026-12-03，PASS）**：ODR 240 Hz（CTRL1/2=0x07）、±4 g（CTRL8=0x01）、
  ±500 dps（CTRL6=0x02）、CTRL3=0x44；回读一致；读 0x22 起 12 B，静置幅值约 1.0 g；
  raw→mg/mdps 主机测试 16/16；health 240 Hz、UART 1/1；build 0/0；hex `7061A392…525B`。
  证据：`records/measurements/2026-12-03_M4_T2/`、`records/sessions/2026-12-03_05_m4_t2.md`。
- **M4-T3（2026-12-03，PASS）**：正号自测通过（dmg=512/361/251 mg、dmdps=378420/391020/397600）；
  失败注入错 WHO/NACK/错配置均检测（`who_det/nack_det/cfg_det=0`），结束后恢复配置；
  主机 18/18；build 0/0；hex `410F169C…5F45`。
  证据：`records/measurements/2026-12-03_M4_T3/`、`records/sessions/2026-12-03_06_m4_t3.md`。
- **M4-T4（2026-12-03，PASS）**：PE11/EXTI11；`INT1_CTRL=0x03`、`CTRL4.drdy_pulsed=1`；
  ISR 只 TIM2 时间戳→队列→任务→256 项诊断环；长测 94.535 s：seq=22,711、240.22 Hz、
  qdrop=0、drain=22,711、min/max=4160/4165 µs；主机 18/18、health 240、UART 1/1；
  build 0/0；hex `5AC89673…48A0`。
  证据：`records/measurements/2026-12-03_M4_T4/`、`records/sessions/2026-12-03_07_m4_t4.md`。
- **M4-T6（2026-12-03，PASS）**：真实样本→M1 ring（`'R'/'S'`）；协议 v2
  44 B 头 + 16 B meta + 960×24 B + CRC = 23,104 B；UART 帧 960 条/240.27 Hz，
  **TCP 帧 23,104 B/960 条/240.10 Hz**，CRC/seq/ts/real_imu/meta 均通过；
  v1 合成 UART/TCP 回归 PASS；ping 20/20（100M/FD）；build 0/0；hex `3074A455…E59C`。
  证据：`records/measurements/2026-12-03_M4_T6/`、`records/sessions/2026-12-03_08_m4_t6_uart.md`、
  `records/decisions/ADR-0013_m4_protocol_v2.md`。
- **M4 规划（2026-11-28，v2 按实际模块修订）**：`docs/M4_PLAN.md`（单主 IMU、
  接口/INT 到货实测、240 Hz/±4 g/±500 dps 候选、DRDY 必做/FIFO stretch、source 抽象、
  协议 v2、A1–A8）；`records/decisions/ADR-0012_m4_sensor_scope.md`（硬件已确认，接口待 T0B）。
  IKS4A1 方案已被实际采购替代；第二 IMU 型号变更为 LSM6DSRTR，影响 M6。
- **M2 遗留（2026-11-26）**：A5 UART 超时注入钩子（`'X'` 抑制 TC 完成）+ `rt i/t` 原始计数；
  A5 PASS：`inj=1/1`、`exp to=1`、`ok=0`、`hz=240`、恢复后 `ok=2`，3 帧 CRC/seq/ts 全通过；
  边界：注入为“完成信号丢失”，非物理中途断帧。ISSUE-0007：软件 `'B'` 与 pyocd 引脚级 B1 注入
  均未复现 92%（cpu 5%，idle≈184M/192M），保持开放待物理 B1。
  证据：`records/measurements/2026-11-26_M2_diag/`、
  `records/acceptance/2026-11-26_M2_A5_injection.md`、`records/sessions/2026-11-26_03_m2_diag.md`。
- **项目学习启动（2026-11-26）**：`docs/LEARNING_PLAN.md`（S1–S7，约 19 h；网卡到货则先 T1b/T2）；
  S1 讲义 `records/learning/2026-11-26_S1_project_mcu.md`（项目全景、H723 启动/时钟/内存/map/构建链、
  8 道自测）；索引/模板 `records/learning/README.md`、`_TEMPLATE.md`；待填 `2026-11-26_S1_selfcheck.md`。
- **ISSUE-0007 根因/修复（2026-11-26）**：5 分钟无按键抓包 `cpu=100%/rt=0/btn=0`（301 行）；
  根因 `rtos_run_time_init()` 未写 `DWT->LAR=0xC5ACCE55`，部分启动 CYCCNT 未使能；
  0.8.3 修复后，受控“锁 DWT 再启动”测试 cpu 4~5%、`rt i≈184M/t≈192M`、240 Hz 正常。
  hex `4F1B7697…001C`。证据：`records/measurements/2026-11-26_M2_diag/`、
  `records/issues/ISSUE-0007_cpu_metric_anomaly.md`、`records/sessions/2026-11-26_04_issue7_dwt.md`。

## 未完成 / 未验证（M3 完成后 / M2 遗留）
- **M3**：**已完成并 tag `m3`**（T0–T8）；release `records/releases/M3_2026-11-28/`。
- **M3 硬件**：USB-Ethernet + 网线已就绪；主机 `192.168.1.10/24`、板子 `192.168.1.50/24`。
- **M2 遗留**：A5 超时/恢复（软件注入 PASS，物理中途断帧未验证）；ISSUE-0007 保留观察
  （网络起来后 DWT 100%/rt=0 又出现）。
- **ISSUE-0008 已解决**：T5 scatter/MPU 后烧录无 Partial，ping/TCP 通过。
- **项目学习**：**暂停在 S2b**（S1/S2 已通过，S2b 8 题待答）；M3 完成后可继续。
- 电压/时钟实测（万用表/示波器）：未做（时钟仅有串口周期间接证据）。
- 10 分钟以外长稳、故障注入：M5 阶段再做。
- 贴纸序列号行、跳帽逐脚位置：照片未看清；板子工作正常，非阻塞。
- 提交身份仍是占位值（`H723 EventRecorder <baseline@localhost>`）；需要时设置真实姓名/邮箱。
- 固件包缺 `Projects/`、`Utilities/`、`Drivers/BSP/`（ISSUE-0003 部分解决）：M4 前补齐。

## 当前事实（新窗口不要按旧状态猜）
- ST-LINK 已连接：`USB\VID_0483&PID_374F`，VCP=**COM5**（COM3/COM4 是蓝牙）；
  2026-11-25/26 已多次烧录/运行（0.6.0 → … → 0.7.6 → 0.8.0-rtos-m3t0 → 0.8.1-rtos-m3t1a，`Verify OK`），pyocd 可正常访问探针。
  注意：Keil GUI 进程可能仍开着；**烧录/调试前确认它没有停在调试会话里**。
- **固件当前行为（master 0.7.6-rtos-t6）**：启动横幅 `BOOT H723_EventRecorder M2 fw=0.7.6-rtos-t6 …`；
  启动 FreeRTOS + TIM6 后，acq 任务按 240 Hz 生产 synth 样本入环；USART3 RXNE 中断与 B1 EXTI
  把命令/触发送给 cmd 任务；window 任务用**双缓冲**产出 960 条窗口送 export 队列；
  export 任务组 **23,088 B 帧**（44 B 头 + 960×24 B + CRC32）并用 **UART TX 中断非阻塞**发送
  （互斥锁与健康日志串行化），完成后归还槽位；
  **健康任务每秒整行原子输出**（640 B 缓冲一次发送）
  `HEALTH t= hal= dt=…ms cpu=…% heap=… min=… | hwm A… C… W… E… H… I… | ring p=… ovw=… isr=… hz=… | q smp=cur/max uart=cur/max trig=cur/max exp=cur/max free=… | trig… uart… | win… | exp done/ok/to/err/logdrop last=… | st=… acq/cmd/win/exp/led`；
  `'T'`/B1 触发后约 4 s（2 s 窗口 + 2 s 发送）出帧，主机 `m1_frame_parser.py` 可独立校验。
- **B1 按键（已修复）**：高电平有效（SB51→PC13、R64 100k 下拉、SB58 DNF）；0.6.2 用内部下拉+上升沿，
  物理按键实测可触发 `EVT trig=1`。tag `m1` 的 0.6.0 固件是旧极性（按了没反应），归档保持不变。
- **帧协议**：`docs/PROTOCOL_M1.md`（v1 冻结）；主机解析 `host_tools/m1_frame_parser.py`；
  抓包 `host_tools/capture_serial_raw.ps1`。
- **主机工具**：`host_tools/m1_host_tool.py`（实时 10 帧自动触发/校验/保存）、
  `m1_frame_parser.py`（离线解析）、`m1_analyze_raw.py`（raw log 统计）、`capture_serial_raw.ps1`；
  使用说明 `host_tools/README.md`、学习/定位指南 `docs/HOST_TOOL.md`；
  依赖 pyserial 3.5（本机 DSH Python 已装）。
- **RAM 预算**：M1 构建（0.6.2）96 KiB 环 + 23 KiB 窗口 + 栈 1 KiB + 堆 512 B，ZI 123,316 B；
  **M2-T6 构建（0.7.6-rtos-t6）ZI 203,624 B**：帧缓冲 23,088 + 环 98,304 + 双窗口 46,080 +
  FreeRTOS heap 32,768 + 5 任务栈/队列/调度器 + 健康行缓冲 640 B（内部 SRAM）；
  RW_IRAM2 200,240 / 327,680，**AXI 余量 127,440 B（≈124 KiB）**；实测 heap 空闲 19,664 B 且 min 相同。
- **FreeRTOS 依赖（2026-11-25 已补）**：`D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1\Middlewares\
  Third_Party\FreeRTOS`；V10.3.1（ST STM32CubeH7 v1.12.1，commit `f5c0b7a2…`），
  167 文件 / 3,009,492 B，manifest `records/environment/2026-11-25_freeRTOS_manifest.txt`
  （`95BD733A…37A1`）。**Port 已确定为 `GCC/ARM_CM4F` 并在 AC6 下验证通过**（ADR-0009/0010）。
- **FreeRTOS 集成事实（T0/T1）**：SysTick 归 FreeRTOS；HAL 时基 = **TIM7**（`hal_timebase_tim7.c`
  强定义 `HAL_InitTick`）；`it.c` 已删除 SVC/PendSV/SysTick 生成实现（CubeMX 若重生成需重删）；
  heap_4 32 KiB；tick 1 kHz；实测 RTOS tick 与 HAL tick 各 +1000/s（约 10 ms 固定偏移）。
- **M3 依赖（2026-11-25 已补）**：`Middlewares/Third_Party/LwIP`（**lwIP 2.1.2**）、
  `Drivers/BSP/{STM32H7xx_Nucleo,Components/lan8742,Components/Common}`、`Utilities/CPU`、
  `Projects/NUCLEO-H723ZG/{Applications/LwIP,Templates}`；539 文件 / 7,524,111 B；
  manifest `records/environment/2026-11-25_lwip_bsp_manifest.txt`（`8B3FC371…50D8`）；
  BSP 子模块 commit 见 ADR-0011。参考工程选 `LwIP_HTTP_Server_Netconn_RTOS`（NO_SYS=0）。
- **M3-T0 事实**：工程内已复制 lwIP/BSP（gitignore，`tools/setup_m3_deps.ps1` 可重建）；
  lwIP 用 **CMSIS-RTOS V2 wrapper**，FreeRTOSConfig 已调 MAX_PRIORITIES=56/xSemaphoreGetMutexHolder/
  自定义 SysTick；`firmware/bsp/eth.c` 完成 ETH/MDIO 探测；当前 D-Cache/I-Cache 未启用
  （T5 再决定 D2 non-cacheable 或维护）；T0 描述符暂在 `.bss`。
- **M2 任务/队列（T1/T2）**：acq(512w,prio6) / cmd(384w,5) / window(512w,4) / export(512w,3) / health(384w,1)；
  队列 trigger(4)、uart_rx(32)、export(2)、sample_ts(16, u64)；只有 health 写串口；
  T2 起 TIM6 ISR→sample_ts 队列→acq 任务→synth/ring（ISR 只入队+yield）。
- **M1/M2 归档与 tag**：M1 `records/releases/M1_2026-11-25/`；M2 `records/releases/M2_2026-11-25/`；
  annotated tag **`m1`**（tag 对象 `15985dd3` → commit `32a471b5`）；
  **`m2`**（tag 对象 `dea55993` → commit `865aa2a`）；
  `m0` 为上一里程碑（tag 对象 `1ee0be63` → commit `8218bd62`）。
- **精确定时外设策略**：TIM2/TIM6（及后续按键 EXTI）在 `firmware/bsp` 直接寄存器初始化，**不改 `.ioc`**；
  `.ioc` 仍是时钟树/USART3/GPIO 初始的事实来源（见 ADR-0007）。
- **Keil 命令行 `-f` 下载后目标不自动运行**，需按 RESET（ISSUE-0004）；建议 GUI 勾选 “Reset and Run”。
- 工程必须用 AC6：`tools\build_firmware.cmd` 每次幂等补 `uAC6=1`（ADR-0002）。
- **构建前会同步自定义源码组**：`tools/sync_keil_sources.ps1` 按 `tools/keil_sources.json` 注入
  `M1/App` 等组与 `../../app;../../protocol;../../bsp` include 路径（CubeMX 重生成工程后也不会丢）。
- 自定义代码目录：`firmware/app`（纯 C，可主机单测）、`firmware/protocol`、`firmware/bsp`；
  主机测试 `tests/host/run_tests.cmd`（MinGW gcc，产物 `tests/host/build/` 不入库）。
- CubeMX 命令行不能用 `loadboard`（弹对话框挂起）；用 `config load <ioc>`。
- pyocd 仅作验证辅助（ADR-0006），构建/烧录主流程仍是 Keil；两者不能同时占用 ST-LINK。
- 每次打开串口/连接调试器可能引起目标复位（记录见 measurements README），测量复位行为时注意区分。

## 唯一下一步（M5 收口 → 学习/M6）
1. **M1–M4 已完成并 tag**；**M5 验收 PASS**（`records/acceptance/2026-12-04_M5_acceptance.md`）；
2. M5 摘要：ISSUE-0011 关闭（串口 drain），30 min 30/30、0 丢/0 读错；
   故障注入矩阵 PASS；synthetic CPU 8% vs real 42%；
3. **tag `m5` 待用户确认**（不移动 `m1`–`m4`）；
4. 下一步可选：学习 S2b/S3、M6 第二 IMU（LSM6DSRTR，需重评）、400 kHz/DMA 优化；
5. T5 FIFO 仍为 stretch，未做。

## 最近记录
- [M5 验收报告（Q1–Q5 PASS）](acceptance/2026-12-04_M5_acceptance.md)
- [M5-T1 串口 drain 修复 / ISSUE-0011](measurements/2026-12-04_M5_T1/README.md)
- [M5-T3 30 min 30/30](measurements/2026-12-04_M5_T3_soak_30min/README.md)
- [M5-T2 故障注入矩阵](measurements/2026-12-04_M5_T2/README.md)
- [M5-T4 基线对比](measurements/2026-12-04_M5_T4/README.md)
- [M4 验收报告（A1–A8）](acceptance/2026-12-03_M4_acceptance.md)
- [2026-12-03 M4-T6：真实源 + 协议 v2 UART/TCP PASS](sessions/2026-12-03_08_m4_t6_uart.md)
- [T6 测量/证据（真实源/ v2 UART+TCP / v1 回归 / build）](measurements/2026-12-03_M4_T6/README.md)
- [ADR-0013：M4 协议 v2](decisions/ADR-0013_m4_protocol_v2.md)
- [2026-12-03 M4-T4：DRDY/EXTI 长测 PASS](sessions/2026-12-03_07_m4_t4.md)
- [T4 测量/证据（短测/94.5s、队列/时间戳、build/flash）](measurements/2026-12-03_M4_T4/README.md)
- [2026-12-03 M4-T3：自测/失败注入 PASS](sessions/2026-12-03_06_m4_t3.md)
- [T3 测量/证据（ST/INJ、主机 18/18、build/flash）](measurements/2026-12-03_M4_T3/README.md)
- [2026-12-03 M4-T2：配置/单位/静态数据 PASS](sessions/2026-12-03_05_m4_t2.md)
- [T2 测量/证据（CFG/DATA、单位测试、build/flash）](measurements/2026-12-03_M4_T2/README.md)
- [2026-12-03 M4-T1：正式 HAL I2C 驱动 PASS](sessions/2026-12-03_04_m4_t1.md)
- [T1 测量/证据（IMU rc/who/CTRL、build/flash）](measurements/2026-12-03_M4_T1/README.md)
- [2026-12-03 M4-T0B-RC：重新接线后 ACK 0x6A、WHO=0x70 PASS](sessions/2026-12-03_03_m4_t0b_rc_pass.md)
- [T0B-RC 测量/证据（PASS + 失败历史）](measurements/2026-12-03_M4_T0B_RC/README.md)
- [2026-12-03 M4-T0B-RB：I2C 0x6A + WHO=0x6B 基本探测](sessions/2026-12-03_01_m4_t0b_rb.md)
- [T0B-RB 测量/证据（probe 输出、烧录）](measurements/2026-12-03_M4_T0B_RB/README.md)
- [2026-12-01 T0A 板上回归完成（烧录/240 Hz/UART/TCP）](measurements/2026-11-30_M4_T0A/README.md)
- [2026-11-30 M4-T0A：source 抽象 + 协议草案](sessions/2026-11-30_01_m4_t0a.md)
- [M4 计划 v2](../docs/M4_PLAN.md)｜[协议 v2 草案](../docs/PROTOCOL_V2_DRAFT.md)
- [2026-11-29 M4 硬件采购：IMU660RC/LSM6DSV16XTR + IMU660RB/LSM6DSRTR](sessions/2026-11-29_01_m4_hardware_purchase.md)
- [M4 采购记录](purchases/2026-11-29_m4_imu_modules.md)
- [M3 验收报告（A1–A8）](../acceptance/2026-11-28_M3_acceptance.md)
- [2026-11-28 M3-T7：验收/回归（首轮记录）](sessions/2026-11-28_07_m3_t7.md)
- [ISSUE-0009 链路降速（已关闭）](issues/ISSUE-0009_link_speed_downgrade.md)
- [ISSUE-0010 首次 soak 不可达（已关闭）](issues/ISSUE-0010_soak_first_attempt_unreachable.md)
- [2026-11-28 M3-T6：NET 健康行 + 主机解析](sessions/2026-11-28_06_m3_t6.md)
- [T6 测量/证据（HEALTH/NET、CSV/JSON）](measurements/2026-11-28_M3_T6/README.md)
- [2026-11-28 M3-T2：TCP 帧传输 10/10 PASS](sessions/2026-11-28_02_m3_t2.md)
- [T2 测量/证据（10 帧报告、健康行、ping）](measurements/2026-11-28_M3_T2/README.md)
- [主机工具 m3_tcp_frame.py](../host_tools/m3_tcp_frame.py)
- [2026-11-28 M3-T1b：USB-Ethernet link up + ping/ARP](sessions/2026-11-28_01_m3_t1b.md)
- [T1b 测量/证据（ping 20/20、map、ARP）](measurements/2026-11-28_M3_T1b/README.md)
- [ISSUE-0008 ETH DMA 内存放置（T5 修）](issues/ISSUE-0008_eth_dma_memory_placement.md)
- [M3-T1a 构建证据](build/2026-11-26_m3t1a_evidence.md)｜[T1a 启动/map 测量](measurements/2026-11-26_M3_T1a_lwip/README.md)
- [2026-11-26 M3-T0 依赖集成 + ETH/PHY 探测](sessions/2026-11-26_01_m3_t0.md)
- [M3-T0 构建证据](build/2026-11-26_m3t0_evidence.md)｜[T0 ETH/PHY 测量](measurements/2026-11-26_M3_T0_eth/README.md)
- [M3 计划（T0/T1a 已完成）](../docs/M3_PLAN.md)｜[ADR-0011 lwIP/BSP 来源](../records/decisions/ADR-0011_m3_lwip_bsp_source.md)
- [M3 依赖 manifest](environment/2026-11-25_lwip_bsp_manifest.txt)｜ISSUE-0003（基本解决）
- [M2 固件归档](releases/M2_2026-11-25/README.md)｜[M2 计划（含 §13 实施总结）](../docs/M2_PLAN.md)｜tag `m2`
- [2026-11-25 物理 B1 触发帧测试 PASS](sessions/2026-11-25_15_b1_frame.md)
- [B1 帧测量/解析](measurements/2026-11-25_B1_frame/README.md)｜[ISSUE-0007 cpu 指标异常（开放）](issues/ISSUE-0007_cpu_metric_anomaly.md)
- [2026-11-25 M2-T7 验收与 M1 回归](sessions/2026-11-25_14_m2_t7.md)
- [M2 验收报告](acceptance/2026-11-25_M2_acceptance.md)｜[T7 复位/回归/风暴/长稳测量](measurements/2026-11-25_M2_T7_accept/README.md)
- [2026-11-25 M2-T6 健康监测完善](sessions/2026-11-25_13_m2_t6.md)
- [M2-T6 构建证据](build/2026-11-25_m2t6_evidence.md)｜[T6 空闲/导出/风暴测量](measurements/2026-11-25_M2_T6_health/README.md)
- [2026-11-25 M2-T5 导出任务（组帧 + UART 非阻塞）](sessions/2026-11-25_12_m2_t5.md)
- [M2-T5 构建证据](build/2026-11-25_m2t5_evidence.md)｜[T5 帧解析/测量](measurements/2026-11-25_M2_T5_export/README.md)
- [2026-11-25 M2-T4 窗口任务 + 双缓冲](sessions/2026-11-25_11_m2_t4.md)
- [M2-T4 构建证据](build/2026-11-25_m2t4_evidence.md)｜[T4 窗口/风暴测量](measurements/2026-11-25_M2_T4_window/README.md)
- [2026-11-25 M2-T3 命令/触发路径](sessions/2026-11-25_10_m2_t3.md)
- [M2-T3 构建证据](build/2026-11-25_m2t3_evidence.md)｜[T3 UART/B1 测量](measurements/2026-11-25_M2_T3_cmd/README.md)
- [2026-11-25 M2-T2 采集任务化](sessions/2026-11-25_09_m2_t2.md)
- [M2-T2 构建证据](build/2026-11-25_m2t2_evidence.md)｜[T2 采集/资源测量](measurements/2026-11-25_M2_T2_acq/README.md)
- [2026-11-25 M2-T1 任务骨架/队列/资源](sessions/2026-11-25_08_m2_t1.md)
- [M2-T1 构建证据](build/2026-11-25_m2t1_evidence.md)｜[T1 健康行/资源测量](measurements/2026-11-25_M2_T1_tasks/README.md)
- [2026-11-25 M2-T0 FreeRTOS 接入 + TIM7 时基 + 最小任务](sessions/2026-11-25_07_m2_t0.md)
- [M2-T0 构建证据](build/2026-11-25_m2t0_evidence.md)｜[T0 测量/串口/map](measurements/2026-11-25_M2_T0_rtos/README.md)
- [ADR-0010 FreeRTOS 集成方式](decisions/ADR-0010_freertos_integration.md)
- [2026-11-25 M2 启动：FreeRTOS 依赖 + M2 计划](sessions/2026-11-25_06_m2_kickoff.md)
- [M2 计划（草案）](../docs/M2_PLAN.md)｜[ADR-0009 FreeRTOS 来源/port](decisions/ADR-0009_freertos_source_and_port.md)
- [2026-11-25 B1 按键诊断与修复](sessions/2026-11-25_05_b1_diag_and_fix.md)
- [B1 诊断/原理图/修复证据](measurements/2026-11-25_B1_button_diag/README.md)
- [2026-11-25 M1-T8 收尾/归档/tag m1](sessions/2026-11-25_04_m1_close.md)
- [M1 固件归档](releases/M1_2026-11-25/README.md)｜[M1 验收报告](acceptance/2026-11-25_M1_acceptance.md)
- [2026-11-25 M1-T7 验收 A1–A8](sessions/2026-11-25_03_m1_t7.md)
- [2026-11-25 M1-T6 主机采集/校验工具](sessions/2026-11-25_02_m1_t6.md)
- [2026-11-25 M1-T5 帧协议 + CRC32 + 串口导出](sessions/2026-11-25_01_m1_t5.md)
- [2026-11-24 M1-T4 事件窗口 + 触发](sessions/2026-11-24_07_m1_t4.md)
- [2026-11-24 M1-T3 合成数据源](sessions/2026-11-24_06_m1_t3.md)
- [2026-11-24 M1-T2 环形缓存](sessions/2026-11-24_05_m1_t2.md)
- [2026-11-24 M1-T1 时间基准 + boot_id](sessions/2026-11-24_04_m1_t1.md)
- [2026-11-24 M1-T0 工程脚手架](sessions/2026-11-24_03_m1_t0.md)
- [2026-11-24 安装 Git 并接管版本库](sessions/2026-11-24_02_git_install.md)
- [2026-11-24 M0 硬件接入：烧录/串口/断点/复位/长稳](sessions/2026-11-24_01_m0_hardware.md)
- [2026-11-23 M0 最小固件](sessions/2026-11-23_02_m0_bringup.md)｜[2026-11-23 环境准备](sessions/2026-11-23_01_setup.md)
- 测量原始数据：[M0 串口/目标检查/Keil 截图](measurements/2026-11-24_M0_serial/README.md)｜
  [M1-T1 时间基准/boot_id](measurements/2026-11-24_M1_T1_timebase/README.md)｜
  [M1-T2 环形缓存自检](measurements/2026-11-24_M1_T2_ring/README.md)｜
  [M1-T3 合成源统计](measurements/2026-11-24_M1_T3_synth/README.md)｜
  [M1-T4 事件窗口/触发](measurements/2026-11-24_M1_T4_window/README.md)｜
  [M1-T5 帧导出/解析](measurements/2026-11-25_M1_T5_frame/README.md)｜
  [M1-T6 主机工具 10 帧](measurements/2026-11-25_M1_T6_host_tool/README.md)｜
  [M1-T7 A1–A8 验收](measurements/2026-11-25_M1_T7_acceptance/README.md)｜
  [B1 按键诊断与修复](measurements/2026-11-25_B1_button_diag/README.md)
- 版本管理：[docs/VERSIONING.md](../docs/VERSIONING.md)
- 决策：[ADR-0001 H7 包](decisions/ADR-0001_h7_firmware_source_and_version.md)｜[ADR-0002 AC6](decisions/ADR-0002_keil_ac6_forced.md)｜[ADR-0003 时钟/供电/内存](decisions/ADR-0003_clock_power_memory_m0.md)｜[ADR-0004 版本管理](decisions/ADR-0004_milestone_versioning.md)｜[ADR-0005 改名](decisions/ADR-0005_rename_to_h723_event_recorder.md)｜[ADR-0006 pyocd 验证](decisions/ADR-0006_pyocd_verification.md)｜[ADR-0007 BSP 定时器初始化](decisions/ADR-0007_timer_init_in_bsp.md)｜[ADR-0008 M1 单线程/阻塞导出](decisions/ADR-0008_m1_single_thread_blocking_export.md)
- 问题：[ISSUE-0001 无 git（已关闭）](issues/ISSUE-0001_no_git_binary.md)｜[ISSUE-0002 硬件验收（已关闭）](issues/ISSUE-0002_board_not_connected.md)｜[ISSUE-0003 固件包不完整（基本解决）](issues/ISSUE-0003_h7_package_incomplete.md)｜[ISSUE-0004 下载后不自动运行](issues/ISSUE-0004_keil_cli_flash_no_autorun.md)｜[ISSUE-0005 soak 计数差异](issues/ISSUE-0005_soak_tick_rate_discrepancy.md)｜[ISSUE-0006 B1 按键极性（已关闭）](issues/ISSUE-0006_b1_button_not_connected.md)｜[ISSUE-0007 cpu 指标异常（开放）](issues/ISSUE-0007_cpu_metric_anomaly.md)
