# ISSUE-0001：主机没有 git 可执行文件，版本库改用 Python dulwich 创建

状态：**已关闭（2026-11-24）**——Git 2.56.1 已安装到 D 盘并接管版本库。

## 关闭说明

- 用户要求把 Git 装到 D 盘；当前用户非管理员，因此采用 **PortableGit（免安装）**：
  - 版本：`2.56.1.windows.1`（官方 release `v2.56.1.windows.1`）
  - 位置：`D:\Tools\PortableGit`，`git` 入口 `D:\Tools\PortableGit\cmd\git.exe`
  - 校验：下载文件 SHA-256 与官方 release notes 中的 SHA-256 **完全一致**
    （`9dd04a60…b49c7`）；因 GitHub 直连下载过慢，文件取自清华 TUNA 的 GitHub release 镜像。
  - PATH：仅追加到**用户 PATH**（`HKCU\Environment`），未改系统 PATH、无需管理员。
- 接管验证：`git status` 干净、`git log` 能读 dulwich 时期提交、`git tag -n1` 能读
  `m0`/`m0-build-only` 的 annotated tag；`git fsck` 仅有一个历史遗留的 dangling tag（无害）。
- 身份：仓库内暂用占位 `user.name "H723 EventRecorder"` / `user.email "baseline@localhost"`，
  用户可用 `git config --global user.name/user.email` 改成真实身份。
- 记录：`records/sessions/2026-11-24_02_git_install.md`。

## 历史（2026-11-23，保留不改写）

### 环境

- Windows 11，本会话 2026-11-23；项目 `D:\Embedded\Projects\H723_EventRecorder`
- 全盘常规位置未找到 `git.exe`；`git --version` 报“无法将 git 项识别为 cmdlet”。
- 官方安装包来源 `github.com/git-for-windows/git/releases/...PortableGit-*.7z.exe` 下载被网络重置
  （`curl: (56) Recv failure: Connection was reset`，0 字节，49 s 后断开）。

### 现象与最小复现步骤

1. `git --version` → CommandNotFoundException。
2. `curl -L <PortableGit 官方 release 资产>` → 连接重置，无文件。
3. 对照实验：`raw.githubusercontent.com` / `codeload.github.com` / GitHub API 正常，说明不是整体断网，
   而是 release 资产域名不可达。

### 预期与实际

- 预期：按 `docs/FIRST_SESSION.md` 在项目目录内 `git init` 并做基线提交。
- 实际：没有 git 二进制；无法用官方渠道在本轮安装。

### 已排除的假设及实验

- “GitHub 全站不可用”：否，raw/codeload/API 均可访问。
- “PATH 里未加入但已安装”：否，常见安装目录与 `Program Files` 扫描均无 `git.exe`。
- “用 Codex 自带环境里的 git”：没有可定位的 git.exe，不作为可复现路径。

### 临时处理（历史）

- 用 pip 安装纯 Python 的 `dulwich`（1.2.21）到 DSH 运行时 Python，
  在项目根目录初始化 **标准 git 仓库** 并做基线提交（`.git` 与系统 git 完全兼容）。
- 基线 commit：`dbabdd4397c0e59c86f369443b367db3fa07b3cb`。
- 后续提交/打 tag 也用 dulwich 完成（含 `m0-build-only` 与 `m0`），直到本轮安装 Git。

### 当前假设 / 未解决（历史）

- 用户侧还没有真正的 git 命令行，后续 `commit/push` 需要安装 Git for Windows（或 GitHub Desktop）。
- 本轮没有 `git remote`，不推送到任何托管平台。

### 修复与回归（历史）

- 回归标准：`git status` 干净、`git log` 能看到提交、`git ls-files` 数量与预期一致。
- 该项已于 2026-11-24 完成（见上方“关闭说明”）。
