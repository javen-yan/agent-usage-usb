# 安装与配置

[English](setup.md)

## 普通用户

如果使用 Release 里的预编译二进制，不需要安装 Go 或 Python。

需要安装：

- `ccusage`
- USB 串口驱动，如果系统无法识别开发板
- `agent-usage-usb` Release 二进制

安装 `ccusage`：

```bash
npm install -g ccusage
```

## macOS

列出串口：

```bash
./agent-usage-usb -list-ports
```

创建配置：

```bash
./agent-usage-usb -init-config
```

编辑配置：

```env
port=/dev/cu.usbserial-120
baud=115200
interval=2s
window=CYCLE
```

运行：

```bash
./agent-usage-usb
```

## Windows

如果设备管理器里看不到开发板，请先安装 CH340/CH341 驱动。

列出串口：

```powershell
.\agent-usage-usb.exe -list-ports
```

创建配置：

```powershell
.\agent-usage-usb.exe -init-config
```

编辑 `%APPDATA%\AgentDeck\config.env`：

```env
port=COM3
baud=115200
interval=2s
window=CYCLE
```

运行：

```powershell
.\agent-usage-usb.exe
```

## Linux

常见端口：

```text
/dev/ttyUSB0
```

可能需要加入串口权限组：

```bash
sudo usermod -aG dialout "$USER"
```

执行后需要退出登录再进入。

## 开发者

Host 程序：

```bash
cd cmd/agent-usage-usb
go build -o agent-usage-usb .
```

或者：

```bash
go install github.com/javen-yan/agent-usage-usb/cmd/agent-usage-usb@latest
```

固件：

```bash
pio run -e lcd_st7789
pio run -e lcd_st7789 -t upload --upload-port /dev/cu.usbserial-120
```
