# 安全

[English](SECURITY.md)

Agent Usage USB 是一个本地 USB Serial 看板。固件不会执行 shell 命令。

## 支持版本

安全修复会应用到最新发布版本。

## 报告方式

如果仓库启用了 GitHub Security Advisories，请优先通过该功能私下报告安全问题。如果没有启用，请创建 issue，但避免公开敏感的本地路径、token 或日志。

## 范围

范围内：

- Host 发送的串口帧导致的不安全解析
- Host 程序可能执行非预期命令的行为
- Release 产物完整性问题

范围外：

- 服务商账号额度解释
- 与本项目无关的本地机器入侵
