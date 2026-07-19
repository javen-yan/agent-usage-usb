# Agent Usage USB

[简体中文](README.zh-CN.md)

Cyberpunk-style USB serial dashboard for local AI coding-agent usage on an ESP32 TFT display.

The host app reads local usage data from [`ccusage`](https://www.npmjs.com/package/ccusage), combines it with host load, memory, and disk stats, then streams compact serial frames to an ESP32-32E 2.8-inch TFT board. The firmware renders a small htop-inspired dashboard with agent activity, detail pages, and touch navigation.

## Screenshots

| Dashboard | Agent detail |
| --- | --- |
| ![Dashboard](docs/images/home.jpg) | ![Agent detail](docs/images/agent-detail.jpg) |

| Token metrics | System load |
| --- | --- |
| ![Token metrics](docs/images/agent-token-metric.jpg) | ![System load](docs/images/system-load.jpg) |

## Features

- USB-only transport. No Wi-Fi, no HTTP server, no bridge service.
- Cross-platform host app: macOS, Windows, Linux.
- Configurable serial port through CLI flags or a config file.
- Agent detection through `ccusage`, with support for Codex, Claude, OpenCode, Gemini, Qwen, Copilot, Amp, Goose, Kimi, Droid, and Trae.
- ESP32 firmware built with PlatformIO, Arduino, and LovyanGFX.
- ST7789 240x320 portrait UI for LCDWiki ESP32-32E 2.8-inch boards.
- GitHub Actions CI and tag-based binary releases.

## What The Percent Means

The agent percentage is relative activity, not official quota remaining.

- `DAY`: today tokens / historical max daily tokens
- `7D`: last 7 days tokens / historical max rolling 7-day tokens
- `ALL`: last 30 days tokens / historical max rolling 30-day tokens

`ccusage` does not expose every provider's official remaining quota in a uniform way, so the UI intentionally labels this as agent activity.

## Quick Start

### 1. Install Runtime Dependency

The prebuilt host binary does not require Go or Python. It only needs `ccusage` and a serial driver.

```bash
npm install -g ccusage
```

Windows users may also need the CH340/CH341 USB serial driver.

### 2. Download Host Binary

Download the binary for your OS from the GitHub Releases page:

- `agent-usage-usb-darwin-arm64.tar.gz`
- `agent-usage-usb-darwin-amd64.tar.gz`
- `agent-usage-usb-linux-amd64.tar.gz`
- `agent-usage-usb-windows-amd64.zip`

### 3. Find Serial Port

```bash
./agent-usage-usb -list-ports
```

Common port names:

- macOS: `/dev/cu.usbserial-*`
- Windows: `COM3`, `COM4`, `COM5`
- Linux: `/dev/ttyUSB0`, `/dev/ttyACM0`

### 4. Create Config

```bash
./agent-usage-usb -init-config
```

Default config path:

- macOS/Linux: `~/.agentdeck/config.env`
- Windows: `%APPDATA%\AgentDeck\config.env`

Example:

```env
port=/dev/cu.usbserial-120
baud=115200
interval=2s
window=CYCLE
```

Windows example:

```env
port=COM3
baud=115200
interval=2s
window=CYCLE
```

### 5. Run

```bash
./agent-usage-usb
```

Or override config from the command line:

```bash
./agent-usage-usb -port COM3 -interval 2s
./agent-usage-usb -port /dev/cu.usbserial-120 -window 7D
```

## Build From Source

Only developers need Go and PlatformIO.

### Host App

```bash
cd cmd/agent-usage-usb
go build -o agent-usage-usb .
./agent-usage-usb -once
```

Or install with Go:

```bash
go install github.com/javen-yan/agent-usage-usb/cmd/agent-usage-usb@latest
```

### Firmware

Install PlatformIO:

```bash
brew install platformio
```

Build:

```bash
pio run -e lcd_st7789
```

Upload:

```bash
pio run -e lcd_st7789 -t upload --upload-port /dev/cu.usbserial-120
pio run -e lcd_st7789 -t upload --upload-port COM3
```

Upload speed is pinned to `115200` because some CH340 boards are unstable at higher upload speeds.

## Touch Navigation

- Top `LOAD/MEM/DISK` region: system diagnostic page
- Agent row: selected agent detail page
- `[AGENT ACTIVITY]` title/tab area: token metrics page
- `< BACK`: return to dashboard

## Serial Protocol

The firmware reads newline-delimited text frames:

```text
$USG,WINDOW,LOAD,MEM,PING,STATUS,DISK,AGENT=VALUE,...
```

Example:

```text
$USG,7D,29,65,0,0,6,CODEX=31,OPENCODE=0
```

See [docs/protocol.md](docs/protocol.md).

## Hardware

This project currently targets the LCDWiki ESP32-32E 2.8-inch TFT board with ST7789 240x320 display and XPT2046 touch.

See [docs/hardware.md](docs/hardware.md).

## Release

Tag a version to build and publish binaries:

```bash
git tag v0.1.0
git push origin v0.1.0
```

The release workflow builds:

- Host binaries for macOS, Windows, and Linux
- Firmware binary for `lcd_st7789`

## License

MIT. See [LICENSE](LICENSE).
