// Stage 0: prove the toolchain, upload, and serial monitor all work.
// Prints a heartbeat on Serial and blinks GPIO2 (onboard LED on most DevKits).

#include <Arduino.h>

static const int LED_PIN = 2;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  // On native-USB ESP32 boards Serial may take a moment to come up.
  const uint32_t start = millis();
  while (!Serial && millis() - start < 3000) {
    delay(10);
  }

  Serial.println();
  Serial.println("coil-winder: stage 0 boot");
  Serial.printf("chip=%s cores=%d flash=%u MHz=%u\n",
                ESP.getChipModel(), ESP.getChipCores(),
                (unsigned)ESP.getFlashChipSize(), (unsigned)getCpuFrequencyMhz());
}

void loop() {
  static uint32_t count = 0;
  static uint32_t last = 0;

  digitalWrite(LED_PIN, count % 2);

  if (millis() - last >= 1000) {
    last = millis();
    Serial.printf("alive %lu uptime_ms=%lu\n", (unsigned long)count, (unsigned long)millis());
    count++;
  }
}
