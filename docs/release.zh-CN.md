# 发布流程

[English](release.md)

本仓库通过 Git tag 发布二进制。

## 版本号

使用语义化版本：

```text
v0.1.0
v0.2.0
v1.0.0
```

## 创建 Release

```bash
git tag v0.1.0
git push origin v0.1.0
```

GitHub Actions 会自动：

- 构建并测试 Host 程序
- 使用 PlatformIO 构建固件
- 打包 macOS、Windows、Linux Host 二进制
- 上传固件二进制
- 创建 GitHub Release

## Release 产物

预期产物：

- `agent-usage-usb-darwin-arm64.tar.gz`
- `agent-usage-usb-darwin-amd64.tar.gz`
- `agent-usage-usb-linux-amd64.tar.gz`
- `agent-usage-usb-linux-arm64.tar.gz`
- `agent-usage-usb-windows-amd64.zip`
- `firmware-lcd_st7789.bin`
- `checksums.txt`

## 发布前检查

```bash
cd cmd/agent-usage-usb
go test ./...
go build -o agent-usage-usb .
./agent-usage-usb -once

cd ../..
pio run -e lcd_st7789
```
