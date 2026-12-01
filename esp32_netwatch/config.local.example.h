#pragma once

// ============================================================================
// esp32-netwatch - Local Configuration Template (Testing / Personal Devices)
// ============================================================================
// Copy this file to `config.local.h` in the same folder (`esp32_netwatch/`).
// `config.local.h` is ignored by Git so you can test custom targets and
// faster intervals without modifying `config.h` or polluting commits.
//
// Only define the values you want to override; anything omitted falls back
// to the defaults in `config.h`.
// ============================================================================

// Faster intervals for local testing (optional)
#define NETWATCH_CHECK_INTERVAL_MS   10000  // 10 s between health check cycles
#define NETWATCH_METRICS_INTERVAL_MS 30000  // 30 s between system metrics summaries
#define NETWATCH_HTTP_TIMEOUT_MS      5000  // 5 s per HTTP/HTTPS request

// Local timezone offset in seconds (optional, e.g. -4 * 3600 for UTC-4)
// #define NETWATCH_NTP_GMT_OFFSET_SEC (-4 * 3600)

// Custom targets list (up to 16 targets, defined by kMaxTargets in monitor_engine.h)
#define NETWATCH_CUSTOM_TARGETS
constexpr MonitorTargetConfig MONITOR_TARGETS[] = {
  // External services
  {"Google",        "https://www.google.com",        200},
  {"Cloudflare",    "https://1.1.1.1/cdn-cgi/trace", 200},

  // Local network devices / services (replace with your real LAN IPs)
  // {"Router",        "http://192.168.1.1",            200},
  // {"HomeAssistant", "http://192.168.1.50:8123",      200},
  // {"NAS",           "http://192.168.1.100:5000",     200},

  // Unreachable RFC 5737 test IP to verify DOWN / STILL DOWN detection:
  {"TestDown",      "http://192.0.2.1",              200},
};
