# Hardware

[简体中文](hardware.zh-CN.md)

## Tested Board

- LCDWiki ESP32-32E 2.8-inch TFT board
- Display: ST7789, 240x320 RGB
- Touch: XPT2046
- USB serial: CH340/CH341

The firmware is currently tuned for portrait `240x320`.

## Display Pins

| Signal | GPIO |
| --- | ---: |
| MISO | 12 |
| MOSI | 13 |
| SCLK | 14 |
| LCD CS | 15 |
| LCD DC | 2 |
| Backlight | 21 |

## Touch Pins

| Signal | GPIO |
| --- | ---: |
| T_CLK | 25 |
| T_DIN | 32 |
| T_DO | 39 |
| T_CS | 33 |
| T_IRQ | 36 |

## Serial

The board should appear as a USB serial device:

- macOS: `/dev/cu.usbserial-*`
- Windows: `COM*`
- Linux: `/dev/ttyUSB*` or `/dev/ttyACM*`

Run:

```bash
agent-usage-usb -list-ports
```

## Upload Notes

The PlatformIO upload speed is set to `115200` for reliability with CH340/CH341 boards.

```bash
pio run -e lcd_st7789 -t upload --upload-port /dev/cu.usbserial-120
pio run -e lcd_st7789 -t upload --upload-port COM3
```
