#pragma once

#include "src/monitor/monitor_types.h"

#include <Arduino.h>

// ============================================================================
// esp32-netwatch - General Configuration
// ============================================================================

constexpr const char* APP_NAME = "esp32-netwatch";
constexpr const char* APP_VERSION = "0.1.0-dev";

// Serial console
constexpr uint32_t SERIAL_BAUD_RATE = 115200;

// Watchdog (seconds)
constexpr uint32_t WDT_TIMEOUT_SECONDS = 30;

// Timing intervals (milliseconds)
constexpr uint32_t CHECK_INTERVAL_MS = 30000;          // 30 s between health check cycles
constexpr uint32_t METRICS_INTERVAL_MS = 60000;        // 60 s between system metrics summaries
constexpr uint32_t WIFI_RECONNECT_INTERVAL_MS = 10000; // 10 s between WiFi reconnect attempts
constexpr uint32_t HTTP_TIMEOUT_MS = 5000;             // 5 s per HTTP/HTTPS request

// NTP configuration
constexpr const char* NTP_SERVER_PRIMARY = "pool.ntp.org";
constexpr const char* NTP_SERVER_SECONDARY = "time.nist.gov";
constexpr long NTP_GMT_OFFSET_SEC = 0;       // Adjust to your local timezone (e.g. -4 * 3600 for UTC-4)
constexpr int NTP_DAYLIGHT_OFFSET_SEC = 0;

// ============================================================================
// Monitored Targets (Phase 1 - HTTP/HTTPS)
// ============================================================================

using MonitorTargetConfig = netwatch::monitor::TargetConfig;

constexpr MonitorTargetConfig MONITOR_TARGETS[] = {
  {"Google",     "https://www.google.com",        200},
  {"Cloudflare", "https://1.1.1.1/cdn-cgi/trace", 200},
  {"Example",    "http://example.com",            200},
  // Uncomment to test DOWN detection and consecutive failure counting:
  {"TestDown",   "http://192.0.2.1",              200},
};

constexpr size_t MONITOR_TARGET_COUNT = sizeof(MONITOR_TARGETS) / sizeof(MONITOR_TARGETS[0]);
