# 板卡照片查验记录（2026-11-24）

用户提供的板卡俯视照片（手机拍摄，1080x1920 JPEG）已归档：
`hardware/photos/2026-11-24_NUCLEO-H723ZG_top_view.jpg`
SHA256 `EEC75831E828E72CD807245718A50E86E0E552E10A437324475EDECB4FB676F5`

（辨认时用临时裁剪放大图看过贴纸/丝印/ST-LINK 区域，裁剪图未入库，可由原图重新裁出。）

## 从照片可确认的事实

| 项目 | 照片读数 | 与依据核对 |
|---|---|---|
| 产品贴纸 | `NUCLEO-H723ZG` / `NUH723ZG$AT2` | 与 UM2407 §10.2 产品标识一致（AT2 = 纸盒包装版本） |
| PCB 丝印 | **`MB1364E`**（ST logo 旁，旋转印刷） | UM2407 §10.3：NUCLEO-H723ZG 主板 reference 为 `MB1364-H723ZG-E01`（E=PCB 修订，01=装配修订）；本地原理图也是 `H723_MB1364_E01.pdf` |
| MCU | LQFP144 封装、ST logo，位于板中央 | 与 CubeMX 工程器件 `STM32H723ZGTx`（LQFP144）一致 |
| ST-LINK 区域 | 板一端有 ST-LINK 电路 + CN1（Micro-USB）已插线 | 与设备管理器识别到的 STLINK-V3 一致 |
| 指示灯 | 绿色 LED 常亮（LD5，5V/PWR 正常）；红色 LED 亮（LD4，COM tricolor 默认红色） | 与 UM2407 §7.6.1 描述一致，不属于故障指示 |
| 扩展排针 | Zio/Morpho 排针（含 5V/3V3/GND/AVDD/AGND 等丝印）已焊好 | 可用 IKS4A1 扩展，无需改焊 |
| Ethernet | RJ45（CN14）在位，未插网线 | M3 阶段再用 |

## 照片看不到 / 未确认的

- 贴纸上的**序列号行**（`syywwxxxxx`）在这张照片里没有显示；若需要精确序列号需另拍底部/侧面贴纸。
- **跳帽位置**（JP2 供电选择、JP5 1V8/3V3、JP4 IDD）在照片分辨率下不能逐脚确认；
  只能看到 IDD 跳帽区域有跳帽。板子当前在 3V3/USB 供电下工作正常。
- 照片上方有红色/黑色线缆（可能是电源或探头引线），**未确认是否接到板子**；
  若接了外部电源，需按 UM2407 的供电顺序与跳帽配置单独核对（见 `hardware/BOARD_CHECKLIST.md`）。
