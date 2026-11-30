#pragma once

#include <stdint.h>

namespace netwatch {
namespace watchdog {

bool init(uint32_t timeoutSeconds);
void feed();
bool isEnabled();

}  // namespace watchdog
}  // namespace netwatch
