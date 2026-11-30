#include "config.h"
#include "src/core/logger.h"
#include "src/core/system_metrics.h"
#include "src/core/watchdog.h"

namespace {

constexpr const char* kTag = "APP";
uint32_t gLastMetricsMs = 0;

}  // namespace

void setup() {
  netwatch::logger::init(SERIAL_BAUD_RATE);

  netwatch::logger::info(kTag, "Booting %s v%s", APP_NAME, APP_VERSION);
  netwatch::logger::info(kTag, "Reset reason: %s | CPU: %lu MHz | Flash: %lu MB",
                         netwatch::metrics::getResetReasonString(),
                         static_cast<unsigned long>(ESP.getCpuFreqMHz()),
                         static_cast<unsigned long>(ESP.getFlashChipSize() / (1024UL * 1024UL)));

  netwatch::watchdog::init(WDT_TIMEOUT_SECONDS);
  netwatch::metrics::logSummary();

  gLastMetricsMs = millis();
  netwatch::logger::info(kTag, "Core initialization complete");
}

void loop() {
  netwatch::watchdog::feed();

  const uint32_t nowMs = millis();
  if (nowMs - gLastMetricsMs >= METRICS_INTERVAL_MS) {
    gLastMetricsMs = nowMs;
    netwatch::metrics::logSummary();
  }

  yield();
}
