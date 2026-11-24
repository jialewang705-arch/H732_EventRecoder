# M1-T0 固件烧录与板上回归（2026-11-24 19:33）

背景：T0 只是在 M0 基础上加了 `firmware/app/app_m1.{h,c}` 空实现并把 `app_m1_init/poll`
接进主循环；本目录验证“烧录后固件行为与 M0 一致、且 app 模块确实被链接/调用”。

- 固件：`firmware/h723_event_recorder`，hex 39,876 B，
  SHA256 `2B1BC1F68E2E46083003780E12D4B80D36B67F025F30FDABEEBF47BE5E760523`
- 板卡：NUCLEO-H723ZG；STLINK-V3；VCP=COM5 @115200 8N1
- 烧录：`UV4 -f …` → `Erase Done. Programming Done. Verify OK.`（日志见下）

## 文件

| 文件 | 内容 |
|---|---|
| `../../build/2026-11-24_m1t0_flash.log` | Keil 烧录日志（`Verify OK`） |
| `after_flash_serial.txt` | 烧录后 pyocd 复位 → COM5 捕获：`tick=4..15` |
| `reset_capture_serial.txt` | 跨复位捕获：复位前 `tick=16..57` → 复位后 `BOOT … fw=0.1.0`（两次，见说明）→ `tick=1..15` |
| `target_check.txt` | pyocd 目标检查：main 断点命中、PB0 采样翻转、核心恢复运行 |

## 结果

1. **烧录/校验**：通过（`Programming Done / Verify OK`，UV4 退出码 0）。
2. **复位后运行**：`reset_capture_serial.txt` 中复位后立即出现
   `BOOT H723_EventRecorder M0 fw=0.1.0` 与 `tick=1..15`，心跳/串口行为与 M0 一致。
3. **断点/调试**：`target_check.txt` → `breakpoint_at_main=True`（main=0x080033F9，
   PC 停在 0x080033F8）、`led_pin_toggles=True`（PB0 采样 `[1,1,0,0,1,1]`）、`core_left_running=True`。
4. **app 模块确实参与编译/链接**：map 中出现
   `main.o(.text.main) refers to app_m1.o(.text.app_m1_init/…)`，即主程序调用 app 层函数；
   代码尺寸由 M0 的 13,298 B 增至 13,322 B，符合“多了 app 模块”的预期。

## 说明/限制

- 第一次烧录后直接开串口只看到 `tick=4..15`：因为打开端口时启动横幅已经发过（USB VCP 未缓存给主机），
  不是固件问题；用“先开串口再复位”的 `reset_capture_serial.txt` 即可捕获 `BOOT`。
- `reset_capture_serial.txt` 里出现 **两次** `BOOT`：`pyocd reset` 会触发两次复位（ADR-0006 已记录），
  不是固件重复启动。
- 本轮未做长时间运行/覆盖策略等 M1 功能验收（T0 本身不含这些功能）；等 T1+ 再测。
