# ADR-0003: T-Display Automated Power & Battery Test Station

- **Status:** Proposed
- **Date:** 2026-12-17

## Context

Measuring ESP32 boards and battery charge/discharge curves manually with USB power meters is slow and error-prone. A dedicated automated test station built around a T-Display ESP32 controller can automate power profiling, battery capacity testing, and safety cutoffs.

## Decision

Design a dedicated **T-Display Power & Battery Test Station** (to be implemented in a future `firmware/t-display-station/` target) with the following architecture:

1. **Three-Channel Sensing (`INA3221`)**:
   - **Channel 1 — Input**: Supply / charger input voltage and current.
   - **Channel 2 — Test Object**: DUT (ESP32 board or battery under test) voltage and current.
   - **Channel 3 — Output**: Load output voltage and current.
2. **Relay & Programmable Load Control**:
   - **Two Relays**: Independent control to connect/disconnect the **Input** and **Output** paths.
   - **PWM-Driven Load**: Programmable load on the output channel controlled via PWM from the T-Display ESP32 (supporting both constant/fixed-resistance discharge and variable load profiles).
3. **Battery Charge & Discharge Capacity Testing**:
   - **Charging mode** (Input → Test Object): Integrate current/energy over time to determine charge capacity (mAh / Wh).
   - **Discharging mode** (Test Object → Output): Integrate current/energy over time while logging voltage and current curves.
   - **Safety Cutoff**: Automatically open the output relay / disable the PWM load when the test object voltage drops below a configurable threshold.
4. **Connectivity, Data Export & Dual UI**:
   - **On-Device UI**: Status, live channel readings, and basic controls on the T-Display screen.
   - **Local Wi-Fi & HTTP/JSON API**: Station connects to local Wi-Fi and exposes REST endpoints for remote control, live telemetry, and data export in **CSV**, **JSON**, and **Excel-compatible (`.xlsx` / `.csv`)** formats.
   - **GitHub Pages Web UI**: The `pages/` frontend can target the station's local IP address to provide a rich browser dashboard, live charts, and export tools.

## Consequences

- Enables repeatable, unattended ESP32 power benchmarks and LiPo capacity characterization.
- Keeps heavy charting and spreadsheet export logic off the microcontroller by delegating rich UI rendering to the GitHub Pages web app talking to the station's local IP API.
- Requires CORS headers on the station's HTTP API so the HTTPS-hosted GitHub Pages UI (or local HTTP origin) can communicate cleanly with the station.
