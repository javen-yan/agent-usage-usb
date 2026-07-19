# Development

[简体中文](development.zh-CN.md)

## Repository Layout

```text
cmd/agent-usage-usb/    Host app that reads ccusage and writes serial frames
include/                Firmware headers
src/                    ESP32 firmware sources
scripts/                PlatformIO helper scripts
docs/                   User and maintainer documentation
.github/workflows/      CI and tag release automation
```

## Host App

The host app is written in Go and intentionally has a small dependency surface.

Useful commands:

```bash
cd cmd/agent-usage-usb
go test ./...
go build -o agent-usage-usb .
./agent-usage-usb -list-ports
./agent-usage-usb -once
```

Install from GitHub after a release:

```bash
go install github.com/javen-yan/agent-usage-usb/cmd/agent-usage-usb@latest
```

## Firmware

The firmware uses:

- PlatformIO
- Arduino framework for ESP32
- LovyanGFX

Build:

```bash
pio run -e lcd_st7789
```

## UI Notes

The display is small and serial updates are frequent, so pages should avoid full-screen redraws during data refresh. Prefer static page frames plus small dirty regions.

The current UI uses:

- Dashboard
- Agent detail
- Token metrics
- System diagnostics

## Protocol Compatibility

Keep serial frames line-based and backward-compatible where possible. If a new field is added, append it before agent pairs or make the parser tolerate missing fields.
