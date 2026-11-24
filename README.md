# H723 Event Recorder
STM32H723 多传感器事件记录与故障诊断终端。
项目根目录：D:\Embedded\Projects\H723_EventRecorder
建立日期：2026-11-23。当前状态：**M0 完成**（可重复构建、可烧录调试、能观察运行结果：LED 1 Hz + USART3 日志），
下一步 M1（软件数据源 + 有限事件窗口）。

**从这里开始：[START_HERE.md](START_HERE.md)。新AI窗口先读 [AI_HANDOFF.md](AI_HANDOFF.md) 和 [AGENTS.md](AGENTS.md)。**

## 当前能做什么
`firmware/h723_event_recorder` 是 NUCLEO-H723ZG 上的最小固件（LD1 1 Hz 心跳 + USART3 115200 日志）。
已实机验证：AC6.23 构建（0 error 0 warning）、烧录校验（`Programming Done / Verify OK`）、
串口启动横幅与递增计数、SWD 与 Keil GUI 断点命中、物理 RESET ×3、10 分钟连续运行无复位。
构建可重复（hex SHA256 `368D4383…F811`，两次 clean rebuild 一致）。
硬件：`NUCLEO-H723ZG`（贴纸 `NUH723ZG$AT2`，丝印 `MB1364E` = `MB1364-H723ZG-E01`），
板载 STLINK-V3（固件 `V3J17M10B6S1`，未升级），VCP = COM5。
H7 固件包（V1.12.1）与 Keil H7 DFP（4.1.3）已补齐；AC5 无许可，工程固定用 AC6（脚本自动切换）。

下一步：接板后按 [M0 硬件验收清单](records/issues/ISSUE-0002_board_not_connected.md) 完成下载/断点/LED/串口/复位重复性，
M0 才算真正完成，然后进入 M1（软件数据源 + 有限事件窗口）。

## 导航
- [构建说明](docs/BUILD.md)：依赖版本/来源、CubeMX 无界面生成、AC6 补丁、构建命令、失败定位。
- [M1 计划（草案）](docs/M1_PLAN.md)：软件数据源 + 有限事件窗口的架构、任务分解、验收标准。
- [版本与里程碑管理](docs/VERSIONING.md)：单工程演进、里程碑 tag 命名、release 归档规则。
- [环境核验](docs/ENVIRONMENT.md)：实际路径、版本、缺项、证据边界。
- [当前状态](records/STATUS.md)：完成项、阻塞项和唯一下一步。
- [阶段计划](docs/MILESTONES.md)：先完成M0，不直接实现所有功能。
- [首次任务单](docs/FIRST_SESSION.md)：只用H723的第一阶段（A 段已完成，B 段待硬件）。
- [M0 构建证据](records/build/2026-11-23_M0_evidence.md)：日志/尺寸/哈希/链接布局。
- [M0 固件归档](records/releases/M0_2026-11-23/README.md)：hex/map 与 SHA256。
- [需求与边界](docs/REQUIREMENTS.md)：实用场景、验收目标和不可宣称项。
- [架构草案](docs/ARCHITECTURE.md)：组件边界与数据所有权，尚待实测。
- [协议草案](docs/PROTOCOL_DRAFT.md)：版本、时钟、序号与数据来源标识。
- [硬件核验](hardware/BOARD_CHECKLIST.md)：实物接入前的检查。
- [资料来源](references/README.md)：复制文件与原资料的关系。
- [记录规则](records/README.md)：会话、决策、问题、测量与发布。
- [第三方依赖](third_party/README.md)：当前未引入依赖源码。

## 目录
```text
H723_EventRecorder/
  README.md / START_HERE.md / AI_HANDOFF.md / AGENTS.md
  docs/                    需求、架构、环境、里程碑、首次任务、BUILD.md
  firmware/
    h723_event_recorder/            CubeMX 生成的最小工程（.ioc / Src / Inc / MDK-ARM）
      Drivers/             固件包复制件，可由固件包重生成，不进 git
    app/ bsp/ drivers_adapter/ protocol/   后续模块边界预留（暂无代码）
  host_tools/              P1最小接收/解析辅助工具，非完整P2
  tests/host/              主机侧纯逻辑测试
  tests/target/            板端测试
  tests/scenarios/         场景、输入和预期结果
  tools/                   set_ac6.ps1 / build_firmware.cmd / cubemx_gen.txt
  hardware/                板号、接线、跳帽和照片
    photos/ wiring/
  references/
    hardware/              10份ST原厂PDF和3张关键电路图
    planning/              前期5份规划副本
    opensource/            4份版本/README参考
    cubemx/                板数据库.ioc参考，不能当已生成工程
  records/
    STATUS.md
    environment/           环境清单、复制校验、编译器检查
    sessions/ decisions/ issues/ measurements/ releases/
    templates/
  third_party/             后续依赖、版本和许可
```

现有D盘练习工程、研究项目和固件仓库保持原位置。本目录为独立新项目，英文路径便于工具链使用。
项目根已建立 **git 仓库**（.git 在项目内，未初始化 D:\Embedded 或其他目录）。
**Git 已安装**（2026-11-24）：PortableGit 2.56.1 位于 `D:\Tools\PortableGit`，已加入用户 PATH，
新终端可直接使用 `git`；仓库历史与 `m0`/`m0-build-only` tag 均可用真实 git 查看。
`.gitignore` 已排除 `firmware/**/Drivers/`（61 MB，可由固件包重生成）、Keil 构建输出和厂商 PDF。
