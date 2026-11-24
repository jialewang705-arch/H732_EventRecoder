# 版本与里程碑管理

日期：2026-11-23｜适用范围：本项目全部代码与记录

回答一个具体问题：**"M0 要不要单独一个文件夹？还是用 git 的 tag 标记不同进度？"**
这两件事不是二选一：**文件夹是"工程放在哪"，tag 是"历史快照叫什么"**。本项目的规定如下。

## 1. 四个概念先分清

| 概念 | 在本项目里是什么 | 例子 |
|---|---|---|
| commit（提交） | 一次可编译的工作快照，含源码/配置/记录 | `M0: NUCLEO-H723ZG minimal firmware builds and links` |
| **tag（标签）** | 给某个 commit 起的**永久别名**，用来标里程碑闸门 | `m0-build-only`、`m0`、`m1` |
| branch（分支） | 一条开发线；只给**有风险的实验**开 | `exp/550mhz` |
| 构建归档目录 | 冻结的 hex/map/证据文件，脱离 git 也能看 | `records/releases/M0_2026-11-23/` |
| 工程目录 | 真正能构建的 CubeMX 工程 | `firmware/h723_event_recorder/` |

## 2. 决定：一个工程目录持续演进，里程碑靠 tag 标记

**不**为每个里程碑复制一份工程（不建 `M0_Bringup/`、`M1_EventWindow/`、`M2_RTOS/` 这类里程碑目录）。

理由（按重要性）：
1. CubeMX 工程是"重"的：`Drivers/` 约 61 MB、`.ioc` + `MDK-ARM` 一套文件。复制一次就多一份
   会漂移的副本；改一个 bug 要同步 N 份。
2. 里程碑是**同一产品的演进**，不是并行变体。git 已经保存了每个历史快照，
   `git checkout <tag>` 就能回到任意里程碑重新构建，没必要物理复制。
3. 面试/报告时最怕"哪份是真的"：单工程 + tag + `records/releases/` 只有一个主线，讲得清。
4. 真正需要"冻结对照"时，用 tag（可重建）+ release 归档（可直接看）就够了，不需要目录。

**唯一的例外**：将来如果真的要**并行维护两套差异很大的固件**（例如"裸机版"和"RTOS 版"同时给面试演示），
才考虑 `firmware/legacy/…` 这样的归档目录；届时另写 ADR，不提前建。

## 3. tag 什么时候打、怎么命名

**只在"闸门通过"时打 tag**，不是每个 commit 都打。

| tag | 含义 | 时机 |
|---|---|---|
| `m0-build-only` | M0 只完成主机侧：代码生成+编译+链接+可重复构建 | 2026-11-23（已打） |
| `m0` | M0 完整通过：**烧录、断点、LED、串口、复位重复性、10 分钟运行**都有证据 | 2026-11-24（已打，硬件验收通过） |
| `m1`、`m2`… | 对应 `docs/MILESTONES.md` 的闸门全部有证据 | 各里程碑结束时 |

规则：
- 用 **annotated tag**（带说明、作者、日期），说明里写清"这个闸门验了什么、hex SHA256、证据路径"。
- **不移动、不覆盖**已打的 tag。硬件验收通过后，不是把 `m0-build-only` 改名成 `m0`，
  而是在**新增验收证据的那次提交**上新建 `m0`。这样"什么时候只到构建、什么时候真通过"可追溯。
- 命名统一小写 `m<N>`，实验分支用 `exp/<主题>`，不用 tag 当分支。

## 4. release 归档目录与 tag 的关系

- `records/releases/<里程碑>_<日期>/`：放 **hex / map / README（含 SHA256、工具版本、验证状态）**。
  这是给人看、给报告引用的"成品"；不需要 git 也能打开。
- tag 指向的 commit 里包含源码 + 同一份 release 说明，因此 **tag + release 目录 = 可重建 + 可展示**。
- 二进制不重复塞进每个 commit；只在该里程碑的 release 目录放一次（M0 已放 hex+map）。

## 5. 日常操作（装好 Git 后）

```bat
git tag -l                          :: 看有哪些里程碑
git log --oneline --decorate -10    :: 看提交与 tag 对应关系
git tag -a m0 -m "M0 hardware verified: LED 1Hz, USART3 boot banner + tick, reset x3, 10min; hex <sha256>"
git show m0                         :: 看该里程碑的说明与改动
git checkout m0-build-only          :: 回到 M0 只构建的状态（detached HEAD）
tools\build_firmware.cmd                  :: 重新构建该里程碑做对照
git switch -                        :: 回到主线
```

注意：
- 回到旧 tag（例如 `m0-build-only`）后，工程路径是**当时的** `firmware/M0_Bringup`（2026-11-23 改名前），
  `Drivers/` 不在 git 里（可重生成），需要按 `docs/BUILD.md` 重新生成。
- 工程已在 2026-11-23 改名为 `firmware/h723_event_recorder`（ADR-0005）；改名前后固件二进制哈希一致。
- **Git 已安装**（2026-11-24）：PortableGit `2.56.1` 位于 `D:\Tools\PortableGit`，已加入用户 PATH；
  历史仓库由 dulwich 创建，现由真实 git 接管（`git log`/`tag`/`status` 已验证）。
- 提交身份：仓库内暂用 `user.name "H723 EventRecorder"` / `user.email "baseline@localhost"`；
  用户可用 `git config --global user.name/user.email` 设置真实身份（local 配置会覆盖 global，必要时一并改）。

## 6. 与 STATUS / session 记录的关系

- `records/STATUS.md` 写"现在在哪"（唯一权威的当前状态）。
- `records/sessions/` 写"每次做了什么、证据在哪"。
- tag 写"里程碑闸门在哪个提交上通过"；三者互相引用，不重复维护同一份事实。
- 不要用 tag 名代替状态描述（例如 `m0-build-only` 不能读成"M0 通过"）。

## 7. 何时重新评估

- 需要并行维护差异很大的多套固件时（见 §2 例外）。
- 项目开始对外发布、需要版本号语义（v0.1.0 / v0.2.0）时：在 `m<N>` 之外再加语义化版本号 tag，
  并写进 release README。
