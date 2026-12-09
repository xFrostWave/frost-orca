# Changelog

All notable changes to **Frost // Orca Bruce** will be documented in this file.

## [v1.2.0] - 2026-12-09

### Added
- **Orca Sentry Mode (`SENTRY` — 3rd screen via `GPIO 14`)**:
  - Live motion-alert dashboard with a horizontal signal-strength meter, event counter, peak score, and scrolling table of the latest 6 surge events.
  - Animated **pixel-art Albino Frost Orca** mascot (`PROGMEM` 24x18 @ 2x) with rising frost bubbles while armed and expanding sonar alert rings + flashing HUD border on `[SURGE // LOGGED!]`.
  - Persistent event logging to `/orca_sentry.log` on SD card (with automatic LittleFS fallback, 32 KB size cap, 4-second anti-spam cooldown, and `GPIO 0` long-press clear).
- **Frost HUD Polish**: Added corner HUD brackets on `1D-CSI` and `SENTRY` views plus a live RX packet pulse indicator in the top bar.

### Fixed
- Set `returnToMenu = true` on Orca Sonar exit so `wifi_atk_menu()` does not automatically spawn the background `BruceAttack` AP upon leaving the module.

## [v1.1.0] - 2026-12-08

### Added
- **3 Sensitivity Presets (`LOW / MED / HIGH`)**: Long-press `GPIO 14` in `1D-CSI` mode to cycle deadzone and gain presets on the fly, with a persistent `[LOW]/[MED]/[HI]` top-bar indicator and bottom-bar status notification.
- **Instant Re-Calibration**: Long-press `GPIO 0` in `1D-CSI` mode to re-measure the ambient RF noise floor without exiting Orca Sonar.
- **Frost-Orca Layered Wave & Peak-Hold Trail**: Added smooth envelope filtering, 3-tier ocean-cyan to soft ice-white symmetric column shading, and a decaying Peak-Hold contour with differential redraws (`320x170` flicker-free).

## [v1.0.0] - 2026-12-08

### Added
- **Orca Sonar (`src/orca_sonar.h`)**:
  - `1D-CSI` passive Wi-Fi CSI motion detection using 49 HT20 subcarriers with AGC-normalized L1 differential processing (`IRAM_ATTR` + FreeRTOS spinlock).
  - Automatic Wi-Fi channel scanning, active OFDM Probe Request illumination, adaptive noise calibration, and real-time `320x170` column waveform UI.
  - `2D-MAP` polar radar mode (`GPIO 14` toggle) with `HLK-LD2450` UART mmWave and `ESP-NOW` external sensor integration hooks.
- **Frost // Orca Boot & Screensaver (`src/orca_boot.h`)**:
  - Custom `FROST // ORCA` startup animation integrated into `src/main.cpp`.
  - Custom Chibi Orca screensaver integrated into `src/core/powerSave.cpp`.
- **Menu & Build Integration**:
  - Added `Orca Sonar` under `WiFi -> Wifi Atks` in `src/modules/wifi/wifi_atks.cpp`.
  - Configured `lilygo-t-display-s3` in `platformio.ini`.
  - Added clean `.gitignore` rules for PlatformIO build artifacts and merged `.bin` outputs.

### Fixed
- Preserved ESP32 NVS Wi-Fi credentials on Orca Sonar exit (`WiFi.disconnect(true, false)`).
- Removed temporary debug text and red test line overlay from the `1D-CSI` view.
