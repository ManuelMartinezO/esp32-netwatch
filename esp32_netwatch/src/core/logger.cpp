#include "logger.h"

#include <esp_timer.h>
#include <stdio.h>
#include <time.h>

namespace netwatch {
namespace logger {

namespace {

constexpr time_t kMinValidEpoch = 1700000000;  // 2023-11-14 UTC
constexpr size_t kTimestampBufferSize = 24;
constexpr size_t kMessageBufferSize = 256;

const char* levelToString(LogLevel level) {
  switch (level) {
    case LogLevel::Info:
      return "INFO";
    case LogLevel::Warn:
      return "WARN";
    case LogLevel::Error:
      return "ERROR";
    default:
      return "UNKNOWN";
  }
}

void formatTimestamp(char* buffer, size_t bufferSize) {
  const time_t now = time(nullptr);
  if (now >= kMinValidEpoch) {
    struct tm timeInfo;
    if (localtime_r(&now, &timeInfo) != nullptr) {
      strftime(buffer, bufferSize, "%Y-%m-%d %H:%M:%S", &timeInfo);
      return;
    }
  }

  // Fallback to 64-bit monotonic uptime before NTP is synchronized
  const uint64_t totalMs = static_cast<uint64_t>(esp_timer_get_time()) / 1000ULL;
  const uint64_t totalSec = totalMs / 1000ULL;
  const uint32_t ms = static_cast<uint32_t>(totalMs % 1000ULL);
  const uint32_t sec = static_cast<uint32_t>(totalSec % 60ULL);
  const uint32_t min = static_cast<uint32_t>((totalSec / 60ULL) % 60ULL);
  const uint32_t hrs = static_cast<uint32_t>(totalSec / 3600ULL);

  snprintf(buffer, bufferSize, "UP %02lu:%02lu:%02lu.%03lu",
           static_cast<unsigned long>(hrs),
           static_cast<unsigned long>(min),
           static_cast<unsigned long>(sec),
           static_cast<unsigned long>(ms));
}

void vlogf(LogLevel level, const char* tag, const char* fmt, va_list args) {
  char timestamp[kTimestampBufferSize];
  char message[kMessageBufferSize];

  formatTimestamp(timestamp, sizeof(timestamp));
  vsnprintf(message, sizeof(message), fmt, args);

  Serial.printf("[%s] [%s] [%s] %s\n",
                timestamp,
                levelToString(level),
                tag != nullptr ? tag : "APP",
                message);
}

}  // namespace

void init(uint32_t baudRate) {
  Serial.begin(baudRate);
  // Brief settle window for USB-UART bridge during boot
  const uint32_t startMs = millis();
  while (!Serial && (millis() - startMs < 200)) {
    yield();
  }
  Serial.println();
}

void logf(LogLevel level, const char* tag, const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vlogf(level, tag, fmt, args);
  va_end(args);
}

void info(const char* tag, const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vlogf(LogLevel::Info, tag, fmt, args);
  va_end(args);
}

void warn(const char* tag, const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vlogf(LogLevel::Warn, tag, fmt, args);
  va_end(args);
}

void error(const char* tag, const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vlogf(LogLevel::Error, tag, fmt, args);
  va_end(args);
}

}  // namespace logger
}  // namespace netwatch
