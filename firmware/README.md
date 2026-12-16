# Firmware Targets

This directory contains board-specific, display-equipped, and station firmware projects.
For standalone serial-controlled sketches across generic ESP32 boards, see [`../arduino/`](../arduino/).

## Available Firmware

| Target | Board / MCU | Description | ADR |
|---|---|---|---|
| [`t-display-s2/`](t-display-s2/t-display-s2.ino) | LilyGO T-Display S2 (T8-S2, ESP32-S2) | ST7789 display, TF-card check, LiPo ADC (`GPIO9`/`GPIO14`), single-button (`GPIO0`) 30s power modes (Arduino INO & PlatformIO) | [ADR-0002](../docs/adr/0002-t-display-s2-benchmark-firmware.md) |

## Building T-Display S2

- **PlatformIO**: `pio run -d firmware/t-display-s2`
- **Arduino IDE**: Open `firmware/t-display-s2/t-display-s2.ino`, select **ESP32S2 Dev Module** (PSRAM enabled), and install `Adafruit ST7735 and ST7789 Library` + `Adafruit GFX Library`.

## Planned Firmware

- `t-display-station/`: Automated 3-channel INA3221 + dual-relay + PWM load battery/board test station with Wi-Fi API and CSV/JSON/Excel export ([ADR-0003](../docs/adr/0003-t-display-automated-test-station.md)).
