# H723 Event Recorder
STM32H723 多传感器事件记录与故障诊断终端。
项目根目录：D:\Embedded\Projects\H723_EventRecorder
建立日期：2026-11-23。当前状态：**M0 软件部分通过（可构建+可链接），硬件待验证（未连接 ST-LINK）**。

**从这里开始：[START_HERE.md](START_HERE.md)。新AI窗口先读 [AI_HANDOFF.md](AI_HANDOFF.md) 和 [AGENTS.md](AGENTS.md)。**

## 当前能做什么
最小固件 `firmware/h723_event_recorder`（NUCLEO-H723ZG）已用 CubeMX 生成、Arm Compiler 6 编译链接通过：
LD1(PB0) 1 Hz 心跳 + USART3 115200 日志（复位打印启动横幅、之后递增计数）。
两次 clean rebuild 的 hex 哈希一致，说明主机侧构建可重复。
（工程原名 `M0_Bringup`，2026-11-23 改名为 `h723_event_recorder`；改名前后 hex 哈希一致，见 ADR-0005。）
**尚未烧录、未调试、未做 LED/串口实物观测**（本机未检测到 ST-LINK）。
H7 固件包（V1.12.1）与 Keil H7 DFP（4.1.3）已补齐；AC5 无许可，工程固定用 AC6（脚本自动切换）。

下一步：接板后按 [M0 硬件验收清单](records/issues/ISSUE-0002_board_not_connected.md) 完成下载/断点/LED/串口/复位重复性，
M0 才算真正完成，然后进入 M1（软件数据源 + 有限事件窗口）。

## 导航
- [构建说明](docs/BUILD.md)：依赖版本/来源、CubeMX 无界面生成、AC6 补丁、构建命令、失败定位。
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
项目根已建立 **git 仓库**（.git 在项目内，未初始化 D:\Embedded 或其他目录）。注意：本机没有 git 命令行，
本轮仓库是用纯 Python 的 dulwich 创建的标准仓库；日常使用前需安装 Git for Windows
（见 [ISSUE-0001](records/issues/ISSUE-0001_no_git_binary.md)）。
`.gitignore` 已排除 `firmware/**/Drivers/`（61 MB，可由固件包重生成）、Keil 构建输出和厂商 PDF。
