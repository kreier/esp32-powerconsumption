# ADR-0004: Automated Firmware Builds & Browser Flashing via GitHub Pages

- **Status:** Accepted
- **Date:** 2026-12-17

## Context

Contributors and testers should be able to flash the latest benchmark firmware onto supported ESP32 boards (starting with the LilyGO T-Display S2) without installing Arduino IDE, PlatformIO, or `esptool.py` locally.

## Decision

1. **CI Compilation (GitHub Actions)**:
   - Use `.github/workflows/build-and-pages.yml` with `arduino-cli` and the official `esp32:esp32` board core to compile `firmware/t-display-s2/` on every push to `main` (and on pull requests for build verification).
   - Export all flash partitions (`bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `firmware.bin`) as build artifacts.
2. **GitHub Pages Web Flasher**:
   - Publish `pages/` to GitHub Pages using the official `actions/deploy-pages` workflow.
   - Copy the compiled `.bin` files into the deployed site under `firmware/t-display-s2/` alongside a generated `manifest.json` (`chipFamily: "ESP32-S2"`).
   - Embed **ESP Web Tools** (powered by `esptool-js` over the browser's Web Serial API) in `pages/index.html` so users can connect their board via USB-C and flash directly from Chrome or Edge over HTTPS.

## Consequences

- Zero-install flashing experience for end users on HTTPS GitHub Pages.
- Every commit to `main` is automatically verified to compile and updates the live web flasher.
- Note for ESP32-S2 native USB: users may need to hold `BOOT (GPIO0)` and press `RST` to enter ROM bootloader mode if the board is not already in download mode.
