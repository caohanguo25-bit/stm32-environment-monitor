# STM32 环境监测终端

在 STM32F103C8T6 上采集光敏模块的模拟输出和 SHT30 温湿度。OLED 和串口显示同一组数据，PC13 板载灯在暗光时报警。

## 接线

| 模块 | STM32 引脚 |
| --- | --- |
| 光敏模块 AO | PA0 |
| SHT30（0x44）和 OLED（0x3C） | 共用 PB6（SCL）和 PB7（SDA） |
| USB-TTL | RXD 接 PA9，TXD 接 PA10，GND 共地 |
| 板载告警灯 | PC13，低电平点亮 |

传感器与显示模块使用 3.3 V 供电和逻辑。OLED 使用 SSD1306 128×64 初始化。

## 构建和运行

1. 用 Keil µVision 打开 [STM32-DEMO.uvproj](USER/STM32-DEMO.uvproj)，选择 ADC-DEMO 目标。验收版使用 ARM Compiler 5.06。
2. 构建后用 ST-LINK 下载到开发板。
3. 使用 115200、8N1 打开 USB-TTL 串口。每轮输出采样序号、光敏毫伏值、告警状态、温度和湿度。

光敏电压达到 2600 mV 进入报警，降到 2300 mV 解除报警。SHT30 的温度和湿度各自通过 CRC 校验后才显示读数。

## 源码

- [main.c](USER/main.c) 负责采集流程、告警和显示。
- [i2c_bus.c](USER/i2c_bus.c) 管理 SHT30 与 OLED 共用的 I²C1。
- [i2c_sht30.c](USER/i2c_sht30.c) 负责测量命令、接收和温湿度解码。
- [oled.c](USER/oled.c) 负责 SSD1306 初始化和文本显示。

工程基于开发板套件例程及 ST 标准外设库和 CMSIS，原有文件中的版权和声明已保留。
