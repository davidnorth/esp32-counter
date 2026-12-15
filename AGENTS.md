# Coil winder — agent notes

Simple counter using a hall effect sensor.

## Hardware

- Board: generic ESP32 DevKit (`esp32dev`; esptool reports ESP32-D0WD-V3).
  CP2102 USB-UART bridge → `/dev/ttyUSB0`.
- Display: TM1637 6-digit 7-segment LED module on GPIO21 (CLK) / GPIO22 (DIO).
  Library: `robtillaart/TM1637_RT` (6-digit; `displayInt(v, true)` hides leading
  zeros). Write-only 2-wire bus — no I2C, no presence detection possible.
- Pin assignments: see @pin_reference.md. Use those pins; if wiring must be
  changed, update that file first.

## Spec

- Counter shows 0 on boot.
- Increments on hall sensor signal.
- Max shaft speed 1200 RPM = 20 rev/s = 50 ms per revolution. Count pulses in
  a hardware interrupt, never by polling the main loop. Keep the ISR tiny
  (increment a `volatile` counter only); display and Serial work stays in `loop()`.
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

- Display init: `display.begin(21, 22, 6)` then `setBrightness(0..7)`.
  The full refresh is a few ms bit-banged, so only redraw when the counter
  changes. Refresh happens in `loop()` only, never in the ISR.
- TM1637 has no ACK/address: the display shows nothing if miswired, and
  there is no scan diagnostic. If digits are scrambled, fix with
  `setDigitOrder()`.
- Current state: `src/main.cpp` is the hall bring-up sketch (display module
  pending, `USE_DISPLAY 0`). `HALL_SENSOR_TYPE HALL_SWITCH` on the 3144 board:
  `INPUT_PULLUP` + `attachInterrupt(FALLING)`, ISR only does `pulseCount++`,
  `loop()` logs every 200 ms. Reset button + real counting not written yet.
- Hall boards on hand (identified from the IC package markings):
  - **3144 board** (has LED + resistor, KY-003 style) — IN USE. Digital
    unipolar switch, open-collector, active LOW, non-latching. Power VCC from
    **5V** (rated 4.5–24 V; may not switch reliably at 3.3 V); GPIO33's
    internal pull-up to 3.3 V is the only pull-up, never pull up to 5 V.
    Responds to the south pole on the marked face. KY-003 pin order: `-` GND,
    middle VCC, `S` signal.
  - **49E board** (bare, no LED/resistor, KY-035 style) — spare. Linear analog,
    idles ~half supply, swings with field strength/polarity. Can't use the
    hardware interrupt; `HALL_LINEAR` in the sketch thresholds the ADC in
    `loop()` if it is ever fitted instead.
- Display remains `USE_DISPLAY 0`; flip to 1 when the TM1637 arrives.
- Real counting + reset button are not written yet; the bring-up sketch only
  logs `pulseCount` (up to 2 on the first boot lines - the 5V-powered sensor
  board can produce one or two edges during power-up; ignore them once real
  counting starts).
