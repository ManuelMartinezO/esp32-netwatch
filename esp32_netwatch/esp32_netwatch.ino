#include "config.h"

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  delay(200);

  Serial.println();
  Serial.print(F("[INFO] Booting "));
  Serial.print(APP_NAME);
  Serial.print(F(" v"));
  Serial.println(APP_VERSION);
  Serial.println(F("[INFO] Phase 0 skeleton ready. Core modules will be added in Phase 1."));
}

void loop() {
  // Non-blocking orchestration loop (Phase 1)
}
