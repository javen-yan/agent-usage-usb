# Contributing

[简体中文](CONTRIBUTING.zh-CN.md)

Thanks for helping improve Agent Usage USB.

## Development Setup

Host app:

```bash
cd cmd/agent-usage-usb
go test ./...
go build -o agent-usage-usb .
```

Firmware:

```bash
pio run -e lcd_st7789
```

## Pull Requests

Before opening a PR:

- Run `gofmt` on Go code.
- Run `go test ./...` in `cmd/agent-usage-usb`.
- Run `pio run -e lcd_st7789`.
- Keep serial protocol changes backward-compatible when possible.
- Include screenshots or photos for visible UI changes.

## UI Rules

The TFT refresh path is sensitive. Avoid full-screen redraws during frequent data updates. Prefer static page frames and small dirty regions.

## Release

Maintainers publish releases by pushing a semantic version tag:

```bash
git tag v0.1.0
git push origin v0.1.0
```
