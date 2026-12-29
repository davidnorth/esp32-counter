// Stage 2: hall sensor bring-up (display module still pending).
//
// The board in use is the 3144 switch module (has LED + resistor, KY-003
// style): digital, open-collector, active LOW, powered from 5V with the
// ESP32 internal pull-up on GPIO33. Counted on a falling-edge interrupt.
//
// The bare 49E board (no LED/resistor, KY-035 style) is the analog alternative:
// linear output idling near half supply - no clean transition, so it cannot
// use the hardware interrupt. If it is ever fitted instead, set
// HALL_SENSOR_TYPE to HALL_LINEAR; the linear path in loop() thresholds the
// analog reading and counts passes there.
//
// HALL_SENSOR_TYPE:
//   HALL_SWITCH  - digital switch, e.g. 3144 / KY-003 (open-collector, active
//                  LOW: output is pulled down while a magnet is present).
//   HALL_LINEAR  - linear analog sensor, e.g. 49E / KY-035 (output idles near
//                  half the supply; swings with field strength and polarity).
//   HALL_PROBE   - print raw ADC + mV + digital level, no assumptions; log it
//                  and run `tools/hall_classify.py` to tell boards apart.
//
// Display: TM1637 LED driver module, CLK = GPIO21, DIO = GPIO22. Set
// USE_DISPLAY to 1 once the module arrives (see platformio.ini for the lib).

#include <Arduino.h>

#define USE_DISPLAY 1
#if USE_DISPLAY
#include <TM1637.h>
static const int DISPLAY_CLK = 21;
static const int DISPLAY_DIO = 22;
static const uint8_t DISPLAY_DIGITS = 6;
static const uint8_t DISPLAY_BRIGHTNESS = 4;  // 0..7
static TM1637 display;
#endif

// ---- Sensor settings --------------------------------------------------------

// These are plain macros, not an enum: the selection below is used in #if.
#define HALL_SWITCH 0  // 3144 / KY-003 class: digital, open-collector, active LOW
#define HALL_LINEAR 1  // 49E / KY-035 class: analog, idles near half supply
#define HALL_PROBE 2   // print raw ADC + mV + digital level, no assumptions

// Pick one for the board that is wired in. HALL_PROBE makes no assumptions.
#define HALL_SENSOR_TYPE HALL_SWITCH

static const int HALL_PIN = 33;  // ADC1_CH5; digital + analog capable
static const int BUTTON_PIN = 25;  // reset button, active LOW, INPUT_PULLUP
static const uint32_t BUTTON_DEBOUNCE_MS = 30;

// Linear mode only: a reading farther than this many ADC counts from the idle
// (no-field) baseline counts as a magnet. Placeholder until measured. Watch
// `hall: raw=... mv=... offset=...` for a slow pass with a magnet and without
// to pick a value with margin.
static const int HALL_THRESHOLD = 300;

// ---- State ------------------------------------------------------------------

static volatile uint32_t pulseCount = 0;  // one per magnet pass

#if USE_DISPLAY
static uint32_t shownCount = 0;  // last value written to the display
#endif

static bool buttonRawLast = HIGH;
static bool buttonStable = HIGH;
static uint32_t buttonChangedAt = 0;

#if HALL_SENSOR_TYPE == HALL_LINEAR
static int hallBaseline = 2048;     // idle ADC level, learned at boot
static int hallDrift = 0;           // signed drift accumulator
static bool hallTriggered = false;
#endif

#if HALL_SENSOR_TYPE == HALL_SWITCH
static void IRAM_ATTR onHallPulse() {
  pulseCount = pulseCount + 1;
}
#endif

void setupHall() {
#if HALL_SENSOR_TYPE == HALL_SWITCH
  // Open-collector switch: internal pull-up to 3.3V holds HIGH when no magnet
  // even though the board is powered from 5V.
  pinMode(HALL_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(HALL_PIN), onHallPulse, FALLING);
  Serial.printf("hall: switch mode pin=%d pullup, falling-edge interrupt\n", HALL_PIN);

#elif HALL_SENSOR_TYPE == HALL_LINEAR
  analogReadResolution(12);
  analogSetPinAttenuation(HALL_PIN, ADC_11db);  // spans the 3.3V range
  pinMode(HALL_PIN, INPUT);
  long sum = 0;
  for (int i = 0; i < 64; i++) {
    sum += analogRead(HALL_PIN);
    delay(2);
  }
  hallBaseline = sum / 64;
  Serial.printf("hall: linear mode pin=%d baseline=%d threshold=%d\n",
                HALL_PIN, hallBaseline, HALL_THRESHOLD);

#elif HALL_SENSOR_TYPE == HALL_PROBE
  // Weak pull-up so an open-collector switch reads HIGH when idle; a linear
  // sensor drives the pin and is unaffected by it.
  analogReadResolution(12);
  analogSetPinAttenuation(HALL_PIN, ADC_11db);
  pinMode(HALL_PIN, INPUT_PULLUP);
  Serial.printf("hall: probe mode pin=%d (raw ADC + mV + digital level)\n", HALL_PIN);
#endif
}

void setupButton() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.printf("button: reset pin=%d pullup, active LOW\n", BUTTON_PIN);
}

static void updateButton() {
  int raw = digitalRead(BUTTON_PIN);
  if (raw != buttonRawLast) {
    buttonRawLast = raw;
    buttonChangedAt = millis();
  }
  if (raw != buttonStable && millis() - buttonChangedAt >= BUTTON_DEBOUNCE_MS) {
    buttonStable = raw;
    if (buttonStable == LOW) {
      noInterrupts();
      uint32_t before = pulseCount;
      pulseCount = 0;
      interrupts();
      Serial.printf("button: pressed, count reset %lu -> 0\n",
                    (unsigned long)before);
    } else {
      Serial.println("button: released");
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("coil-winder: hall bring-up");

#if USE_DISPLAY
  display.begin(DISPLAY_CLK, DISPLAY_DIO, DISPLAY_DIGITS);
  display.setBrightness(DISPLAY_BRIGHTNESS);
  display.displayInt(0, true);
  Serial.printf("display: tm1637 clk=%d dio=%d digits=%u\n",
                DISPLAY_CLK, DISPLAY_DIO, DISPLAY_DIGITS);
#endif

  setupHall();
  setupButton();
}

#if HALL_SENSOR_TYPE == HALL_LINEAR
static void updateLinearHall() {
  int raw = (int)analogRead(HALL_PIN);
  int offset = raw - hallBaseline;
  int magnitude = abs(offset);

  // Hysteresis: trigger at HALL_THRESHOLD, release at half that.
  bool now = hallTriggered ? (magnitude > HALL_THRESHOLD / 2)
                           : (magnitude > HALL_THRESHOLD);
  if (now != hallTriggered) {
    hallTriggered = now;
    if (now) {
      pulseCount = pulseCount + 1;
      Serial.printf("hall: MAGNET  raw=%d mv=%lu baseline=%d offset=%+d count=%lu\n",
                    raw, (unsigned long)analogReadMilliVolts(HALL_PIN),
                    hallBaseline, offset, (unsigned long)pulseCount);
    } else {
      Serial.printf("hall: clear   raw=%d mv=%lu baseline=%d offset=%+d\n",
                    raw, (unsigned long)analogReadMilliVolts(HALL_PIN),
                    hallBaseline, offset);
    }
  } else if (!hallTriggered) {
    // Track slow drift (warm-up, supply) while no magnet is present. The
    // baseline moves 1 count only after the offset has stayed on the same
    // side of a +/-8 dead band for 2*64 samples, so ADC noise doesn't wander it.
    if (offset > 8) {
      hallDrift++;
    } else if (offset < -8) {
      hallDrift--;
    } else if (hallDrift > 0) {
      hallDrift--;
    } else if (hallDrift < 0) {
      hallDrift++;
    }
    if (hallDrift >= 128 || hallDrift <= -128) {
      hallBaseline += (hallDrift > 0) ? 1 : -1;
      hallDrift = 0;
    }
  }
}
#endif

void loop() {
  static uint32_t last = 0;

  updateButton();

#if HALL_SENSOR_TYPE == HALL_LINEAR
  // Sample continuously so a fast magnet pass isn't missed between log lines.
  updateLinearHall();
#endif

#if USE_DISPLAY
  // Redraw only when the count changed: the bit-banged refresh takes a few ms.
  uint32_t countNow = pulseCount;
  if (countNow != shownCount) {
    shownCount = countNow;
    display.displayInt(countNow, true);
  }
#endif

  if (millis() - last < 200) {
    return;
  }
  last = millis();

#if HALL_SENSOR_TYPE == HALL_SWITCH
  int level = digitalRead(HALL_PIN);
  int btn = digitalRead(BUTTON_PIN);
  uint32_t count = pulseCount;  // single read, atomic 32-bit load on ESP32
  Serial.printf("hall: %s  level=%d count=%lu btn=%d\n",
                level == LOW ? "MAGNET" : "no magnet", level,
                (unsigned long)count, btn);

#elif HALL_SENSOR_TYPE == HALL_LINEAR
  int raw = (int)analogRead(HALL_PIN);
  Serial.printf("hall: raw=%d mv=%lu offset=%+d state=%s count=%lu\n",
                raw, (unsigned long)analogReadMilliVolts(HALL_PIN),
                raw - hallBaseline, hallTriggered ? "MAGNET" : "clear",
                (unsigned long)pulseCount);

#elif HALL_SENSOR_TYPE == HALL_PROBE
  // Read digital first: analogRead() switches the pin to analog mode on this
  // core, after which digitalRead() is no longer meaningful. Re-arm the input
  // each pass since the previous analogRead() changed the pin mode.
  pinMode(HALL_PIN, INPUT_PULLUP);
  int level = digitalRead(HALL_PIN);
  uint16_t raw = analogRead(HALL_PIN);
  uint32_t mv = analogReadMilliVolts(HALL_PIN);
  Serial.printf("sensor: level=%d raw=%u mv=%lu\n", level, raw, (unsigned long)mv);
#endif
}
