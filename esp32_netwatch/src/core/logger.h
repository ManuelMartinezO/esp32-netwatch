#pragma once

#include <Arduino.h>
#include <stdarg.h>

namespace netwatch {
namespace logger {

enum class LogLevel : uint8_t {
  Info = 0,
  Warn,
  Error,
};

void init(uint32_t baudRate);
void logf(LogLevel level, const char* tag, const char* fmt, ...);

void info(const char* tag, const char* fmt, ...);
void warn(const char* tag, const char* fmt, ...);
void error(const char* tag, const char* fmt, ...);

}  // namespace logger
}  // namespace netwatch
