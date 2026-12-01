#include "monitor_engine.h"

#include "../core/logger.h"
#include "http_checker.h"

#include <Arduino.h>

namespace netwatch {
namespace monitor {

namespace {

constexpr const char* kTag = "MON";
constexpr uint32_t kWifiGraceDelayMs = 2000;
constexpr uint32_t kInterTargetDelayMs = 250;

enum class EngineState : uint8_t {
  Disabled = 0,
  WaitingForWifi,
  GraceWait,
  Checking,
  Idle,
};

const TargetConfig* gTargets = nullptr;
size_t gTargetCount = 0;
TargetRuntimeState gStates[kMaxTargets] = {};

uint32_t gCheckIntervalMs = 30000;
uint32_t gHttpTimeoutMs = 5000;
uint32_t gCycleCount = 0;

EngineState gState = EngineState::Disabled;
uint32_t gStateTimestampMs = 0;
size_t gCurrentTargetIndex = 0;

void resetRuntimeStates() {
  for (size_t i = 0; i < kMaxTargets; ++i) {
    gStates[i] = {
      TargetStatus::Unknown,
      0,
      0,
      0,
      0,
      0,
      0,
    };
  }
}

void applyProbeResult(size_t index, const ProbeResult& probe, uint32_t nowMs) {
  const TargetConfig& target = gTargets[index];
  TargetRuntimeState& state = gStates[index];
  const TargetStatus previousStatus = state.status;
  const uint32_t previousFailures = state.consecutiveFailures;

  state.lastHttpStatus = probe.httpStatus;
  state.lastLatencyMs = probe.latencyMs;
  state.lastCheckMs = nowMs;
  ++state.totalChecks;

  if (probe.passed) {
    state.status = TargetStatus::Up;
    state.consecutiveFailures = 0;

    if (previousStatus == TargetStatus::Down) {
      logger::info(kTag, "RECOVERY: %s is UP (HTTP %d, %lums, after %lu fails)",
                   target.name,
                   probe.httpStatus,
                   static_cast<unsigned long>(probe.latencyMs),
                   static_cast<unsigned long>(previousFailures));
    } else if (previousStatus == TargetStatus::Unknown) {
      logger::info(kTag, "%s -> UP (HTTP %d, %lums)",
                   target.name,
                   probe.httpStatus,
                   static_cast<unsigned long>(probe.latencyMs));
    }
    return;
  }

  state.status = TargetStatus::Down;
  ++state.consecutiveFailures;
  ++state.totalFailures;

  const char* reason = (probe.errorReason != nullptr) ? probe.errorReason : "unknown_error";
  if (previousStatus != TargetStatus::Down) {
    logger::error(kTag, "DOWN: %s (code=%d, reason=%s, %lums, fails=%lu)",
                  target.name,
                  probe.httpStatus,
                  reason,
                  static_cast<unsigned long>(probe.latencyMs),
                  static_cast<unsigned long>(state.consecutiveFailures));
  } else {
    logger::warn(kTag, "STILL DOWN: %s (code=%d, reason=%s, %lums, fails=%lu)",
                 target.name,
                 probe.httpStatus,
                 reason,
                 static_cast<unsigned long>(probe.latencyMs),
                 static_cast<unsigned long>(state.consecutiveFailures));
  }
}

void startCycle(uint32_t nowMs) {
  ++gCycleCount;
  gCurrentTargetIndex = 0;
  gState = EngineState::Checking;
  // Allow the first target in the cycle to run immediately on this tick.
  gStateTimestampMs = nowMs - kInterTargetDelayMs;
}

}  // namespace

const char* statusToString(TargetStatus status) {
  switch (status) {
    case TargetStatus::Up:
      return "UP";
    case TargetStatus::Down:
      return "DOWN";
    case TargetStatus::Unknown:
    default:
      return "UNKNOWN";
  }
}

void init(const TargetConfig* targets,
          size_t targetCount,
          uint32_t checkIntervalMs,
          uint32_t httpTimeoutMs) {
  resetRuntimeStates();

  gTargets = targets;
  gTargetCount = targetCount;
  gCheckIntervalMs = (checkIntervalMs > 0) ? checkIntervalMs : 30000;
  gHttpTimeoutMs = (httpTimeoutMs > 0) ? httpTimeoutMs : 5000;
  gCycleCount = 0;
  gCurrentTargetIndex = 0;
  gStateTimestampMs = millis();

  if (gTargets == nullptr || gTargetCount == 0) {
    gTargetCount = 0;
    gState = EngineState::Disabled;
    logger::warn(kTag, "No monitor targets configured; engine disabled");
    return;
  }

  if (gTargetCount > kMaxTargets) {
    logger::warn(kTag, "Configured %u targets; capping at %u",
                 static_cast<unsigned int>(gTargetCount),
                 static_cast<unsigned int>(kMaxTargets));
    gTargetCount = kMaxTargets;
  }

  gState = EngineState::WaitingForWifi;
  logger::info(kTag, "Monitor initialized: %u target(s), interval=%lus, timeout=%lums",
               static_cast<unsigned int>(gTargetCount),
               static_cast<unsigned long>(gCheckIntervalMs / 1000UL),
               static_cast<unsigned long>(gHttpTimeoutMs));
}

void update(bool wifiConnected) {
  if (gState == EngineState::Disabled) {
    return;
  }

  const uint32_t nowMs = millis();

  if (!wifiConnected) {
    if (gState != EngineState::WaitingForWifi) {
      logger::warn(kTag, "WiFi unavailable; pausing health checks");
      gState = EngineState::WaitingForWifi;
      gCurrentTargetIndex = 0;
      gStateTimestampMs = nowMs;
    }
    return;
  }

  switch (gState) {
    case EngineState::WaitingForWifi:
      gState = EngineState::GraceWait;
      gStateTimestampMs = nowMs;
      break;

    case EngineState::GraceWait:
      if (nowMs - gStateTimestampMs >= kWifiGraceDelayMs) {
        startCycle(nowMs);
      }
      break;

    case EngineState::Checking:
      if (nowMs - gStateTimestampMs < kInterTargetDelayMs) {
        return;
      }

      if (gCurrentTargetIndex < gTargetCount) {
        const ProbeResult probe = probeHttpTarget(gTargets[gCurrentTargetIndex], gHttpTimeoutMs);
        applyProbeResult(gCurrentTargetIndex, probe, millis());
        ++gCurrentTargetIndex;
        gStateTimestampMs = millis();
      }

      if (gCurrentTargetIndex >= gTargetCount) {
        logSummary();
        gState = EngineState::Idle;
        gStateTimestampMs = millis();
      }
      break;

    case EngineState::Idle:
      if (nowMs - gStateTimestampMs >= gCheckIntervalMs) {
        startCycle(nowMs);
      }
      break;

    case EngineState::Disabled:
    default:
      break;
  }
}

void logSummary() {
  if (gTargetCount == 0) {
    return;
  }

  size_t upCount = 0;
  for (size_t i = 0; i < gTargetCount; ++i) {
    if (gStates[i].status == TargetStatus::Up) {
      ++upCount;
    }
  }

  logger::info(kTag, "--- Cycle #%lu summary (%u/%u UP) ---",
               static_cast<unsigned long>(gCycleCount),
               static_cast<unsigned int>(upCount),
               static_cast<unsigned int>(gTargetCount));

  for (size_t i = 0; i < gTargetCount; ++i) {
    const TargetConfig& target = gTargets[i];
    const TargetRuntimeState& state = gStates[i];
    logger::info(kTag, "  %-12s | %-7s | code=%4d | latency=%4lums | fails=%lu",
                 target.name,
                 statusToString(state.status),
                 state.lastHttpStatus,
                 static_cast<unsigned long>(state.lastLatencyMs),
                 static_cast<unsigned long>(state.consecutiveFailures));
  }
}

size_t getTargetCount() {
  return gTargetCount;
}

const TargetConfig* getTargetConfig(size_t index) {
  if (index >= gTargetCount) {
    return nullptr;
  }
  return &gTargets[index];
}

const TargetRuntimeState* getTargetState(size_t index) {
  if (index >= gTargetCount) {
    return nullptr;
  }
  return &gStates[index];
}

uint32_t getCycleCount() {
  return gCycleCount;
}

}  // namespace monitor
}  // namespace netwatch
