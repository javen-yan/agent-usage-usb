# Agent Usage USB

[English](README.md)

一个运行在 ESP32 TFT 屏幕上的赛博朋克风本地 AI Coding Agent 使用情况看板。它通过 USB Serial 接收主机数据，不需要 Wi-Fi、不需要 HTTP 服务，也不需要额外 bridge。

Host 程序会读取 [`ccusage`](https://www.npmjs.com/package/ccusage) 的本地使用数据，再结合主机负载、内存、磁盘信息，通过紧凑的串口协议发送给 ESP32-32E 2.8 寸 TFT 开发板。固件使用 LovyanGFX 绘制一个类似 htop 的小屏看板，并支持触摸进入详情页。

## 截图

| 首页 | Agent 详情 |
| --- | --- |
| ![首页](docs/images/home.jpg) | ![Agent 详情](docs/images/agent-detail.jpg) |

| Token 指标 | 系统负载 |
| --- | --- |
| ![Token 指标](docs/images/agent-token-metric.jpg) | ![系统负载](docs/images/system-load.jpg) |

## 功能

- 只使用 USB Serial 传输。不包含 Wi-Fi、HTTP server、bridge 服务。
- Host 程序支持 macOS、Windows、Linux。
- 串口端口可通过命令行参数或配置文件设置。
- 通过 `ccusage` 检测 Agent，当前支持 Codex、Claude、OpenCode、Gemini、Qwen、Copilot、Amp、Goose、Kimi、Droid、Trae。
- ESP32 固件基于 PlatformIO、Arduino、LovyanGFX。
- 当前 UI 面向 LCDWiki ESP32-32E 2.8 寸 ST7789 240x320 竖屏。
- 支持 GitHub Actions CI 和基于 tag 的二进制发布。

## 百分比含义

屏幕上的 Agent 百分比表示相对活跃度，不是官方剩余额度。

- `DAY`：今天 token / 历史最高单日 token
- `7D`：最近 7 天 token / 历史最高滚动 7 天 token
- `ALL`：最近 30 天 token / 历史最高滚动 30 天 token

`ccusage` 没有用统一方式暴露所有服务商的官方剩余额度，所以 UI 中用 `AGENT ACTIVITY` 表达相对活跃度，避免误解为额度百分比。

## 快速开始

### 1. 安装运行时依赖

如果直接下载 Release 里的预编译二进制，不需要安装 Go 或 Python。普通用户只需要：

- `ccusage`
- USB 串口驱动
- `agent-usage-usb` 二进制

安装 `ccusage`：

```bash
npm install -g ccusage
```

Windows 用户如果系统没有识别开发板，可能还需要安装 CH340/CH341 驱动。

### 2. 下载 Host 二进制

从 GitHub Releases 下载对应系统的文件：

- `agent-usage-usb-darwin-arm64.tar.gz`
- `agent-usage-usb-darwin-amd64.tar.gz`
- `agent-usage-usb-linux-amd64.tar.gz`
- `agent-usage-usb-windows-amd64.zip`

### 3. 查找串口

```bash
./agent-usage-usb -list-ports
```

常见串口名：

- macOS：`/dev/cu.usbserial-*`
- Windows：`COM3`、`COM4`、`COM5`
- Linux：`/dev/ttyUSB0`、`/dev/ttyACM0`

### 4. 创建配置

```bash
./agent-usage-usb -init-config
```

默认配置路径：

- macOS/Linux：`~/.agentdeck/config.env`
- Windows：`%APPDATA%\AgentDeck\config.env`

macOS/Linux 示例：

```env
port=/dev/cu.usbserial-120
baud=115200
interval=2s
window=CYCLE
```

Windows 示例：

```env
port=COM3
baud=115200
interval=2s
window=CYCLE
```

### 5. 运行

```bash
./agent-usage-usb
```

也可以通过命令行覆盖配置：

```bash
./agent-usage-usb -port COM3 -interval 2s
./agent-usage-usb -port /dev/cu.usbserial-120 -window 7D
```

## 从源码构建

只有开发者需要 Go 和 PlatformIO。

### Host 程序

```bash
cd cmd/agent-usage-usb
go build -o agent-usage-usb .
./agent-usage-usb -once
```

也可以使用 Go 安装：

```bash
go install github.com/javen-yan/agent-usage-usb/cmd/agent-usage-usb@latest
```

### 固件

安装 PlatformIO：

```bash
brew install platformio
```

编译：

```bash
pio run -e lcd_st7789
```

烧录：

```bash
pio run -e lcd_st7789 -t upload --upload-port /dev/cu.usbserial-120
pio run -e lcd_st7789 -t upload --upload-port COM3
```

烧录速度固定为 `115200`，因为部分 CH340 开发板在更高波特率下不稳定。

## 触摸交互

- 顶部 `LOAD/MEM/DISK` 区域：进入系统诊断页
- Agent 行：进入选中 Agent 的详情页
- `[AGENT ACTIVITY]` 标题/Tab 区域：进入 Token 指标页
- `< BACK`：返回首页

## 串口协议

固件读取换行分隔的文本帧：

```text
$USG,WINDOW,LOAD,MEM,PING,STATUS,DISK,AGENT=VALUE,...
```

示例：

```text
$USG,7D,29,65,0,0,6,CODEX=31,OPENCODE=0
```

详见 [docs/protocol.zh-CN.md](docs/protocol.zh-CN.md)。

## 硬件

当前项目主要适配 LCDWiki ESP32-32E 2.8 寸 TFT 开发板，屏幕为 ST7789 240x320，触摸为 XPT2046。

详见 [docs/hardware.zh-CN.md](docs/hardware.zh-CN.md)。

## 发布

推送版本 tag 后会自动构建并发布二进制：

```bash
git tag v0.1.0
git push origin v0.1.0
```

Release workflow 会构建：

- macOS、Windows、Linux Host 二进制
- `lcd_st7789` 固件二进制

## 许可证

MIT。详见 [LICENSE](LICENSE)。
