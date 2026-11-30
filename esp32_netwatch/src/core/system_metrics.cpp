#include "system_metrics.h"

#include "logger.h"

#include <Arduino.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <stdio.h>

namespace netwatch {
namespace metrics {

namespace {

constexpr const char* kTag = "SYS";

}  // namespace

uint64_t getUptimeSeconds() {
  return static_cast<uint64_t>(esp_timer_get_time()) / 1000000ULL;
}

void formatUptime(uint64_t totalSeconds, char* buffer, size_t bufferSize) {
  const uint64_t days = totalSeconds / 86400ULL;
  const uint32_t hours = static_cast<uint32_t>((totalSeconds % 86400ULL) / 3600ULL);
  const uint32_t minutes = static_cast<uint32_t>((totalSeconds % 3600ULL) / 60ULL);
  const uint32_t seconds = static_cast<uint32_t>(totalSeconds % 60ULL);

  snprintf(buffer, bufferSize, "%llud %02lu:%02lu:%02lu",
           static_cast<unsigned long long>(days),
           static_cast<unsigned long>(hours),
           static_cast<unsigned long>(minutes),
           static_cast<unsigned long>(seconds));
}

const char* getResetReasonString() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:
      return "POWERON";
    case ESP_RST_EXT:
      return "EXTERNAL_PIN";
    case ESP_RST_SW:
      return "SOFTWARE";
    case ESP_RST_PANIC:
      return "PANIC";
    case ESP_RST_INT_WDT:
      return "INT_WDT";
    case ESP_RST_TASK_WDT:
      return "TASK_WDT";
    case ESP_RST_WDT:
      return "OTHER_WDT";
    case ESP_RST_DEEPSLEEP:
      return "DEEPSLEEP";
    case ESP_RST_BROWNOUT:
      return "BROWNOUT";
    case ESP_RST_SDIO:
      return "SDIO";
    default:
      return "UNKNOWN";
  }
}

SystemSnapshot collect(bool wifiConnected, int32_t wifiRssiDbm) {
  SystemSnapshot snapshot{};
  snapshot.uptimeSeconds = getUptimeSeconds();
  snapshot.freeHeapBytes = ESP.getFreeHeap();
  snapshot.minFreeHeapBytes = ESP.getMinFreeHeap();
  snapshot.maxAllocHeapBytes = ESP.getMaxAllocHeap();
  snapshot.wifiConnected = wifiConnected;
  snapshot.wifiRssiDbm = wifiRssiDbm;
  return snapshot;
}

void logSummary(bool wifiConnected, int32_t wifiRssiDbm) {
  const SystemSnapshot snap = collect(wifiConnected, wifiRssiDbm);

  char uptimeStr[24];
  formatUptime(snap.uptimeSeconds, uptimeStr, sizeof(uptimeStr));

  if (snap.wifiConnected) {
    logger::info(kTag,
                 "uptime=%s heap_free=%luB heap_min=%luB heap_max_blk=%luB rssi=%lddBm",
                 uptimeStr,
                 static_cast<unsigned long>(snap.freeHeapBytes),
                 static_cast<unsigned long>(snap.minFreeHeapBytes),
                 static_cast<unsigned long>(snap.maxAllocHeapBytes),
                 static_cast<long>(snap.wifiRssiDbm));
  } else {
    logger::info(kTag,
                 "uptime=%s heap_free=%luB heap_min=%luB heap_max_blk=%luB rssi=N/A",
                 uptimeStr,
                 static_cast<unsigned long>(snap.freeHeapBytes),
                 static_cast<unsigned long>(snap.minFreeHeapBytes),
                 static_cast<unsigned long>(snap.maxAllocHeapBytes));
  }
}

}  // namespace metrics
}  // namespace netwatch
