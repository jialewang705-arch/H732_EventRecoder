# 会话记录：2026-11-28_11 — 上传到 GitHub

## 结果

- GitHub 仓库：<https://github.com/jialewang705-arch/H732_EventRecoder>
- 可见性：**Public**（用户提供的仓库；如需私有请在 GitHub Settings 改）
- 默认分支：`main`，HEAD `d867415`（M4 规划提交）
- 已推送 tags：`m0`、`m0-build-only`、`m1`、`m2`、`m3`
- 未推送：本地临时分支 `diag/b1-button`

## 过程/问题

1. 本机 DNS 把 `github.com` 解析到不可达 IP；`api.github.com` 可访问；
2. 通过本机 Clash Verge 代理 `127.0.0.1:7897` 配置
   `git config --local http.proxy/https.proxy` 后连通；
3. 使用 Git Credential Manager 登录 `jialewang705-arch`；主分支/标签 push 成功；
4. 已忽略的 `Drivers/`、`Middlewares/`、供应商 PDF/图片不会上传；
   新克隆需要按 `docs/BUILD.md`/`tools/setup_*` 重新生成依赖。

## 注意

- 仓库是公开的；`records/` 包含本机路径/用户名截图等，若不想公开请尽快改为 Private；
- 仓库名 `H732_EventRecoder` 按用户提供的 URL 使用（拼写与工程名 H723_EventRecorder 不同）；
- `m3` tag 仍指向 `089e00c`，GitHub 上 tag 与本地一致。

## 复现推送

```bat
git remote -v
git branch -M main
git push -u origin main
git push origin --tags
```
