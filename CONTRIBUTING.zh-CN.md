# 贡献指南

[English](CONTRIBUTING.md)

感谢你帮助改进 Agent Usage USB。

## 开发环境

Host 程序：

```bash
cd cmd/agent-usage-usb
go test ./...
go build -o agent-usage-usb .
```

固件：

```bash
pio run -e lcd_st7789
```

## Pull Request

提交 PR 前请确认：

- Go 代码已经运行 `gofmt`。
- 在 `cmd/agent-usage-usb` 中运行过 `go test ./...`。
- 运行过 `pio run -e lcd_st7789`。
- 串口协议变更尽量保持向后兼容。
- 如果修改了 UI 或触摸行为，请附上截图或实拍照片。

## UI 规则

TFT 刷新路径比较敏感。频繁数据更新时避免整屏重绘，优先使用静态框架和局部 dirty region 刷新。

## 发布

维护者通过语义化版本 tag 发布：

```bash
git tag v0.1.0
git push origin v0.1.0
```
