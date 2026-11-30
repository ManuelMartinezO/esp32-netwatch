#include "ntp_sync.h"

#include "../core/logger.h"

#include <Arduino.h>

namespace netwatch {
namespace ntp {

namespace {

constexpr const char* kTag = "NTP";
constexpr time_t kMinValidEpoch = 1700000000;  // 2023-11-14 UTC (matches logger.cpp)
constexpr uint32_t kSyncWarnIntervalMs = 30000;

const char* gPrimaryServer = nullptr;
const char* gSecondaryServer = nullptr;
long gGmtOffsetSec = 0;
int gDaylightOffsetSec = 0;

bool gInitialized = false;
bool gConfigured = false;
bool gSynced = false;
uint32_t gLastWarnMs = 0;

}  // namespace

void init(const char* primaryServer,
          const char* secondaryServer,
          long gmtOffsetSec,
          int daylightOffsetSec) {
  gPrimaryServer = (primaryServer != nullptr && primaryServer[0] != '\0')
                       ? primaryServer
                       : "pool.ntp.org";
  gSecondaryServer = (secondaryServer != nullptr && secondaryServer[0] != '\0')
                         ? secondaryServer
                         : nullptr;
  gGmtOffsetSec = gmtOffsetSec;
  gDaylightOffsetSec = daylightOffsetSec;

  gInitialized = true;
  gConfigured = false;
  gSynced = false;
  gLastWarnMs = 0;
}

void update(bool wifiConnected) {
  if (!gInitialized) {
    return;
  }

  const uint32_t nowMs = millis();

  if (wifiConnected && !gConfigured) {
    configTime(gGmtOffsetSec, gDaylightOffsetSec, gPrimaryServer, gSecondaryServer);
    gConfigured = true;
    gLastWarnMs = nowMs;

    logger::info(kTag, "SNTP started (primary=%s, secondary=%s, gmt_offset=%lds, dst=%ds)",
                 gPrimaryServer,
                 gSecondaryServer != nullptr ? gSecondaryServer : "none",
                 gGmtOffsetSec,
                 gDaylightOffsetSec);
  }

  if (!gSynced) {
    const time_t nowEpoch = time(nullptr);
    if (nowEpoch >= kMinValidEpoch) {
      gSynced = true;
      logger::info(kTag, "Time synchronized (epoch=%lld)", static_cast<long long>(nowEpoch));
      return;
    }

    if (gConfigured && wifiConnected && (nowMs - gLastWarnMs >= kSyncWarnIntervalMs)) {
      gLastWarnMs = nowMs;
      logger::warn(kTag, "Waiting for NTP time synchronization...");
    }
  }
}

bool isSynced() {
  return gSynced;
}

time_t getEpoch() {
  if (!gSynced) {
    return 0;
  }
  return time(nullptr);
}

}  // namespace ntp
}  // namespace netwatch
