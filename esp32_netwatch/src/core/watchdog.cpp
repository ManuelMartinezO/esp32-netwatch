#include "watchdog.h"

#include "logger.h"

#include <esp_err.h>
#include <esp_idf_version.h>
#include <esp_task_wdt.h>

namespace netwatch {
namespace watchdog {

namespace {

constexpr const char* kTag = "WDT";
bool gEnabled = false;

}  // namespace

bool init(uint32_t timeoutSeconds) {
  if (timeoutSeconds == 0) {
    logger::warn(kTag, "Timeout is 0s; Watchdog disabled");
    gEnabled = false;
    return false;
  }

  esp_err_t err = ESP_OK;

#if ESP_IDF_VERSION_MAJOR >= 5
  esp_task_wdt_config_t config = {};
  config.timeout_ms = timeoutSeconds * 1000U;
  config.idle_core_mask = 0;
  config.trigger_panic = true;

  err = esp_task_wdt_init(&config);
  if (err == ESP_ERR_INVALID_STATE) {
    // Already initialized by Arduino core; reconfigure timeout cleanly
    err = esp_task_wdt_reconfigure(&config);
  }
#else
  err = esp_task_wdt_init(timeoutSeconds, true);
#endif

  if (err != ESP_OK) {
    logger::error(kTag, "Failed to initialize TWDT (err=0x%x)", static_cast<unsigned int>(err));
    gEnabled = false;
    return false;
  }

  err = esp_task_wdt_add(nullptr);
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    logger::error(kTag, "Failed to subscribe loopTask to TWDT (err=0x%x)", static_cast<unsigned int>(err));
    gEnabled = false;
    return false;
  }

  gEnabled = true;
  logger::info(kTag, "Task Watchdog active (timeout=%lus)", static_cast<unsigned long>(timeoutSeconds));
  return true;
}

void feed() {
  if (!gEnabled) {
    return;
  }
  esp_task_wdt_reset();
}

bool isEnabled() {
  return gEnabled;
}

}  // namespace watchdog
}  // namespace netwatch
