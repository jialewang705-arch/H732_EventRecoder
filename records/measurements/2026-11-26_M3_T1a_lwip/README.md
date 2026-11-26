# M3-T1a 测量记录：lwIP 启动 + 静态 IP netif（2026-11-26 11:22）

固件：`0.8.1-rtos-m3t1a`，hex SHA256
`90DC3535A7E392B32DE6DDDA76C5539D423F0D065F94DDF39A4867D5A1A15950`。
板卡：NUCLEO-H723ZG；VCP=COM5；**未接网线**（link down）。

## 文件

| 文件 | 内容 |
|---|---|
| `boot_across_reset_t1a.txt` | reset_and_halt → 开串口 → resume 抓到的 BOOT/NET/HEALTH |
| `map_rtos_t1a.txt` | map 摘录：RW/ROM 区域、gnetif、heap、s_line |

## 结果

```
BOOT H723_EventRecorder M2 fw=0.8.1-rtos-m3t1a boot=0x65020009 bk=1 tbclk=96000000 tb_rc=0
NET init rc=0 ip=192.168.1.50 link=0
HEALTH t=1000 ... ring p=240 ovw=0 isr=240 hz=240 | heap=12624 min=12624 | cpu=4% ...
HEALTH t=2000 ... ring p=480 ... hwm A473 C353 W473 E457 H339 I238 ...
```

- lwIP `tcpip_init` + netif 成功；静态 IP 192.168.1.50；link down（无网线）；
- FreeRTOS heap 空闲 12,624 B（lwIP 线程/队列占用后），min 相同；
- M2 采集 240 Hz 正常，窗口/导出计数无异常。

## 资源

- Code 72,310 / RO 1,258 / RW 248 / ZI 246,644 B；ROM 73,816 B；
- ER_IROM1 0x11F60；RW_IRAM1 0x6234（内部 SRAM）；RW_IRAM2 0x36238（AXI，max 0x50000，余量约 108 KiB）。

## 备注

- 首次 T1a 构建烧录后无串口输出：lwIP `cc.h` 的 `LWIP_PLATFORM_ASSERT` 使用 `printf`，
  拉入 stdio/semihosting，C 启动在 `main()` 前卡在 `_sys_open`。已在 `setup_m3_deps.ps1`
  可复现地把 assert 改为 trap 循环；复验 map 无 `__2printf/_sys_open/_sys_write` 引用。
- link up、ping/ARP、TCP 需要 USB-Ethernet 到货后再测（T1b/T2）。
