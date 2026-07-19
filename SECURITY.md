# Security

[简体中文](SECURITY.zh-CN.md)

Agent Usage USB is a local USB serial dashboard. The firmware does not execute shell commands.

## Supported Versions

Security fixes are applied to the latest released version.

## Reporting

Please report security issues privately through GitHub Security Advisories if enabled on the repository. If advisories are not enabled, open an issue with minimal reproduction detail and avoid posting sensitive local paths, tokens, or logs.

## Scope

In scope:

- Unsafe parsing of host-provided serial frames
- Host app behavior that could execute unintended commands
- Release artifact integrity issues

Out of scope:

- Provider account quota interpretation
- Local machine compromise unrelated to this project
