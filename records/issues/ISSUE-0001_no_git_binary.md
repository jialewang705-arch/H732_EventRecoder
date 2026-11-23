# ISSUE-0001：主机没有 git 可执行文件，版本库改用 Python dulwich 创建

状态：已临时解决待复核（用户装 Git 后应接管）

## 环境

- Windows 11，本会话 2026-11-23；项目 `D:\Embedded\Projects\H723_EventRecorder`
- 全盘常规位置未找到 `git.exe`（`C:\Program Files\Git`、`D:\Git`、Python `shims` 等均无）；
  `git --version` 报“无法将 git 项识别为 cmdlet”。
- 官方安装包来源 `github.com/git-for-windows/git/releases/...PortableGit-*.7z.exe` 下载被网络重置
  （`curl: (56) Recv failure: Connection was reset`，0 字节，49 s 后断开）。

## 现象与最小复现步骤

1. `git --version` → CommandNotFoundException。
2. `curl -L <PortableGit 官方 release 资产>` → 连接重置，无文件。
3. 对照实验：`raw.githubusercontent.com` / `codeload.github.com` / GitHub API 正常，说明不是整体断网，
   而是 release 资产域名（release-assets.githubusercontent.com）不可达。

## 预期与实际

- 预期：按 `docs/FIRST_SESSION.md` 在项目目录内 `git init` 并做基线提交。
- 实际：没有 git 二进制；无法用官方渠道在本轮安装。

## 已排除的假设及实验

- “GitHub 全站不可用”：否，raw/codeload/API 均可访问。
- “PATH 里未加入但已安装”：否，常见安装目录与 `Program Files` 扫描均无 `git.exe`。
- “用 Codex 自带环境里的 git”：没有可定位的 git.exe，不作为可复现路径。

## 当前处理（临时方案）

- 用 pip 安装纯 Python 的 `dulwich`（PyPI 可达，1.2.21）到 DSH 运行时 Python，
  在项目根目录初始化 **标准 git 仓库** 并做基线提交（`.git` 与系统 git 完全兼容）。
  基线 commit：`dbabdd4397c0e59c86f369443b367db3fa07b3cb`（95 个文件，1.2 MiB），
  `.git` 目录约 258 KiB。
- 记录：`.git/config` 里 `user.name/email` 用本地占位值（`H723 EventRecorder baseline <baseline@localhost>`），
  不作为身份声明；用户装好 Git 后可改。
- 构建产物、`Drivers/`、厂商 PDF 已加入 `.gitignore`，提交内容见
  `records/sessions/2026-11-23_02_m0_bringup.md`。

## 当前假设 / 未解决

- 用户侧还没有真正的 git 命令行，后续 `commit/push` 需要安装 Git for Windows（或 GitHub Desktop）。
- 推荐安装步骤（需要用户执行，涉及系统安装）：
  1. 从 `https://git-scm.com/download/win` 下载安装包（若该网络仍被重置，可在能上网的机器下载后拷贝）；
  2. 安装仅勾选“Use Git from Windows Command Prompt”等默认项即可；
  3. `git --version` 验证；在项目根 `git status`、`git log` 应能看到本轮的基线提交。
- 本轮没有 `git remote`，不推送到任何托管平台。

## 修复与回归

- 回归标准：`git status` 干净、`git log` 能看到 `M0: minimal firmware builds and links (AC6)` 提交、
  `git ls-files` 数量与预期一致（不含 Drivers/构建产物）。
- 待用户安装 Git 后由用户或下次会话复核。
