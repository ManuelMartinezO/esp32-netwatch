# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Optional local configuration overrides via `esp32_netwatch/config.local.h` (ignored by Git) with template `config.local.example.h` and boot-time active config logging (`config=local` / `config=default`).

## [0.1.0] - 2026-11-30

### Added
- **Project foundation (Phase 0):**
  - Modular sketch layout under `esp32_netwatch/src/` (`core`, `network`, `monitor`).
  - Configuration header (`config.h`), credentials template (`secrets.example.h`), `.gitignore`, MIT `LICENSE`, `README.md`, and `docs/architecture.md`.
- **Core & observability (`src/core/`):**
  - Structured Serial logger (`INFO`, `WARN`, `ERROR`) with NTP timestamps and 64-bit monotonic uptime fallback before NTP sync.
  - Task Watchdog Timer (TWDT) wrapper with ESP-IDF v4/v5 compatibility and safe loop feeding.
  - Periodic system metrics reporter (`uptime`, `heap_free`, `heap_min`, `heap_max_blk`, WiFi `RSSI`, and boot reset reason).
- **Network & time (`src/network/`):**
  - Non-blocking WiFi station state machine with automatic reconnection and exponential backoff (capped at 60 s).
  - SNTP/NTP client synchronization with configurable primary/secondary servers and timezone offsets.
- **HTTP/HTTPS monitoring engine (`src/monitor/`):**
  - HTTP and HTTPS health checker (`HTTPClient` + `WiFiClientSecure`) with latency measurement, expected HTTP status validation, and error reason mapping.
  - Non-blocking monitor state machine with static RAM state storage (up to 16 targets), state transition logging (`UP`, `DOWN`, `STILL DOWN`, `RECOVERY`), consecutive failure counting, and periodic cycle summaries.

[Unreleased]: https://github.com/ManuelMartinezO/esp32-netwatch/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/ManuelMartinezO/esp32-netwatch/releases/tag/v0.1.0
