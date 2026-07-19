# Release Process

[简体中文](release.zh-CN.md)

This repository publishes binaries from Git tags.

## Versioning

Use semantic versions:

```text
v0.1.0
v0.2.0
v1.0.0
```

## Create A Release

```bash
git tag v0.1.0
git push origin v0.1.0
```

GitHub Actions will:

- Build and test the host app
- Build firmware with PlatformIO
- Package host binaries for macOS, Windows, and Linux
- Upload the firmware binary
- Create a GitHub Release

## Release Assets

Expected assets:

- `agent-usage-usb-darwin-arm64.tar.gz`
- `agent-usage-usb-darwin-amd64.tar.gz`
- `agent-usage-usb-linux-amd64.tar.gz`
- `agent-usage-usb-linux-arm64.tar.gz`
- `agent-usage-usb-windows-amd64.zip`
- `firmware-lcd_st7789.bin`
- `checksums.txt`

## Pre-Release Checklist

```bash
cd cmd/agent-usage-usb
go test ./...
go build -o agent-usage-usb .
./agent-usage-usb -once

cd ../..
pio run -e lcd_st7789
```
