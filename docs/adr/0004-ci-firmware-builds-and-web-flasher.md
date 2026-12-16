# ADR-0004: Automated Firmware Builds & Browser Flashing via GitHub Pages

- **Status:** Accepted
- **Date:** 2026-12-17

## Context

Contributors and testers should be able to flash the latest benchmark firmware onto supported ESP32 boards (starting with the LilyGO T-Display S2) without installing Arduino IDE, PlatformIO, or `esptool.py` locally.

## Decision

1. **CI Compilation (GitHub Actions)**:
   - Use `.github/workflows/build-and-pages.yml` with **PlatformIO** (`pio run -d firmware/t-display-s2`) on every push to `main` and on pull requests.
   - Use `.github/workflows/release-firmware.yml` (triggered on `v*` tags or manual dispatch) to publish downloadable `.bin` / `.zip` assets and `SHA256SUMS.txt` as a GitHub Release via `gh release`.
   - All workflows use Node 24-compatible action versions (`actions/checkout@v6`, `actions/setup-python@v6`, `actions/upload-artifact@v6`, `actions/configure-pages@v5`, `actions/upload-pages-artifact@v3`, `actions/deploy-pages@v5`).
2. **GitHub Pages Web Flasher & Downloads**:
   - Publish `pages/` to GitHub Pages using `actions/deploy-pages@v5`.
   - Copy the compiled `.bin` files (including `t-display-s2-merged.bin` and `SHA256SUMS.txt`) into `firmware/t-display-s2/` alongside `manifest.json` (`chipFamily: "ESP32-S2"`).
   - Embed **ESP Web Tools** (powered by `esptool-js` over the browser's Web Serial API) and direct binary download links in `pages/index.html`.

## Consequences

- Zero-install flashing experience for end users on HTTPS GitHub Pages.
- Every commit to `main` is automatically verified to compile and updates the live web flasher.
- Note for ESP32-S2 native USB: users may need to hold `BOOT (GPIO0)` and press `RST` to enter ROM bootloader mode if the board is not already in download mode.
