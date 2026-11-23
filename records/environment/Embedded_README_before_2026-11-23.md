# 嵌入式工程与资料导航

整理日期：2026-11-23。各工程独立保存，开发工具、固件仓库和各工程 Drivers 保持完整。

## 目录

- `Projects/STM32_StdLib/`：25 个标准库练习。
- `Projects/STM32_HAL/`：14 个 CubeMX/HAL 练习。
- `Projects/OLED_Clock/`：2 个 OLED 时钟项目版本。
- `Resources/STM32_Tutorial/`：教程压缩包、39 个有注释参考工程、39 个无注释参考工程及配套工具。
- `Resources/OLED/`：OLED 资料压缩包及取模工具。

## 打开工程

请从下面的新位置打开工程。旧位置的最近打开记录可能失效，需要在 Keil 中重新选择新路径。HAL 工程进行配置时，打开同一工程根目录内的 `.ioc` 文件。

| 分类 | 工程 | Keil 工程入口 |
|---|---|---|
| OLED_Clock | 1-1首页时钟UI | [打开工程](<Projects/OLED_Clock/1-1%E9%A6%96%E9%A1%B5%E6%97%B6%E9%92%9FUI/project1.uvprojx>) |
| OLED_Clock | 1-2时间日期设置 | [打开工程](<Projects/OLED_Clock/1-2%E6%97%B6%E9%97%B4%E6%97%A5%E6%9C%9F%E8%AE%BE%E7%BD%AE/project1.uvprojx>) |
| STM32_HAL | blink | [打开工程](<Projects/STM32_HAL/blink/MDK-ARM/Blink.uvprojx>) |
| STM32_HAL | BreathingLight | [打开工程](<Projects/STM32_HAL/BreathingLight/MDK-ARM/BreathingLight.uvprojx>) |
| STM32_HAL | butten | [打开工程](<Projects/STM32_HAL/butten/MDK-ARM/butten.uvprojx>) |
| STM32_HAL | ClockConfig | [打开工程](<Projects/STM32_HAL/ClockConfig/MDK-ARM/ClockConfig.uvprojx>) |
| STM32_HAL | EncoderTest | [打开工程](<Projects/STM32_HAL/EncoderTest/MDK-ARM/EncoderTest.uvprojx>) |
| STM32_HAL | HCSR04Test | [打开工程](<Projects/STM32_HAL/HCSR04Test/MDK-ARM/HCSR04Test.uvprojx>) |
| STM32_HAL | I2C_test | [打开工程](<Projects/STM32_HAL/I2C_test/MDK-ARM/I2C_test.uvprojx>) |
| STM32_HAL | MyDelay | [打开工程](<Projects/STM32_HAL/MyDelay/MDK-ARM/MyDelay.uvprojx>) |
| STM32_HAL | PWMMeasurement | [打开工程](<Projects/STM32_HAL/PWMMeasurement/MDK-ARM/PWMMeasurement.uvprojx>) |
| STM32_HAL | RegularSingleConversion | [打开工程](<Projects/STM32_HAL/RegularSingleConversion/MDK-ARM/RegularSingleConversion.uvprojx>) |
| STM32_HAL | SimpleUARTTx | [打开工程](<Projects/STM32_HAL/SimpleUARTTx/MDK-ARM/SimpleUARTTx.uvprojx>) |
| STM32_HAL | SimpleUSRTRX | [打开工程](<Projects/STM32_HAL/SimpleUSRTRX/MDK-ARM/SimpleUSRTRX.uvprojx>) |
| STM32_HAL | SPI_test1 | [打开工程](<Projects/STM32_HAL/SPI_test1/MDK-ARM/SPI_test1.uvprojx>) |
| STM32_HAL | UARTRxInterrupt | [打开工程](<Projects/STM32_HAL/UARTRxInterrupt/MDK-ARM/UARTRxInterrupt.uvprojx>) |
| STM32_StdLib | 2-1led闪烁 | [打开工程](<Projects/STM32_StdLib/2-1led%E9%97%AA%E7%83%81/project1.uvprojx>) |
| STM32_StdLib | 3-1蜂鸣器 | [打开工程](<Projects/STM32_StdLib/3-1%E8%9C%82%E9%B8%A3%E5%99%A8/project1.uvprojx>) |
| STM32_StdLib | 3-2按键控制led | [打开工程](<Projects/STM32_StdLib/3-2%E6%8C%89%E9%94%AE%E6%8E%A7%E5%88%B6led/project1.uvprojx>) |
| STM32_StdLib | 3-3光敏传感器控制蜂鸣器 | [打开工程](<Projects/STM32_StdLib/3-3%E5%85%89%E6%95%8F%E4%BC%A0%E6%84%9F%E5%99%A8%E6%8E%A7%E5%88%B6%E8%9C%82%E9%B8%A3%E5%99%A8/project1.uvprojx>) |
| STM32_StdLib | 4-1OLED | [打开工程](<Projects/STM32_StdLib/4-1OLED/project1.uvprojx>) |
| STM32_StdLib | 5-1红外计数 | [打开工程](<Projects/STM32_StdLib/5-1%E7%BA%A2%E5%A4%96%E8%AE%A1%E6%95%B0/project1.uvprojx>) |
| STM32_StdLib | 6-1定时器中断 | [打开工程](<Projects/STM32_StdLib/6-1%E5%AE%9A%E6%97%B6%E5%99%A8%E4%B8%AD%E6%96%AD/project1.uvprojx>) |
| STM32_StdLib | 6-2定时器外部时钟 | [打开工程](<Projects/STM32_StdLib/6-2%E5%AE%9A%E6%97%B6%E5%99%A8%E5%A4%96%E9%83%A8%E6%97%B6%E9%92%9F/project1.uvprojx>) |
| STM32_StdLib | 6-3呼吸灯 | [打开工程](<Projects/STM32_StdLib/6-3%E5%91%BC%E5%90%B8%E7%81%AF/project1.uvprojx>) |
| STM32_StdLib | 6-4PWM舵机驱动 | [打开工程](<Projects/STM32_StdLib/6-4PWM%E8%88%B5%E6%9C%BA%E9%A9%B1%E5%8A%A8/project1.uvprojx>) |
| STM32_StdLib | 6-5PWM驱动直流电机 | [打开工程](<Projects/STM32_StdLib/6-5PWM%E9%A9%B1%E5%8A%A8%E7%9B%B4%E6%B5%81%E7%94%B5%E6%9C%BA/project1.uvprojx>) |
| STM32_StdLib | 6-6输入捕获模式 | [打开工程](<Projects/STM32_StdLib/6-6%E8%BE%93%E5%85%A5%E6%8D%95%E8%8E%B7%E6%A8%A1%E5%BC%8F/project1.uvprojx>) |
| STM32_StdLib | 6-7输入捕获模式占空比 | [打开工程](<Projects/STM32_StdLib/6-7%E8%BE%93%E5%85%A5%E6%8D%95%E8%8E%B7%E6%A8%A1%E5%BC%8F%E5%8D%A0%E7%A9%BA%E6%AF%94/project1.uvprojx>) |
| STM32_StdLib | 6-8编码器接口测速 | [打开工程](<Projects/STM32_StdLib/6-8%E7%BC%96%E7%A0%81%E5%99%A8%E6%8E%A5%E5%8F%A3%E6%B5%8B%E9%80%9F/project1.uvprojx>) |
| STM32_StdLib | 7-1AD单通道 | [打开工程](<Projects/STM32_StdLib/7-1AD%E5%8D%95%E9%80%9A%E9%81%93/project1.uvprojx>) |
| STM32_StdLib | 9-1串口驱动 | [打开工程](<Projects/STM32_StdLib/9-1%E4%B8%B2%E5%8F%A3%E9%A9%B1%E5%8A%A8/project1.uvprojx>) |
| STM32_StdLib | 9-2串口发送接收 | [打开工程](<Projects/STM32_StdLib/9-2%E4%B8%B2%E5%8F%A3%E5%8F%91%E9%80%81%E6%8E%A5%E6%94%B6/project1.uvprojx>) |
| STM32_StdLib | 9-3串口收发HEX数据包 | [打开工程](<Projects/STM32_StdLib/9-3%E4%B8%B2%E5%8F%A3%E6%94%B6%E5%8F%91HEX%E6%95%B0%E6%8D%AE%E5%8C%85/project1.uvprojx>) |
| STM32_StdLib | 9-4串口收发文本数据包 | [打开工程](<Projects/STM32_StdLib/9-4%E4%B8%B2%E5%8F%A3%E6%94%B6%E5%8F%91%E6%96%87%E6%9C%AC%E6%95%B0%E6%8D%AE%E5%8C%85/project1.uvprojx>) |
| STM32_StdLib | 10-1软件I2C读写MPU6050 | [打开工程](<Projects/STM32_StdLib/10-1%E8%BD%AF%E4%BB%B6I2C%E8%AF%BB%E5%86%99MPU6050/project1.uvprojx>) |
| STM32_StdLib | 10-2硬件I2C读写MPU6050 | [打开工程](<Projects/STM32_StdLib/10-2%E7%A1%AC%E4%BB%B6I2C%E8%AF%BB%E5%86%99MPU6050/project1.uvprojx>) |
| STM32_StdLib | 11-1软件SPI读写W25Q64 | [打开工程](<Projects/STM32_StdLib/11-1%E8%BD%AF%E4%BB%B6SPI%E8%AF%BB%E5%86%99W25Q64/project1.uvprojx>) |
| STM32_StdLib | 11-2硬件SPI读写W25Q64 | [打开工程](<Projects/STM32_StdLib/11-2%E7%A1%AC%E4%BB%B6SPI%E8%AF%BB%E5%86%99W25Q64/project1.uvprojx>) |
| STM32_StdLib | 12-1读写备份计数器 | [打开工程](<Projects/STM32_StdLib/12-1%E8%AF%BB%E5%86%99%E5%A4%87%E4%BB%BD%E8%AE%A1%E6%95%B0%E5%99%A8/project1.uvprojx>) |
| STM32_StdLib | 12-2实时时钟 | [打开工程](<Projects/STM32_StdLib/12-2%E5%AE%9E%E6%97%B6%E6%97%B6%E9%92%9F/project1.uvprojx>) |

## 保留与去重说明

OLED 的 7 个重复资料文件（65.50 MiB）已移入回收站，新位置 Resources/OLED 中保留了校验一致的文件及原下载目录中的额外工具。未清空回收站。

两个 OLED 时钟版本均保留。14 份 Drivers 未合并。工具安装位置、固件仓库、Obsidian 知识库均未迁移。

已对迁移前后 23,835 个文件完成内容校验；随后仅修正 27 份 Keil 最近添加路径配置及 1 份断点路径配置，并备份原文件。119 份工程 XML、源码引用和头文件搜索路径检查通过。没有进行编译、烧录或硬件测试。
