#include "wifi_manager.h"

#include "../core/logger.h"

#include <Arduino.h>
#include <WiFi.h>
#include <stdio.h>
#include <string.h>

namespace netwatch {
namespace wifi {

namespace {

constexpr const char* kTag = "WIFI";
constexpr uint32_t kConnectTimeoutMs = 15000;
constexpr uint32_t kMaxBackoffMs = 60000;
constexpr const char* kPlaceholderSsid = "YOUR_WIFI_SSID";

const char* gSsid = nullptr;
const char* gPassword = nullptr;
uint32_t gBaseReconnectMs = 10000;
uint32_t gWaitBackoffMs = 10000;
uint32_t gNextBackoffMs = 10000;
uint32_t gStateTimestampMs = 0;
uint32_t gAttemptCount = 0;
uint32_t gReconnectCount = 0;
bool gHasConnectedOnce = false;
State gState = State::Disabled;

void formatIp(const IPAddress& ip, char* buffer, size_t bufferSize) {
  snprintf(buffer, bufferSize, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
}

void startConnectAttempt(uint32_t nowMs) {
  ++gAttemptCount;
  gState = State::Connecting;
  gStateTimestampMs = nowMs;

  logger::info(kTag, "Connecting to SSID '%s' (attempt #%lu)",
               gSsid, static_cast<unsigned long>(gAttemptCount));

  WiFi.disconnect(false);
  WiFi.begin(gSsid, gPassword);
}

void scheduleRetry(uint32_t nowMs, const char* reason) {
  gState = State::Disconnected;
  gStateTimestampMs = nowMs;
  gWaitBackoffMs = gNextBackoffMs;

  logger::warn(kTag, "%s; retrying in %lus",
               reason, static_cast<unsigned long>(gWaitBackoffMs / 1000UL));

  // Exponential backoff capped at kMaxBackoffMs for the following attempt
  if (gNextBackoffMs < kMaxBackoffMs) {
    const uint32_t doubled = gNextBackoffMs * 2UL;
    gNextBackoffMs = (doubled > kMaxBackoffMs) ? kMaxBackoffMs : doubled;
  }
}

void handleConnectedTransition(uint32_t nowMs) {
  gState = State::Connected;
  gStateTimestampMs = nowMs;
  gWaitBackoffMs = gBaseReconnectMs;
  gNextBackoffMs = gBaseReconnectMs;
  gAttemptCount = 0;

  if (gHasConnectedOnce) {
    ++gReconnectCount;
  } else {
    gHasConnectedOnce = true;
  }

  char ipStr[16];
  char gwStr[16];
  formatIp(WiFi.localIP(), ipStr, sizeof(ipStr));
  formatIp(WiFi.gatewayIP(), gwStr, sizeof(gwStr));

  logger::info(kTag, "Connected to '%s' | IP=%s | GW=%s | RSSI=%lddBm | reconnects=%lu",
               gSsid,
               ipStr,
               gwStr,
               static_cast<long>(WiFi.RSSI()),
               static_cast<unsigned long>(gReconnectCount));
}

}  // namespace

void init(const char* ssid, const char* password, uint32_t reconnectIntervalMs) {
  gSsid = ssid;
  gPassword = password != nullptr ? password : "";
  gBaseReconnectMs = (reconnectIntervalMs > 0) ? reconnectIntervalMs : 10000;
  gWaitBackoffMs = gBaseReconnectMs;
  gNextBackoffMs = gBaseReconnectMs;
  gAttemptCount = 0;
  gReconnectCount = 0;
  gHasConnectedOnce = false;

  if (gSsid == nullptr || gSsid[0] == '\0') {
    gState = State::Disabled;
    logger::error(kTag, "WiFi SSID is empty; check secrets.h");
    return;
  }

  if (strcmp(gSsid, kPlaceholderSsid) == 0) {
    logger::warn(kTag, "Default placeholder SSID detected; update esp32_netwatch/secrets.h");
  }

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.setSleep(false);

  startConnectAttempt(millis());
}

void update() {
  if (gState == State::Disabled) {
    return;
  }

  const uint32_t nowMs = millis();
  const wl_status_t status = WiFi.status();

  switch (gState) {
    case State::Connecting:
      if (status == WL_CONNECTED) {
        handleConnectedTransition(nowMs);
      } else if (nowMs - gStateTimestampMs >= kConnectTimeoutMs) {
        WiFi.disconnect(false);
        scheduleRetry(nowMs, "Connection attempt timed out");
      }
      break;

    case State::Connected:
      if (status != WL_CONNECTED) {
        logger::warn(kTag, "WiFi connection lost (status=%d)", static_cast<int>(status));
        WiFi.disconnect(false);
        scheduleRetry(nowMs, "Disconnected from AP");
      }
      break;

    case State::Disconnected:
      if (status == WL_CONNECTED) {
        handleConnectedTransition(nowMs);
      } else if (nowMs - gStateTimestampMs >= gWaitBackoffMs) {
        startConnectAttempt(nowMs);
      }
      break;

    case State::Disabled:
    default:
      break;
  }
}

bool isConnected() {
  return gState == State::Connected && WiFi.status() == WL_CONNECTED;
}

State getState() {
  return gState;
}

int32_t getRssi() {
  return isConnected() ? static_cast<int32_t>(WiFi.RSSI()) : 0;
}

uint32_t getReconnectCount() {
  return gReconnectCount;
}

void getIpString(char* buffer, size_t bufferSize) {
  if (buffer == nullptr || bufferSize == 0) {
    return;
  }

  if (!isConnected()) {
    snprintf(buffer, bufferSize, "0.0.0.0");
    return;
  }

  formatIp(WiFi.localIP(), buffer, bufferSize);
}

}  // namespace wifi
}  // namespace netwatch
