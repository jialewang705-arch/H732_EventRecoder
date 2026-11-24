# M1-T4 测量记录：事件窗口 + 触发（2026-11-24 20:43–21:00）

固件：T4 版本（`BOOT … M1 fw=0.5.1`），hex SHA256
`FE5003E98E6788F6A5F294E19F48D1CC7653F9D91AD6B449C416FFB386AB466E`。
板卡：NUCLEO-H723ZG；VCP=COM5 @115200 8N1；烧录日志 `../../build/2026-11-24_m1t4_flash.log`。

## 文件与结果

| 文件 | 内容 | 结果 |
|---|---|---|
| `uart_trigger_capture.txt` | 主机写单字节 `'T'` 触发事件窗口 | ✅ `EVT trig=2 pre=480 post=480 total=960 first=183 last=1142 lat=2007000us trunc=0 lost=0 ign=0 n=1` |
| `button_sim_trigger_capture.txt` | pyocd 写 `EXTI_SWIER1` bit13 模拟按键边沿 | ✅ `EVT trig=1 … first=936 last=1895 lat=2007000us`（EXTI→窗口整条路径） |
| `button_physical_capture.txt` | 用户按 B1 时的串口抓取（150 s） | ❌ 无 EVT（只有 SRC 统计） |
| `button_idr_sampling.txt` | pyocd 采样 PC13 电平 30 s | ❌ 无跳变（PC13=1） |
| `button_idr_sampling2.txt` | 第二次采样 | ❌ 无跳变 |
| `button_pc13_pa0_sampling.txt` | 同时采样 PC13/PA0，2 s 心跳 | ❌ 全程 PC13=1 PA0=0（PA0 未上拉，不可作判据） |
| `button_dualpin_capture.txt` | 双引脚固件抓取（未复位，旧固件在跑） | ❌ 无 btn 字段、无 EVT |
| `dualpin_after_reset.txt` | 复位后确认 0.5.1 运行 | ✅ `btn=0 pc13=1 pa0=1` 诊断字段可见 |
| `button_hold5s_capture.txt` | 用户按住 B1 5 s 的串口抓取（60 s） | ❌ `btn=0 pc13=1 pa0=1` 全程不变 |

## 结论

1. **窗口逻辑与 UART 触发**：物理串口 `'T'` 触发成功，窗口 960 条、延迟 2.007 s、无截断/丢样。
2. **按键 EXTI 中断路径**：软件中断（SWIER line13）能正常产生 `trig=1` 窗口，说明 ISR/NVIC/状态机都对。
3. **物理 B1**：多次按压（含按住 5 s）后 PC13/PA0 电平均无变化、`btn` 始终 0；
   寄存器读回确认 GPIO/EXTI 配置正确 → 判为硬件问题（焊桥/按键），记录 **ISSUE-0006**，不算固件通过项。

## 备注

- 环在测试期间早已绕回（例如 `ovw=71596`），但窗口只读最新 480+480 条，不受影响。
- 触发→READY 的 2.007 s 主要是 post 窗口 2 s + 主循环 10 ms 粒度。
- 物理按键待硬件确认后再补测；UART `'T'` 是 M1 验收的物理触发证据。
