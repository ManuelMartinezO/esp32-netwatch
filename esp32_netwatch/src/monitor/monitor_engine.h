#pragma once

#include "monitor_types.h"

#include <stddef.h>
#include <stdint.h>

namespace netwatch {
namespace monitor {

constexpr size_t kMaxTargets = 16;

void init(const TargetConfig* targets,
          size_t targetCount,
          uint32_t checkIntervalMs,
          uint32_t httpTimeoutMs);

void update(bool wifiConnected);

void logSummary();

size_t getTargetCount();
const TargetConfig* getTargetConfig(size_t index);
const TargetRuntimeState* getTargetState(size_t index);
uint32_t getCycleCount();

}  // namespace monitor
}  // namespace netwatch
