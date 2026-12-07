# Changelog

All notable changes to **Frost // Orca Bruce** will be documented in this file.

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
