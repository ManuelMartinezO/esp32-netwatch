#pragma once

#include <stddef.h>
#include <stdint.h>

namespace netwatch {
namespace monitor {

struct TargetConfig {
  const char* name;
  const char* url;
  uint16_t expectedStatus;
};

enum class TargetStatus : uint8_t {
  Unknown = 0,
  Up,
  Down,
};

struct ProbeResult {
  bool passed;
  int httpStatus;
  uint32_t latencyMs;
  const char* errorReason;
};

struct TargetRuntimeState {
  TargetStatus status;
  int lastHttpStatus;
  uint32_t lastLatencyMs;
  uint32_t consecutiveFailures;
  uint32_t totalChecks;
  uint32_t totalFailures;
  uint32_t lastCheckMs;
};

const char* statusToString(TargetStatus status);

}  // namespace monitor
}  // namespace netwatch
