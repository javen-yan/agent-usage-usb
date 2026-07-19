# 串口协议

[English](protocol.md)

协议是基于 USB Serial 的文本行协议。

- 编码：兼容 ASCII/UTF-8 的文本
- 波特率：`115200`
- 帧结束符：`\n`
- 方向：Host 程序发送到 ESP32，固件启动 hello 除外

## 固件 Hello

固件启动时会打印：

```text
$HELLO,agent-deck,1
```

Host 程序目前不强依赖这个 hello；它会打开配置好的串口并开始发送数据帧。

## 使用量帧

```text
$USG,WINDOW,LOAD,MEM,PING,STATUS,DISK,AGENT=VALUE,...
```

示例：

```text
$USG,7D,29,65,0,0,6,CODEX=31,OPENCODE=0
```

字段说明：

| 字段 | 示例 | 含义 |
| --- | --- | --- |
| `$USG` | `$USG` | 帧类型 |
| `WINDOW` | `DAY`, `7D`, `ALL` | 活跃度统计窗口 |
| `LOAD` | `29` | 主机负载百分比，基于 1 分钟 load average / CPU 数 |
| `MEM` | `65` | 主机内存使用百分比 |
| `PING` | `0` | 预留 |
| `STATUS` | `0` | 预留状态码：`0` 正常，`1` 警告，`2` 错误 |
| `DISK` | `6` | 主机根分区磁盘使用百分比 |
| `AGENT=VALUE` | `CODEX=31` | 某个 Agent 的相对活跃度 |

Agent 数值会被限制到 `0..100`。

## 页面帧

```text
$PAGE,n
```

页面：

| 页面 | 含义 |
| ---: | --- |
| `0` | 首页 |
| `1` | 系统诊断 |
| `2` | Token 指标 |

为了兼容旧版本，`$PAGE,3` 会回到首页。

## 为什么不用 JSON

MCU 端需要尽量简单：

- 不需要占用堆内存的 JSON 解析器
- 任意串口监视器都方便调试
- 数据帧小而稳定
- 可以用分隔符快速解析
