# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-12-17

### Added
- **Agentic Repository & ADRs**: Added `AGENTS.md` and Architecture Decision Records (`docs/adr/0001`–`0004`) covering multi-MCU benchmark strategy, T-Display S2 firmware UX/pinout, future INA3221 automated test station, and CI/Pages flashing.
- **LilyGO T-Display S2 (`T8-S2`) Firmware** (`firmware/t-display-s2/`):
  - Single-button (`GPIO0` / BOOT) menu navigation with 300 ms anti-bounce short press and ≥ 800 ms long press activation (plus early abort).
  - ST7789 135×240 display support, TF/MicroSD card detection (`GPIO10`–`13`), and LiPo battery voltage monitoring (`GPIO9` via 100kΩ/100kΩ divider enabled by `GPIO14`).
  - Eight 30-second power modes: `Wi-Fi On`, `Wi-Fi Scan`, `Light Sleep`, `Deep Sleep`, `Display Off`, `Display On`, `Low Freq 80MHz`, and `80MHz + Disp Off`.
  - Dual build support for both Arduino IDE (`t-display-s2.ino`) and PlatformIO (`platformio.ini` + `src/main.cpp`).
- **GitHub Actions CI & Releases**:
  - `.github/workflows/build-and-pages.yml` builds firmware with PlatformIO, generates `SHA256SUMS.txt` and `manifest.json`, and deploys to GitHub Pages.
  - `.github/workflows/release-firmware.yml` publishes downloadable `.bin` binaries, `.zip` archive, and `SHA256SUMS.txt` on tagged releases.
- **GitHub Pages Web Flasher** (`pages/index.html`):
  - Browser-based Web Serial flashing via ESP Web Tools (`esptool-js`), direct merged binary download (`0x0`), SHA256 checksums, and local station API placeholder.
