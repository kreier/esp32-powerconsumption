# ADR-0001: Agentic Repository Structure & Multi-MCU Benchmark Strategy

- **Status:** Accepted
- **Date:** 2026-12-17

## Context

The repository benchmarks power consumption across a wide range of Espressif MCU families (`esp32`, `esp32s2`, `esp32s3`, `esp32c3`, `esp32c5`, `esp32c6`, and others) and development boards. As the project grows from standalone serial-driven Arduino sketches to display-equipped test targets, automated CI firmware builds, browser-based flashing, and eventually an automated INA3221 power-measurement station, both human contributors and AI coding agents need clear, machine-readable conventions and architectural boundaries.

## Decision

1. **Agentic Repository Conventions**:
   - Maintain `AGENTS.md` at the repository root as the entry point for AI agents and contributors.
   - Record all major architectural, hardware-interface, and workflow decisions as ADRs in `docs/adr/`.
2. **Firmware Organization**:
   - `arduino/`: Retains standalone, serial-controlled benchmark sketches (such as `arduino/powerconsumption/powerconsumption.ino`) for quick testing on headless boards across MCU families.
   - `firmware/`: Holds dedicated, board-specific firmware projects (starting with `firmware/t-display-s2/`) with explicit pin mappings, display/button UX, and CI build targets.
3. **Web & CI Integration**:
   - `.github/workflows/` automates compilation of firmware targets and deployment of `pages/` to GitHub Pages.
   - `pages/` hosts the browser-based firmware flasher and future local-station web interface.

## Consequences

- Agents and contributors have a single source of truth for pinouts, UX rules, and build pipelines.
- Existing standalone Arduino sketches in `arduino/` remain intact and usable in the Arduino IDE.
- Each new board target under `firmware/` can be independently built by CI and exposed in the GitHub Pages flasher.
