# Repository Policy / 仓库使用说明

## 1. 当前可见性

- GitHub：<https://github.com/jialewang705-arch/H732_EventRecoder>
- 当前为 **Private**（2026-11-28 由 public 改为 private；
  因为 `records/` 含本机路径、用户名截图等过程材料）。
- tag `m0`/`m0-build-only`/`m1`/`m2`/`m3`；默认分支 `main`。

## 2. 数据与隐私

`records/` 是工程过程证据，包含：

- Windows 本机路径（如 `D:\Embedded\Projects\...`、`C:\Users\...`）、用户名；
- 串口/网络原始日志、板卡/原理图照片、调试截图；
- 这些是**证据**，不是运行时数据。

**如果以后要改回 Public：**
1. 不能只做一个“清理提交”，因为旧提交仍包含路径/截图；
2. 需要 **重写 git 历史**（如 `git filter-repo`）或从当前工作树创建一个**新的干净仓库**；
3. 建议先复制一份私有归档，再在新仓库中放“代码 + 必要文档 + 已脱敏的验收报告”；
4. 不要公开任何账户凭据、代理配置、许可证密钥。

## 3. 第三方依赖

`Drivers/`、`Middlewares/`、供应商 PDF/图片、Keil 输出目录被 `.gitignore` 排除：

- 新克隆无法直接构建；按 `docs/BUILD.md`、`tools/setup_m3_deps.ps1`、
  `tools/setup_freertos.ps1` 从 STM32CubeH7 V1.12.1 恢复；
- 第三方许可见根目录 `THIRD_PARTY.md`；
- `.hex`/`.map` 在 `records/releases/` 中，含第三方编译结果，再分发需保留声明。

## 4. 凭据

- 不提交 token、密码、私钥、GitHub OAuth 凭据；
- 本机 `git config --local http.proxy`/credential helper 只在本机 `.git/config`，
  不在仓库中；
- 如果发现误提交，先撤销可见性并轮换凭据，再清理历史。
