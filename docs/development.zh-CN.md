# 开发

[English](development.md)

## 仓库结构

```text
cmd/agent-usage-usb/    Host 程序，读取 ccusage 并写入串口帧
include/                固件头文件
src/                    ESP32 固件源码
scripts/                PlatformIO 辅助脚本
docs/                   用户和维护者文档
.github/workflows/      CI 和 tag 发布自动化
```

## Host 程序

Host 程序使用 Go 编写，依赖尽量少，方便打包为单文件二进制。

常用命令：

```bash
cd cmd/agent-usage-usb
go test ./...
go build -o agent-usage-usb .
./agent-usage-usb -list-ports
./agent-usage-usb -once
```

发布后也可以用 Go 安装：

```bash
go install github.com/javen-yan/agent-usage-usb/cmd/agent-usage-usb@latest
```

## 固件

固件使用：

- PlatformIO
- ESP32 Arduino framework
- LovyanGFX

编译：

```bash
pio run -e lcd_st7789
```

## UI 说明

屏幕尺寸小，而且串口数据更新频繁，所以页面刷新应尽量避免整屏重绘。推荐做法是：页面框架只画一次，数据区域按 dirty region 局部刷新。

当前 UI 包含：

- 首页
- Agent 详情
- Token 指标
- 系统诊断

## 协议兼容

串口帧应尽量保持基于文本行，且保持向后兼容。如果新增字段，优先追加字段，并让固件解析器能容忍缺失字段。
