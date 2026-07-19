# 硬件

[English](hardware.md)

## 已测试开发板

- LCDWiki ESP32-32E 2.8 寸 TFT 开发板
- 屏幕：ST7789，240x320 RGB
- 触摸：XPT2046
- USB 串口：CH340/CH341

当前固件按 `240x320` 竖屏调试。

## 屏幕引脚

| 信号 | GPIO |
| --- | ---: |
| MISO | 12 |
| MOSI | 13 |
| SCLK | 14 |
| LCD CS | 15 |
| LCD DC | 2 |
| Backlight | 21 |

## 触摸引脚

| 信号 | GPIO |
| --- | ---: |
| T_CLK | 25 |
| T_DIN | 32 |
| T_DO | 39 |
| T_CS | 33 |
| T_IRQ | 36 |

## 串口

开发板通常会显示成 USB 串口设备：

- macOS：`/dev/cu.usbserial-*`
- Windows：`COM*`
- Linux：`/dev/ttyUSB*` 或 `/dev/ttyACM*`

查看端口：

```bash
agent-usage-usb -list-ports
```

## 烧录说明

PlatformIO 烧录速度设置为 `115200`，这是为了提高 CH340/CH341 开发板的稳定性。

```bash
pio run -e lcd_st7789 -t upload --upload-port /dev/cu.usbserial-120
pio run -e lcd_st7789 -t upload --upload-port COM3
```
