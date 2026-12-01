#pragma once

#include "src/monitor/monitor_types.h"

#include <Arduino.h>

// ============================================================================
// esp32-netwatch - General Configuration
// ============================================================================

constexpr const char* APP_NAME = "esp32-netwatch";
constexpr const char* APP_VERSION = "0.1.0";

using MonitorTargetConfig = netwatch::monitor::TargetConfig;

// Optional local overrides for testing/personal devices (ignored by Git).
// Copy config.local.example.h -> config.local.h to customize without touching config.h.
#if defined(__has_include)
#if __has_include("config.local.h")
#include "config.local.h"
#define NETWATCH_HAS_LOCAL_CONFIG 1
#endif
#endif

#ifdef NETWATCH_HAS_LOCAL_CONFIG
constexpr bool USING_LOCAL_CONFIG = true;
#else
constexpr bool USING_LOCAL_CONFIG = false;
#endif

// Serial console
#ifndef NETWATCH_SERIAL_BAUD_RATE
#define NETWATCH_SERIAL_BAUD_RATE 115200
#endif
constexpr uint32_t SERIAL_BAUD_RATE = NETWATCH_SERIAL_BAUD_RATE;

// Watchdog (seconds)
#ifndef NETWATCH_WDT_TIMEOUT_SECONDS
#define NETWATCH_WDT_TIMEOUT_SECONDS 30
#endif
constexpr uint32_t WDT_TIMEOUT_SECONDS = NETWATCH_WDT_TIMEOUT_SECONDS;

// Timing intervals (milliseconds)
#ifndef NETWATCH_CHECK_INTERVAL_MS
#define NETWATCH_CHECK_INTERVAL_MS 30000
#endif
constexpr uint32_t CHECK_INTERVAL_MS = NETWATCH_CHECK_INTERVAL_MS;  // 30 s between health check cycles

#ifndef NETWATCH_METRICS_INTERVAL_MS
#define NETWATCH_METRICS_INTERVAL_MS 60000
#endif
constexpr uint32_t METRICS_INTERVAL_MS = NETWATCH_METRICS_INTERVAL_MS;  // 60 s between system metrics summaries

#ifndef NETWATCH_WIFI_RECONNECT_INTERVAL_MS
#define NETWATCH_WIFI_RECONNECT_INTERVAL_MS 10000
#endif
constexpr uint32_t WIFI_RECONNECT_INTERVAL_MS = NETWATCH_WIFI_RECONNECT_INTERVAL_MS;  // 10 s between WiFi reconnect attempts

#ifndef NETWATCH_HTTP_TIMEOUT_MS
#define NETWATCH_HTTP_TIMEOUT_MS 5000
#endif
constexpr uint32_t HTTP_TIMEOUT_MS = NETWATCH_HTTP_TIMEOUT_MS;  // 5 s per HTTP/HTTPS request

// NTP configuration
#ifndef NETWATCH_NTP_SERVER_PRIMARY
#define NETWATCH_NTP_SERVER_PRIMARY "pool.ntp.org"
#endif
constexpr const char* NTP_SERVER_PRIMARY = NETWATCH_NTP_SERVER_PRIMARY;

#ifndef NETWATCH_NTP_SERVER_SECONDARY
#define NETWATCH_NTP_SERVER_SECONDARY "time.nist.gov"
#endif
constexpr const char* NTP_SERVER_SECONDARY = NETWATCH_NTP_SERVER_SECONDARY;

#ifndef NETWATCH_NTP_GMT_OFFSET_SEC
#define NETWATCH_NTP_GMT_OFFSET_SEC 0
#endif
constexpr long NTP_GMT_OFFSET_SEC = NETWATCH_NTP_GMT_OFFSET_SEC;  // Adjust to your local timezone (e.g. -4 * 3600 for UTC-4)

#ifndef NETWATCH_NTP_DAYLIGHT_OFFSET_SEC
#define NETWATCH_NTP_DAYLIGHT_OFFSET_SEC 0
#endif
constexpr int NTP_DAYLIGHT_OFFSET_SEC = NETWATCH_NTP_DAYLIGHT_OFFSET_SEC;

// ============================================================================
// Monitored Targets (Phase 1 - HTTP/HTTPS)
// ============================================================================

#ifndef NETWATCH_CUSTOM_TARGETS
constexpr MonitorTargetConfig MONITOR_TARGETS[] = {
  {"Google",     "https://www.google.com",        200},
  {"Cloudflare", "https://1.1.1.1/cdn-cgi/trace", 200},
  {"Example",    "http://example.com",            200},
  // Uncomment to test DOWN detection and consecutive failure counting:
  // {"TestDown",   "http://192.0.2.1",              200},
};
#endif

constexpr size_t MONITOR_TARGET_COUNT = sizeof(MONITOR_TARGETS) / sizeof(MONITOR_TARGETS[0]);
