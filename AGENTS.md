# AGENTS.md — ESP32 Power Consumption Repository

This repository is structured as an **agentic repository** with **Architecture Decision Records (ADRs)** in [`docs/adr/`](docs/adr/README.md). Coding agents and human contributors should read the relevant ADRs before making architectural, hardware-pinout, or CI/CD changes.

## Repository Layout

| Path | Purpose |
|---|---|
| `AGENTS.md` | Instructions and conventions for AI agents and contributors |
| `docs/adr/` | Architecture Decision Records (`0001-...` onward) |
| `arduino/` | Standalone Arduino sketches for serial-controlled multi-board benchmarks |
| `firmware/` | Board-specific production/benchmark firmware projects (e.g., `firmware/t-display-s2/`) |
| `pages/` | Static GitHub Pages site featuring the browser-based ESP Web Tools (`esptool-js`) flasher and future station UI |
| `.github/workflows/` | GitHub Actions workflows for compiling firmware binaries and deploying GitHub Pages |

## Architectural & Hardware Conventions

1. **ADRs First**: Any significant change to firmware architecture, hardware interfaces, power-measurement protocols, or deployment pipelines must be recorded in `docs/adr/` following [`docs/adr/README.md`](docs/adr/README.md).
2. **Board & MCU Coverage**: The project targets multiple Espressif MCU families (`esp32`, `esp32s2`, `esp32s3`, `esp32c3`, `esp32c5`, `esp32c6`, and others). Standalone headless sketches live in `arduino/`; display-equipped and station firmwares live in `firmware/<board-slug>/`.
3. **Display-Equipped Firmware UX (One-Button Standard)**:
   - Controlled by a single button (`GPIO0` / BOOT on boards without dedicated user buttons).
   - **Short press** (300 ms debounce): Cycle through menu items.
   - **Long press** (≥ 800 ms): Activate the selected power mode / action.
   - Standard power modes run for **30 seconds** (unless interrupted or deep-sleep resets the MCU).
4. **T-Display S2 (LilyGO T8-S2) Hardware Mapping**:
   - MCU: `ESP32-S2` (with 8 MB PSRAM, USB-CDC / OTG).
   - Display: `ST7789` 135×240 (`BL=33`, `CS=34`, `MOSI=35`, `SCLK=36`, `DC=37`, `RST=38`, `MISO=4`).
   - TF / MicroSD: `CS=10`, `MOSI=11`, `SCK=12`, `MISO=13`.
   - Power Rail Enable: `GPIO14` must be driven `HIGH` to enable peripheral power and battery voltage divider reading.
   - Battery ADC: `GPIO9` via 100kΩ / 100kΩ voltage divider (multiply ADC reading by `2.0`).
   - Button: `GPIO0` (active LOW, `INPUT_PULLUP`).
5. **CI/CD & Web Flashing**:
   - GitHub Actions compiles `firmware/t-display-s2/` using `arduino-cli` (or PlatformIO) into flashable `.bin` artifacts (`bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `firmware.bin` or merged binary).
   - The `pages/` directory is published to GitHub Pages together with compiled firmware binaries and `manifest.json` for `esp-web-tools` (`esptool-js`) browser flashing over Web Serial (HTTPS).

## Agent Working Rules

- Never guess pinouts or flash offsets; verify against existing ADRs or board documentation.
- Keep `arduino/` standalone sketches compatible with standard Arduino IDE / `arduino-cli`.
- Ensure any new firmware added under `firmware/` is wired into `.github/workflows/` and `pages/` manifest generation so it remains flashable from GitHub Pages.
- Update `docs/adr/README.md` whenever a new ADR is added.
