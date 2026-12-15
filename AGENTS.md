# Coil winder — agent notes

Simple counter using a hall effect sensor.

## Hardware

- Board: generic ESP32 DevKit (`esp32dev`; esptool reports ESP32-D0WD-V3).
  CP2102 USB-UART bridge → `/dev/ttyUSB0`.
- Display: Freenove LCD 1602 (HD44780) on PCF8574 I2C backpack, address 0x27
  or 0x3F. Library: `marcoschwartz/LiquidCrystal_I2C`.
- Pin assignments: see @pin_reference.md. Use those pins; if wiring must be
  changed, update that file first.

## Spec

- Counter shows 0 on boot.
- Increments on hall sensor signal.
- Max shaft speed 1200 RPM = 20 rev/s = 50 ms per revolution. Count pulses in
  a hardware interrupt, never by polling the main loop. Keep the ISR tiny
  (increment a `volatile` counter only); LCD and Serial work stays in `loop()`.
- Momentary button resets counter to 0 (active LOW, `INPUT_PULLUP`).
- Assumes one magnet / one pulse per revolution unless told otherwise.

## Build, flash, serial

- PlatformIO Core lives at `~/.local/bin/pio` (pip `--user` install). Platform
  pinned in `platformio.ini` (`espressif32@8.0.0`, Arduino-ESP32 3.3.12) — do
  not bump without checking release notes.
- Build: `~/.local/bin/pio run`
- Flash: `~/.local/bin/pio run -t upload --upload-port /dev/ttyUSB0`
  (if the first attempt fails with "Failed to start stub flasher", just retry).
- Serial capture: `python3 tools/capture.py [seconds]` (115200 baud).
  Do **not** use `pio device monitor` from an agent shell — it requires a TTY.
  The CP210x driver here can replay bursts of a duplicated line when the port
  is opened; `capture.py` collapses consecutive duplicates. Don't print raw
  capture dumps to the terminal.
- USB permissions: udev rule `/etc/udev/rules.d/60-esp32-serial.rules` covers
  CP210x (`10c4:ea60`), CH340 (`1a86:7523`) and ESP32 native USB (`303a:*`);
  user `david` is in the `dialout` group. `sudo` needs a password — ask the
  user to run privileged commands.

## Firmware notes

- LCD init order: `Wire.begin(21, 22)`, `Wire.setClock(100000)`, then
  `lcd.init()`, `lcd.backlight()`. (The library's `init()` calls `Wire.begin()`
  with no args, which resolves to the same 21/22 defaults.)
- I2C is slow: only redraw the LCD when the counter changes, don't `clear()`
  on every update (flicker), overwrite fixed-width fields instead.
- The sketch scans the I2C bus at boot and reports over Serial when the
  backpack is missing; keep that diagnostic.
- Current state: `src/main.cpp` is the LCD hello-world + I2C diagnostic.
  LCD not detected yet at last check (`i2c scan: 0 device(s)`).
- Hall sensor is a bare 3-pin part; exact type unknown (magnifier pending).
  Could be digital switch (open-collector, e.g. A3144) or linear analog
  (e.g. 49E). GPIO33 handles both; confirm the sensor type before writing the
  counting code and keep the input mode easy to switch.
