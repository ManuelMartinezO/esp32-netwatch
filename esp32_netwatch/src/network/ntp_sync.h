#pragma once

#include <time.h>

namespace netwatch {
namespace ntp {

void init(const char* primaryServer,
          const char* secondaryServer,
          long gmtOffsetSec,
          int daylightOffsetSec);

void update(bool wifiConnected);

bool isSynced();
time_t getEpoch();

}  // namespace ntp
}  // namespace netwatch
