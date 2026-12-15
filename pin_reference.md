# Pin reference — generic ESP32 DevKit (`esp32dev`)

Keep this file and the firmware in sync. Display pins are in use; the hall
sensor and reset button pins are the assigned wiring plan (mark them confirmed
once wired).

| Function | ESP32 pin | Notes |
|---|---|---|
| TM1637 CLK | GPIO21 | 2-wire serial clock (was LCD I2C SDA) |
| TM1637 DIO | GPIO22 | 2-wire serial data (was LCD I2C SCL) |
| TM1637 VCC | 3V3 or 5V | Module has onboard regulator/current limiting; 3V3 logic is fine from the ESP32 |
| TM1637 GND | GND | |
| Hall sensor OUT | GPIO33 | ADC1_CH5. In use as digital interrupt input for the 3144 switch board; also works as analog input for the 49E linear board. Internal pull-up available. |
| Hall sensor VCC | 5V (3144 in use) | 3144 needs 4.5V min; its open-collector OUT is pulled up to 3.3V by GPIO33's internal pull-up, never pull up to 5V. The 49E board instead takes 3V3. |
| Hall sensor GND | GND | |
| Reset button | GPIO25 | Other side to GND. Configure `INPUT_PULLUP`; pressed = LOW. No external resistor needed. |

## Display

- TM1637 6-digit 7-segment LED module. 2-wire serial (CLK, DIO), write-only —
  no address, no ACK, so it cannot be scanned or detected in software.
  Library: `robtillaart/TM1637_RT`.
- Most modules have onboard pull-ups on CLK/DIO; if not, ESP32 internal
  pull-ups are adequate. Library default timing (10 µs bit delay) works.
- Each digit order is fixed by the module; if digits appear reversed or
  scrambled, adjust with `display.setDigitOrder(...)`.
- Superseded: Freenove LCD 1602 (HD44780 + PCF8574 I2C backpack) — not used
  in the current wiring.

## Hall sensor boards (both on hand, identified by IC marking)

- **3144 board (in use)**: has LED + resistor on the PCB. Digital unipolar
  switch (A3144/3144 class, KY-003 style), open-collector, active LOW,
  non-latching. VCC from **5V** (min 4.5 V) — the 3.3 V rail is below spec.
  GPIO33 `INPUT_PULLUP` provides the only pull-up (to 3.3 V); never an
  external pull-up to 5 V. Triggers on south pole facing the marked face.
  Pin order (KY-003): `-` = GND, middle = VCC, `S` = signal.
- **49E board (spare)**: bare 3-pin, no LED/resistor (KY-035 style), linear
  analog output idling near half supply; works from 3.3 V; needs an ADC
  threshold in `loop()`, not an interrupt.
- Pin order varies between clones. Check the marked face/silkscreen for
  VCC / GND / OUT before powering — reversed supply destroys the sensor.
  GPIO33 supports both boards, so the wire position does not change.

## Pins avoided (and why)

- GPIO0: BOOT button on the DevKit.
- GPIO2: onboard LED on most DevKits.
- GPIO1 / GPIO3: UART0 (USB serial).
- GPIO6–11: internal SPI flash.
- GPIO12 / GPIO15: strapping pins (boot voltage / log behaviour).
- GPIO34–39: input-only, no internal pull-up — unusable for the button or a
  digital hall sensor that relies on `INPUT_PULLUP`.
