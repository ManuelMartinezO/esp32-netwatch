#pragma once

#include <stddef.h>
#include <stdint.h>

namespace netwatch {
namespace wifi {

enum class State : uint8_t {
  Disabled = 0,
  Disconnected,
  Connecting,
  Connected,
};

void init(const char* ssid, const char* password, uint32_t reconnectIntervalMs);
void update();

bool isConnected();
State getState();
int32_t getRssi();
uint32_t getReconnectCount();
void getIpString(char* buffer, size_t bufferSize);

}  // namespace wifi
}  // namespace netwatch
