# H723 Event Recorder
STM32H723 多传感器事件记录与故障诊断终端。
项目根目录：`<repo>`（本机路径不写入仓库）
建立日期：2026-11-23。当前状态：**M1/M2/M3 完成**（tag `m1`/`m2`/`m3`，均已验收归档）；
M3：FreeRTOS + lwIP TCP 事件帧，100M/FD、ping 100/100、TCP 10/10、断连/慢消费者/10 min soak 通过；
release `records/releases/M3_2026-11-28/`；**M4-T0A 完成（板上回归部分）**：source 抽象/协议 v2 草案，
构建 0/0、主机 14/14、烧录 OK、240 Hz、UART 1/1；网络回归待 USB Ethernet 适配器接回；
主 IMU660RC/LSM6DSV16XTR、第二 IMU660RB/LSM6DSRTR 等货；下一步 T0B。

## 仓库/许可
- GitHub（**Private**）：<https://github.com/jialewang705-arch/H732_EventRecoder>
- 原创代码/文档：`LICENSE`（MIT）；第三方：`THIRD_PARTY.md`
- 过程记录含本机路径/截图，公开前见 `docs/REPO_POLICY.md`

**从这里开始：[START_HERE.md](START_HERE.md)。新AI窗口先读 [AI_HANDOFF.md](AI_HANDOFF.md) 和 [AGENTS.md](AGENTS.md)。**

## 当前能做什么
`firmware/h723_event_recorder`（固件 0.6.0）在 NUCLEO-H723ZG 上实现：

- 240 Hz 合成数据源（TIM6 直接寄存器，实测 239.982 Hz）→ 96 KiB 环形缓存（4096×24 B，覆盖最旧）；
- TIM2 1 MHz 自由运行 + 溢出扩展的 64 位微秒时间戳；boot_id（RTC 备份寄存器 + UID）；
- 事件窗口：触发前 2 s + 后 2 s（480+480=960 条），状态机 ARMED → COLLECT_POST → READY；
- 触发：UART `'T'`（物理验证）或板载 **B1 按键**（高电平有效；0.6.2 修复极性后已实测可触发）；
- 导出：USART3 二进制帧（44 B 头 + 960×24 B + CRC32，CRC-32/MPEG-2），约 2.01 s 阻塞；
- 主机工具：自动触发/接收/独立 CRC 校验/六轴模式校验/报告（`host_tools/`）。

已验证（详见 [M1 验收报告](records/acceptance/2026-11-25_M1_acceptance.md)）：
10 分钟长稳 avg **239.98196 Hz**、环覆盖关系 0 违反、10 帧全 960 条、坏帧可拒绝、
3 次复位后 event_id 从 1 开始、AXI SRAM 余量 204,344 B；构建 **0 error 0 warning**、
hex 可重复构建（SHA256 `2DC25926…36AC`）。
硬件：`NUCLEO-H723ZG`（贴纸 `NUH723ZG$AT2`，丝印 `MB1364E` = `MB1364-H723ZG-E01`），
板载 STLINK-V3（固件 `V3J17M10B6S1`，未升级），VCP = COM5。

M1 已知限制：导出阻塞约 2.01 s、无 ACK/重传、数据为 synthetic、32 位 seq 回绕未处理。
**B1 按键**：tag `m1` 的 0.6.0 固件极性配反（按了没反应），已在 master 0.6.2 修复（高有效+上升沿），
实测可触发 `EVT trig=1`；细节见 ISSUE-0006 与 `records/measurements/2026-11-25_B1_button_diag/`。

## 导航
- [M1 验收报告](records/acceptance/2026-11-25_M1_acceptance.md)：A1–A8 目标 vs 实测、证据索引。
- [M1 帧协议 v1](docs/PROTOCOL_M1.md)：头/样本/flags/CRC/限制（已冻结）。
- [主机工具说明](docs/HOST_TOOL.md)：数据流、report 字段、失败定位顺序。
- [M1 计划与进度](docs/M1_PLAN.md)：T0–T8 任务、验收标准、实施总结。
- [M2 计划（草案）](docs/M2_PLAN.md)：RTOS 任务/队列/内存预算、M2-A1–A8 验收、风险与待确认项。
- [构建说明](docs/BUILD.md)：依赖版本/来源、CubeMX 无界面生成、AC6 补丁、构建命令、失败定位。
- [版本与里程碑管理](docs/VERSIONING.md)：单工程演进、里程碑 tag 命名、release 归档规则。
- [环境核验](docs/ENVIRONMENT.md)：实际路径、版本、缺项、证据边界。
- [当前状态](records/STATUS.md)：完成项、阻塞项和唯一下一步。
- [阶段计划](docs/MILESTONES.md)：M0→M6 的闸门。
- [首次任务单](docs/FIRST_SESSION.md)：A/B 段均已完成。
- [M0 构建证据](records/build/2026-11-23_M0_evidence.md)｜[M0 固件归档](records/releases/M0_2026-11-23/README.md)
- [M1 固件归档](records/releases/M1_2026-11-25/README.md)：hex/map 与 SHA256。
- [需求与边界](docs/REQUIREMENTS.md)｜[架构草案](docs/ARCHITECTURE.md)｜[协议草案](docs/PROTOCOL_DRAFT.md)
- [硬件核验](hardware/BOARD_CHECKLIST.md)｜[资料来源](references/README.md)
- [记录规则](records/README.md)｜[第三方依赖](third_party/README.md)

## 目录
```text
H723_EventRecorder/
  README.md / START_HERE.md / AI_HANDOFF.md / AGENTS.md
  docs/                    需求、架构、环境、里程碑、BUILD、PROTOCOL_M1、HOST_TOOL、M1_PLAN
  firmware/
    h723_event_recorder/   CubeMX 工程（.ioc / Src / Inc / MDK-ARM）
      Drivers/             固件包复制件，可由固件包重生成，不进 git
    app/                   纯 C：event_record / ring_buffer / event_window / synth_source / app_m1
    protocol/              crc32 / frame（M1 帧编解码）
    bsp/                   timebase / boot_id / tim6_sample / button（直接寄存器初始化）
    drivers_adapter/       后续真实传感器适配预留
  host_tools/              主机采集/解析/统计工具（m1_host_tool.py 等）
  tests/host/              主机纯 C 单元测试（12 步，MinGW gcc）
  tests/target/ tests/scenarios/   后续板端/场景测试预留
  tools/                   build_firmware.cmd / set_ac6.ps1 / sync_keil_sources.ps1 / cubemx_gen.txt
  hardware/                板号、接线、跳帽和照片
  references/              ST 原厂 PDF、规划副本、板数据库 .ioc 参考
  records/
    STATUS.md
    acceptance/            验收报告（M1）
    sessions/ decisions/ issues/ measurements/ releases/
    environment/ build/ templates/
  third_party/             后续依赖、版本和许可
```

现有D盘练习工程、研究项目和固件仓库保持原位置。本目录为独立新项目，英文路径便于工具链使用。
项目根已建立 **git 仓库**（.git 在项目内，未初始化 D:\Embedded 或其他目录）。
**Git 已安装**（2026-11-24）：PortableGit 2.56.1 位于 `D:\Tools\PortableGit`，已加入用户 PATH；
里程碑 tag：`m0-build-only` → `m0` → **`m1`**（annotated，指向 M1 验收/归档提交）。
`.gitignore` 已排除 `firmware/**/Drivers/`（61 MB，可由固件包重生成）、Keil 构建输出和厂商 PDF。
