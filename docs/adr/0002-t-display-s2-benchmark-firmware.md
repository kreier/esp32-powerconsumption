# ADR-0002: T-Display S2 (LilyGO T8) Single-Button Power Benchmark Firmware

- **Status:** Accepted
- **Date:** 2026-12-17

## Context

The first dedicated display-equipped target is the **LilyGO T-Display S2** (also labeled **TTGO T8 ESP32-S2**), featuring:
- `ESP32-S2` MCU (with 8 MB PSRAM and native USB-C)
- `ST7789` 1.14-inch 135×240 IPS TFT display
- Onboard TF (MicroSD) card reader
- LiPo battery connector with ADC monitoring

Unlike headless serial benchmarks, a display-equipped board can operate untethered on battery or inline USB power meters without requiring a serial terminal to select tests.

## Decision

1. **Hardware Pin Mapping (LilyGO T-Display S2 / T8-S2)**:
   - **ST7789 Display**: `BL=GPIO33`, `CS=GPIO34`, `MOSI=GPIO35`, `SCLK=GPIO36`, `DC=GPIO37`, `RST=GPIO38`, `MISO=GPIO4`.
   - **TF / MicroSD Reader**: `CS=GPIO10`, `MOSI=GPIO11`, `SCK=GPIO12`, `MISO=GPIO13`.
   - **Power Rail / Battery**: `GPIO14` is driven `HIGH` at startup to enable peripheral power and the battery voltage divider; `GPIO9` reads the LiPo battery voltage via a 100kΩ / 100kΩ voltage divider (2× scaling).
   - **Control Button**: `GPIO0` (BOOT button), configured as `INPUT_PULLUP` (active `LOW`).

2. **Standard One-Button Display UX**:
   - **Short press** (300 ms debounce): Advances through the menu options.
   - **Long press** (≥ 800 ms): Activates the currently highlighted test mode.

3. **30-Second Power Benchmark Modes**:
   - **Wi-Fi On**: Wi-Fi STA enabled (idle, disconnected) for 30 s.
   - **Wi-Fi Scan**: Active 2.4 GHz channel scanning for 30 s.
   - **Light Sleep**: Timer-based light sleep for 30 s (display backlight off).
   - **Deep Sleep**: Timer-based deep sleep for 30 s (display off, `GPIO14` released/low, wakes via timer reset).
   - **Display On / Off**: Toggle backlight/display state and hold for 30 s to measure display draw contribution.
   - **Reduced Frequency**: Lower CPU frequency (80 MHz vs 240 MHz) with Wi-Fi off for 30 s.
   - **80 MHz + Display Off**: Combined reduced CPU frequency (80 MHz) with Wi-Fi, backlight, and ST7789 panel off for 30 s.

4. **Dual Build Compatibility**:
   - `firmware/t-display-s2/t-display-s2.ino` is directly usable in Arduino IDE / `arduino-cli`.
   - `firmware/t-display-s2/platformio.ini` + `src/main.cpp` wrap the same source for PlatformIO builds.

## Consequences

- Provides a consistent one-button interaction model that can be reused across future display-equipped ESP32 boards (`ESP32`, `ESP32-S3`, `ESP32-C3`, `ESP32-C6`).
- Battery voltage can be monitored directly on-screen (when `GPIO14` is `HIGH`) during untethered tests.
- Deep sleep resets the ESP32-S2 on wake-up, so wake-up cause is detected and displayed on boot.
