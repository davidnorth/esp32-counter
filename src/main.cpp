// Stage 1+2: I2C bus scan + LCD hello world with diagnostics on Serial.
// LCD: HD44780 16x2 on a PCF8574 I2C backpack (0x27 or 0x3F).
// SDA = GPIO21, SCL = GPIO22 (ESP32 defaults).

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

static const int I2C_SDA = 21;
static const int I2C_SCL = 22;
static const uint8_t LCD_ADDRS[] = {0x27, 0x3F};  // PCF8574 / PCF8574A backpacks

static LiquidCrystal_I2C *lcd = nullptr;
static uint8_t lcdAddr = 0;

static uint8_t scanBus(uint8_t found[], uint8_t maxFound) {
  uint8_t n = 0;
  for (uint8_t addr = 1; addr < 127 && n < maxFound; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      found[n++] = addr;
    }
  }
  return n;
}

static void logScan() {
  uint8_t found[8];
  uint8_t n = scanBus(found, sizeof(found));
  Serial.printf("i2c scan: %u device(s)", n);
  for (uint8_t i = 0; i < n; i++) {
    Serial.printf(" 0x%02X", found[i]);
  }
  Serial.println();
}

static bool tryInitLcd() {
  for (uint8_t i = 0; i < sizeof(LCD_ADDRS); i++) {
    uint8_t addr = LCD_ADDRS[i];
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0) {
      continue;
    }

    lcdAddr = addr;
    lcd = new LiquidCrystal_I2C(addr, 16, 2);
    lcd->init();
    lcd->backlight();
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print("Hello, world!");
    lcd->setCursor(0, 1);
    lcd->print("coil winder");
    Serial.printf("lcd: init ok at 0x%02X\n", lcdAddr);
    return true;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("coil-winder: lcd hello");

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);
  logScan();

  if (!tryInitLcd()) {
    Serial.println("lcd: NOT FOUND (expected 0x27 or 0x3F) - check 5V, GND, SDA=21, SCL=22");
  }
}

void loop() {
  static uint32_t last = 0;

  if (millis() - last >= 2000) {
    last = millis();
    if (lcd) {
      Serial.printf("heartbeat lcd=0x%02X\n", lcdAddr);
    } else {
      logScan();
      if (tryInitLcd()) {
        Serial.println("lcd: appeared, initialized");
      }
    }
  }
}
