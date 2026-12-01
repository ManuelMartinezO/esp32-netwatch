#pragma once

#include "monitor_types.h"

#include <stdint.h>

namespace netwatch {
namespace monitor {

ProbeResult probeHttpTarget(const TargetConfig& target, uint32_t timeoutMs);

}  // namespace monitor
}  // namespace netwatch
