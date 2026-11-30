#pragma once

#include <stddef.h>
#include <stdint.h>

namespace netwatch {
namespace metrics {

struct SystemSnapshot {
  uint64_t uptimeSeconds;
  uint32_t freeHeapBytes;
  uint32_t minFreeHeapBytes;
  uint32_t maxAllocHeapBytes;
  bool wifiConnected;
  int32_t wifiRssiDbm;
};

uint64_t getUptimeSeconds();
void formatUptime(uint64_t totalSeconds, char* buffer, size_t bufferSize);
const char* getResetReasonString();

SystemSnapshot collect(bool wifiConnected = false, int32_t wifiRssiDbm = 0);
void logSummary(bool wifiConnected = false, int32_t wifiRssiDbm = 0);

}  // namespace metrics
}  // namespace netwatch
