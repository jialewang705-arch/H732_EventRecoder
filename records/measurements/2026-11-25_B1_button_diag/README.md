# B1 按键物理层诊断与修复（2026-11-25）

## 结论

**B1 硬件正常，问题在固件按键极性配置。** 已修复（固件 0.6.2，master），物理按键可触发事件窗口。
ISSUE-0006 关闭。

## 1. 原理图证据（MB1364 page 3 "USER BUTTON"）

`schematic_B1_full.png` / `schematic_B1_crop.png` 显示：

```
PC13 ──SB51──┐
PA0  ──SB58(DNF)──┘
             ├─ C68 100nF → GND
             ├─ R74 330R ── WAKEUP_KEY ── R64 100k → GND
             │                    └── B1 ── VDD
             └── U23 ESDALC6V1-1U2 → GND
```

- B1 把 **WAKEUP_KEY 接到 VDD**（按下 = 高电平），R64 100k 下拉；
- **SB51 把 PC13 接到该节点**；SB58 为 **DNF（未贴）**，PA0 默认不连；
- 所以 B1 是 **高电平有效**，应配 **内部下拉 + EXTI 上升沿**。

## 2. 诊断固件与测量（分支 `diag/b1-button`，commit `1f0fa7f`）

临时固件通过 UART `'B'` 进入 60 s 诊断：把 PC13/PA0 依次配成 **上拉 20s → 下拉 10s → 浮空 10s → 上拉 20s**，
以 µs 级循环采样并打印所有电平边沿与 EXTI 计数。

| 阶段 | 实测（`b1_diag_raw_v2.txt`） | 解释 |
|---|---|---|
| UP-PRESS（内部上拉） | edges=0，exti_delta=0，pc13=1 | 上拉 + 外部 100k 下拉分压后静止已是高电平；按下仍高 → **无边沿**（旧固件失败原因） |
| DOWN（内部下拉） | edges=9，exti_delta=5，pc13 在 0/1 间变化 | 静止低；按下被外部电路拉高 → 边沿（**按键确实连接 PC13**） |
| FLOAT（浮空） | edges=12，exti_delta=6 | 同上，进一步确认连接 |
| UP-PRESS2（上拉） | edges=1，exti_delta=0 | 再次验证上拉阶段不可用 |

诊断 v1（`b1_diag_raw.txt`）也观察到同样规律。

**B2 对照**：按黑色 RESET 后串口出现新的 `BOOT …`（`b2_reset_control_raw2.txt`），说明用户按键操作与板子响应正常。

## 3. 修复（固件 0.6.2）

`firmware/bsp/button.c`：
- PC13/PA0 改为 **输入 + 内部下拉**（外部已有 100k 下拉）；
- EXTI 改为 **上升沿**（RTSR1 置位、FTSR1 清零）；
- `button_is_down()` 改为高电平有效。

`main.c` 版本号 `0.6.2`。构建 0 错误 0 警告；hex 73,340 B，
SHA256 `3705F9DE5A0002806FB7F320C889831998FF13B11B31D6B92A1D63C03EBC66C8`。

## 4. 修复后物理按键验证（`b1_fixed_button_test_raw.bin`）

用户按 B1 1~2 次，串口实测：

```
EVT trig=1 pre=480 post=480 total=960 first=2447 last=3406 lat=2009000us trunc=0 lost=0 ign=1 n=1
EXPORT bytes=23088 crc=0x9760BEFE dur=2013392us
EVT trig=1 … n=2
EVT trig=1 … n=3
```

- `trig=1` = 按键来源（`FRAME_FLAG_TRIG_BUTTON`）；
- 每帧 960 条，`pre/post=480`，延迟约 2.0 s；
- 主机解析：2 帧完整通过（`frame[1]` CRC `0xDA5C0732`、`frame[2]` `0x4DC699C6`，seq/ts 均通过）；
  另有一帧是抓包从导出中途开始造成的截断（frame[0]），非设备问题；
- SRC 统计行 `btn=1/3/6/8`、`pc13` 随按压变化，进一步确认。

## 5. 文件

| 文件 | 内容 |
|---|---|
| `schematic_B1_full.png` / `schematic_B1_crop.png` / `schematic_page3_full.png` | MB1364 USER BUTTON 原理图（含 SB51/SB58/R64/R74/C68/B1） |
| `b1_diag_raw.txt` / `b1_diag_raw_v2.txt` | 诊断固件串口原始输出（各阶段/边沿） |
| `b2_reset_control_raw.txt` / `b2_reset_control_raw2.txt` | B2 复位对照 |
| `b1_fixed_button_test_raw.bin` | 修复后物理按键抓包（文本+帧） |
| `b1_fixed_frame.bin` / `b1_fixed_summary.json` / `b1_fixed_parse.txt` | 修复后帧解析结果 |

## 6. 备注/限制

- 诊断固件只存在于分支 `diag/b1-button`（commit `1f0fa7f`），未合入 master；master 只含正式修复。
- B2 抓包里出现多次 BOOT（按键/抓包时序造成），仅作“按 B2 能复位”的定性对照，不做计数结论。
- M1 验收（tag `m1`）使用 UART `'T'` 触发，结论不受本问题影响；按键修复是 M1 之后的增强。
