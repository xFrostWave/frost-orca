# Changelog

All notable changes to **Frost // Orca Bruce** will be documented in this file.

## [v1.9.0] - 2026-12-21

### Orca Pet
- Added BOOP, BYTE and SONAR to Companion, with live mood and energy bars. SKINS opens the costume selector.
- Added a CRC-protected care record in `orca_pet` alongside the existing XP and costume records. Changes save on exit or after a 45-second cooldown.
- Added procedural Bubble Blowing, Stretch/Yawn and Mini Flip animations. Either button interrupts them immediately.
- Verified on a LILYGO T-Display-S3, including reboot persistence, wake controls and existing Level 20 progress and costumes.

## [v1.8.0] - 2026-12-19

### Orca Spectrum
- Added four receive-only CC1101 modes for 315 / 433 / 868 / 915 MHz — Live Spectrum, adaptive Waterfall, Signal History and RF Sentinel.
- Tap GPIO 14 to select or freeze, hold for 500 ms to open or inspect diagnostics. Tap GPIO 0 to change bands or use the mode action. Hold for 800 ms to return.
- Added CC1101 detection in Orca Core, raw RSSI diagnostics and a 16-event RAM log. The modes share a PSRAM sprite and 10,320 bytes of workspace.
- Developed with AI assistance and physically validated across all four modes on the LILYGO T-Display-S3 at 433 and 868 MHz. The partition layout, NVS and LittleFS are unchanged.

## [v1.3.0] - 2026-12-10

### Added
- **Top-Level `ORCA` Main Menu Tab (`src/core/menu_items/OrcaMenu.h`, `OrcaMenu.cpp`)**:
  - Dedicated horizontal Main Menu category (`WiFi` → **`ORCA`** → `BLE`) with a custom 1-bit `PROGMEM` Albino Orca + dual echolocation arc icon, compatible with both Carousel and Grid menu layouts and `Hide Apps`.
  - Launches `runOrcaGames(0x05FF)` directly and returns cleanly to the Main Menu on exit.
- **Albino Orca Arcade (`src/orca_games.h`)**:
  - Two-card pixel-art game selector (`GPIO 14` tap to switch, 500 ms hold with progress bar to start, `GPIO 0` to exit) with persistent ESP32 NVS `Preferences` high scores (`best_dash`, `best_hunt`).
  - **Game 1 — `SONAR DASH`:** Tear-free `TFT_eSprite` (`320x170`) arcade runner starring the white, cyan-eyed Albino Orca. Features `GPIO 0` rise / `GPIO 14` dive controls, natural air gravity arc (no mid-air flying above `WATER_Y = 56`), underwater-only collectible fish, surface icebergs with underwater roots, sea mines, forgiving hitboxes, and smooth speed scaling.
  - **Game 2 — `ECHOLOCATION HUNT`:** Tear-free `TFT_eSprite` dark ocean radar arena with dual-button steering (`GPIO 0` left, `GPIO 14` right), automatic echolocation sonar rings every 1.6s plus instant dual-button (`GPIO 0 + GPIO 14`) manual ping, and a 9-level progressive difficulty system.
  - **Unified In-Game Exit:** Hold `GPIO 0` continuously for 2 seconds in either game (with a top-left `EXIT` fill bar appearing after 500 ms) to return cleanly to the arcade menu.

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
