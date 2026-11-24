# ADR-0004：里程碑管理采用"单工程演进 + annotated tag + release 归档"

日期：2026-11-23｜状态：接受

## 背景与限制

- 用户提问：M0 应该单独一个文件夹（`M0_Bringup`），还是用 git 的 tag 标记不同时刻的进度？
- 实际情况：CubeMX + Keil 工程体积大（`Drivers/` 约 61 MB）、`.ioc`/`MDK-ARM` 是一套强耦合文件；
  M0→M6 是同一产品的演进，不是并行变体。
- 硬件尚未验收，M0 目前只到"构建/链接通过"，需要一个能区分"只构建"和"真通过"的标记。
- 本机暂无 git 命令行（ISSUE-0001），但项目根已有标准 git 仓库（dulwich 创建）。

## 备选方案

1. **每个里程碑一个工程目录**（`M0_Bringup/`、`M1_.../`）：
   表面直观，但会重复生成 `Drivers/`（每个 61 MB）、多份 `.ioc`/uvprojx 漂移、改 bug 要同步多份，
   且"哪份是主线"讲不清。**不采用**。
2. **每个里程碑一条长期分支**：分支适合并行开发，不适合"时间上的里程碑"；合并/冲突成本高，
   且旧分支会腐烂。**不采用**（分支只用于有风险的实验）。
3. **单工程 + 里程碑 annotated tag + `records/releases/` 二进制归档**：
   一个主线工程，历史靠 git，闸门靠 tag，成品靠 release 目录。**采用**。
4. **不做任何标记，只靠 session 记录**：无法从代码仓库直接定位"M0 通过时的代码"，
   面试/复现时容易翻旧记录。**不采用**。

## 最终决定及理由

- **一个固件工程目录**：`firmware/M0_Bringup` 就是当前主线工程，后续 M1…M6 在同一工程上继续演进；
  名字里的 `M0` 是历史命名，不代表"只用于 M0"。不在每个里程碑复制工程。
- **里程碑用 annotated tag**：
  - 已在 2026-11-23 打 `m0-build-only`（只完成主机侧构建/链接/可重复构建，硬件未验证）；
  - 硬件验收通过后，在**新增验收证据的提交**上打 `m0`，不移动/不改名旧 tag；
  - 后续 `m1`/`m2`… 同理，tag 说明里写验证项、hex SHA256、证据路径。
- **二进制与证据归档**：`records/releases/<里程碑>_<日期>/` 放 hex/map/README（含 SHA256），
  `records/build/` 放构建日志与中间证据；两者都进入 git（`records/build/` 里的 hex/map/axf 本地副本例外，见 .gitignore）。
- **实验用分支**：例如 `exp/550mhz`、`exp/lwip`；验证通过再合回主线，合不回来就丢弃，不长期保留。
- 规则写进 `docs/VERSIONING.md`；状态仍以 `records/STATUS.md` 为准，tag 不代替状态描述。

## 代价/风险

- 工程名 `M0_Bringup` 会一直带到后续里程碑，命名不够"最终产品"。可选：到 M1 开始时做一次性改名
  （CubeMX 工程改名有成本，需重生成并验证），或保持名字并在 README 说明。**本轮不改名**，
  因为刚验证完的构建不值得为改名重新冒险；M1 开始时再定。
- tag 依赖 git；本机没装 git 时由 dulwich 创建，用户装 Git 后才能日常操作（`git tag -l` 已兼容）。
- 单工程演进意味着历史版本仍在 git 里，但**构建产物**只保留各里程碑 release 的一份；
  中间构建不归档，需要时用 tag 重新构建（可重复构建已由 M0 证明）。

## 验证方法与证据

- 仓库：基线提交 `dbabdd4` + 文档提交；`refs/tags/m0-build-only` 指向文档提交后的 HEAD。
- `docs/VERSIONING.md`（规则）；`records/releases/M0_2026-11-23/`（二进制归档与 SHA256）；
  `records/build/2026-11-23_M0_evidence.md`（构建证据）。
- 装 Git 后的回归：`git tag -l` 应显示 `m0-build-only`；`git show m0-build-only` 能看到说明；
  `git status` 干净（`Drivers/`、构建产物被忽略）。

## 附注（2026-11-24）

Git 已安装（PortableGit 2.56.1 → `D:\Tools\PortableGit`），此前 dulwich 创建的标准仓库已由真实 git
接管；`git log/tag/status` 均验证通过。文中"本机暂无 git 命令行"的描述是历史状态，不再适用。

## 何时重新评估

- 需要同时维护差异很大的两套固件（如裸机演示版 + RTOS 版）时：另立 ADR 决定 `firmware/legacy/` 归档策略。
- 项目对外发布/写简历时：在 `m<N>` 之外增加语义化版本 tag（v0.1.0…），并同步 release 说明。
- ~~M1 开始时：决定是否把工程名从 `M0_Bringup` 改为长期名称~~ → **已提前解决**：
  2026-11-23 同日按用户要求改名为 `firmware/h723_event_recorder`，见 ADR-0005
  （改名前后固件 hex 哈希一致，属纯命名重构）。
