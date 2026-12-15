# Pin reference — generic ESP32 DevKit (`esp32dev`)

Keep this file and the firmware in sync. LCD pins are in use; the hall sensor
and reset button pins are the assigned wiring plan (mark them confirmed once
wired).

| Function | ESP32 pin | Notes |
|---|---|---|
| LCD backpack SDA | GPIO21 | I2C data (ESP32 default) |
| LCD backpack SCL | GPIO22 | I2C clock (ESP32 default) |
| LCD backpack VCC | 5V / VIN | LCD logic + backlight need 5V, not 3V3 |
| LCD backpack GND | GND | |
| Hall sensor OUT | GPIO33 | ADC1_CH5. Works as analog input (linear sensor, e.g. 49E) or digital interrupt input (switch-type, e.g. A3144). Internal pull-up available. |
| Hall sensor VCC | 3V3 | If the sensor supports 3.3V (49E does). If it needs 5V (A3144: 4.5V min), power it from 5V and keep OUT at 3.3V — open-collector output needs a pull-up resistor to 3V3, never to 5V. |
| Hall sensor GND | GND | |
| Reset button | GPIO25 | Other side to GND. Configure `INPUT_PULLUP`; pressed = LOW. No external resistor needed. |

## LCD

- Freenove LCD 1602: HD44780 controller on a PCF8574 (0x27) or PCF8574A (0x3F)
  I2C backpack. Library: `marcoschwartz/LiquidCrystal_I2C`.
- Backpack logic is 5V-powered; ESP32 I2C lines are 3.3V, which works with the
  backpack in practice (Freenove's own ESP32 examples wire it this way).

## Hall sensor board (3-pin, no extra components)

- Pin order varies between parts. Check the marked face/silkscreen for
  VCC / GND / OUT before powering — reversed supply destroys the sensor.
- Type is not yet confirmed (needs a magnifier): digital latch/switch
  (e.g. A3144, OH3144) vs linear analog (e.g. 49E). GPIO33 supports both, so
  wiring does not change.

## Pins avoided (and why)

- GPIO0: BOOT button on the DevKit.
- GPIO2: onboard LED on most DevKits.
- GPIO1 / GPIO3: UART0 (USB serial).
- GPIO6–11: internal SPI flash.
- GPIO12 / GPIO15: strapping pins (boot voltage / log behaviour).
- GPIO34–39: input-only, no internal pull-up — unusable for the button or a
  digital hall sensor that relies on `INPUT_PULLUP`.
