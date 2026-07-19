# Setup

[简体中文](setup.zh-CN.md)

## Ordinary Users

You do not need Go or Python if you use a prebuilt release.

Required:

- `ccusage`
- USB serial driver if your OS does not already recognize the board
- `agent-usage-usb` release binary

Install `ccusage`:

```bash
npm install -g ccusage
```

## macOS

List ports:

```bash
./agent-usage-usb -list-ports
```

Create config:

```bash
./agent-usage-usb -init-config
```

Edit:

```env
port=/dev/cu.usbserial-120
baud=115200
interval=2s
window=CYCLE
```

Run:

```bash
./agent-usage-usb
```

## Windows

Install the CH340/CH341 driver if the device is not visible in Device Manager.

List ports:

```powershell
.\agent-usage-usb.exe -list-ports
```

Create config:

```powershell
.\agent-usage-usb.exe -init-config
```

Edit `%APPDATA%\AgentDeck\config.env`:

```env
port=COM3
baud=115200
interval=2s
window=CYCLE
```

Run:

```powershell
.\agent-usage-usb.exe
```

## Linux

Typical port:

```text
/dev/ttyUSB0
```

You may need serial device permissions:

```bash
sudo usermod -aG dialout "$USER"
```

Log out and back in after changing group membership.

## Developers

Host app:

```bash
cd cmd/agent-usage-usb
go build -o agent-usage-usb .
```

Or:

```bash
go install github.com/javen-yan/agent-usage-usb/cmd/agent-usage-usb@latest
```

Firmware:

```bash
pio run -e lcd_st7789
pio run -e lcd_st7789 -t upload --upload-port /dev/cu.usbserial-120
```
