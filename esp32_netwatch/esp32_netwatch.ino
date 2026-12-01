#include "config.h"
#include "secrets.h"
#include "src/core/logger.h"
#include "src/core/system_metrics.h"
#include "src/core/watchdog.h"
#include "src/monitor/monitor_engine.h"
#include "src/network/ntp_sync.h"
#include "src/network/wifi_manager.h"

namespace {

constexpr const char* kTag = "APP";
uint32_t gLastMetricsMs = 0;

}  // namespace

void setup() {
  netwatch::logger::init(SERIAL_BAUD_RATE);

  netwatch::logger::info(kTag, "Booting %s v%s (config=%s)",
                         APP_NAME,
                         APP_VERSION,
                         USING_LOCAL_CONFIG ? "local" : "default");
  netwatch::logger::info(kTag, "Reset reason: %s | CPU: %lu MHz | Flash: %lu MB",
                         netwatch::metrics::getResetReasonString(),
                         static_cast<unsigned long>(ESP.getCpuFreqMHz()),
                         static_cast<unsigned long>(ESP.getFlashChipSize() / (1024UL * 1024UL)));

  netwatch::watchdog::init(WDT_TIMEOUT_SECONDS);
  netwatch::wifi::init(WIFI_SSID, WIFI_PASSWORD, WIFI_RECONNECT_INTERVAL_MS);
  netwatch::ntp::init(NTP_SERVER_PRIMARY,
                      NTP_SERVER_SECONDARY,
                      NTP_GMT_OFFSET_SEC,
                      NTP_DAYLIGHT_OFFSET_SEC);
  netwatch::monitor::init(MONITOR_TARGETS,
                          MONITOR_TARGET_COUNT,
                          CHECK_INTERVAL_MS,
                          HTTP_TIMEOUT_MS);
  netwatch::metrics::logSummary(netwatch::wifi::isConnected(), netwatch::wifi::getRssi());

  gLastMetricsMs = millis();
  netwatch::logger::info(kTag, "Core, network, and monitor initialization complete");
}

void loop() {
  netwatch::watchdog::feed();
  netwatch::wifi::update();
  const bool wifiConnected = netwatch::wifi::isConnected();
  netwatch::ntp::update(wifiConnected);
  netwatch::monitor::update(wifiConnected);

  const uint32_t nowMs = millis();
  if (nowMs - gLastMetricsMs >= METRICS_INTERVAL_MS) {
    gLastMetricsMs = nowMs;
    netwatch::metrics::logSummary(wifiConnected, netwatch::wifi::getRssi());
  }

  yield();
}
