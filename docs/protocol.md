# Serial Protocol

[简体中文](protocol.zh-CN.md)

The protocol is line-based text over USB serial.

- Encoding: ASCII/UTF-8 compatible text
- Baud: `115200`
- Frame delimiter: `\n`
- Direction: host app to ESP32, except firmware boot hello

## Firmware Hello

On boot, the firmware prints:

```text
$HELLO,agent-deck,1
```

The host app does not require this hello yet; it simply opens the configured serial port and starts sending frames.

## Usage Frame

```text
$USG,WINDOW,LOAD,MEM,PING,STATUS,DISK,AGENT=VALUE,...
```

Example:

```text
$USG,7D,29,65,0,0,6,CODEX=31,OPENCODE=0
```

Fields:

| Field | Example | Meaning |
| --- | --- | --- |
| `$USG` | `$USG` | Frame type |
| `WINDOW` | `DAY`, `7D`, `ALL` | Activity window |
| `LOAD` | `29` | Host load percent, based on 1-minute load average divided by CPU count |
| `MEM` | `65` | Host memory used percent |
| `PING` | `0` | Reserved |
| `STATUS` | `0` | Reserved status code: `0` ok, `1` warning, `2` error |
| `DISK` | `6` | Host root disk usage percent |
| `AGENT=VALUE` | `CODEX=31` | Relative activity for an agent |

Agent values are clamped to `0..100`.

## Page Frame

```text
$PAGE,n
```

Pages:

| Page | Meaning |
| ---: | --- |
| `0` | Dashboard |
| `1` | System diagnostics |
| `2` | Token metrics |

`$PAGE,3` is treated as dashboard for backward compatibility.

## Why Not JSON

The MCU side is intentionally simple:

- No heap-heavy JSON parser required
- Easy debugging with any serial monitor
- Small, stable frames
- Fast parsing with delimiter scanning
