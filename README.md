<div align="center">

# FROST // ORCA

### Custom ESP32-S3 Firmware & Wi-Fi CSI Motion Sonar for LILYGO T-Display-S3

[![Release](https://img.shields.io/github/v/release/xFrostWave/frost-orca?style=for-the-badge&color=00BFFF&label=RELEASE)](https://github.com/xFrostWave/frost-orca/releases)
[![Board](https://img.shields.io/badge/BOARD-LILYGO%20T--Display--S3-00BFFF?style=for-the-badge&logo=espressif&logoColor=white)](https://lilygo.cc/)
[![Framework](https://img.shields.io/badge/PLATFORMIO-ESP32--S3-00599C?style=for-the-badge&logo=platformio&logoColor=white)](https://platformio.org/)
[![License](https://img.shields.io/badge/LICENSE-AGPL--3.0-blue?style=for-the-badge)](LICENSE)

**Built & customized by [xFrostWave](https://github.com/xFrostWave)** — based on [Bruce Firmware](https://github.com/pr3y/Bruce).

[English](#english) • [Türkçe](#türkçe) • [Downloads / Releases](https://github.com/xFrostWave/frost-orca/releases) • [Roadmap](#roadmap--yol-haritası)

</div>

---

## Showcase / Ekran Görüntüleri

<!-- Fotoğraf veya GIF eklemek için dosyaları `media/orca/` klasörüne atıp aşağıdaki satırların yorum işaretlerini kaldırabilirsin -->
<!--
<p align="center">
  <img src="media/orca/boot.gif" alt="FROST // ORCA Boot" width="320" />
  <img src="media/orca/sonar_1d.jpg" alt="Orca Sonar 1D-CSI" width="320" />
  <img src="media/orca/sonar_2d.jpg" alt="Orca Sonar 2D-MAP" width="320" />
</p>
-->

> **Coming soon:** Device photos & live `Orca Sonar` demo GIFs will be added here (`media/orca/`).

---

<a name="english"></a>
## English

**FROST // ORCA** is a personalized ESP32-S3 firmware fork of [Bruce](https://github.com/pr3y/Bruce), purpose-built for the **LILYGO T-Display-S3** (`320x170` TFT, 16MB Flash, 8MB OPI PSRAM). It combines the full Bruce security toolkit with a custom **Frost // Orca** visual identity and a real-time **Wi-Fi CSI passive motion radar (`Orca Sonar`)**.

### What's Inside (`v1.1.0`)
- **Orca Sonar `[1D-CSI]`** (`WiFi -> Wifi Atks -> Orca Sonar`):
  - Passive motion sensing using ESP32-S3 **Wi-Fi Channel State Information (CSI)** — no external radar sensor required.
  - Processes 49 active HT20 subcarriers with AGC-normalized L1 differential math inside an `IRAM_ATTR` + FreeRTOS spinlock (`portMUX_TYPE`) callback.
  - **3 Sensitivity Presets (`LOW / MED / HIGH`):** Long-press **`GPIO 14`** to switch deadzone presets on the fly (`LOW` for dead-flat calm baseline, `MED` balanced default, `HIGH` maximum sensitivity), with live `[LOW]/[MED]/[HI]` badge and instant **`GPIO 0` long-press Re-Calibration**.
  - **Layered Frost-Orca Wave & Peak-Hold Trail:** Smoother envelope-filtered `320x170` waveform with ocean-to-ice-white gradient and floating *Peak-Hold* contour (`[CALM // IDLE]`, `[RIPPLE // MOTION]`, `[SURGE // DETECT!]`).
- **Orca Sonar `[2D-MAP]`**:
  - Press **`GPIO 14`** inside Orca Sonar to switch to the 180° polar radar view.
  - Built-in expansion hooks for **UART `HLK-LD2450` mmWave radar** (`GPIO 17/18 @ 256000 baud`) and **ESP-NOW** wireless target packets (`'O','R','C','A'` + `x_mm`, `y_mm`).
- **Frost // Orca Boot & Screensaver** (`src/orca_boot.h`):
  - Custom `FROST // ORCA` startup animation (`src/main.cpp`) and Chibi Orca screensaver (`src/core/powerSave.cpp`).

### Quick Flash (`Orca-lilygo-t-display-s3.bin`)
Download the latest prebuilt binary from **[Releases](https://github.com/xFrostWave/frost-orca/releases)** and flash at offset `0x0`:

```bash
esptool --chip esp32s3 --port COM7 write-flash 0x0 Orca-lilygo-t-display-s3.bin
```
*(Replace `COM7` with your serial port, e.g. `/dev/ttyACM0` on Linux/macOS.)*

### Build from Source (PlatformIO)
```bash
git clone https://github.com/xFrostWave/frost-orca.git
cd frost-orca
pio run -e lilygo-t-display-s3
pio run -e lilygo-t-display-s3 -t upload
```

---

<a name="türkçe"></a>
## Türkçe

**FROST // ORCA**, [Bruce](https://github.com/pr3y/Bruce) tabanlı olarak **LILYGO T-Display-S3** (`320x170` ekran, 16MB Flash, 8MB OPI PSRAM) için geliştirilmiş özel bir ESP32-S3 firmware projesidir. Bruce'un tüm standart araçlarına ek olarak özel **Frost // Orca** arayüz kimliği ve ek sensör gerektirmeyen **Wi-Fi CSI hareket algılama sonarı (`Orca Sonar`)** içerir.

### Öne Çıkan Özellikler (`v1.1.0`)
- **Orca Sonar `[1D-CSI]`** (`WiFi -> Wifi Atks -> Orca Sonar`):
  - ESP32-S3'ün dahili **Wi-Fi CSI** verisini kullanarak ek donanım olmadan ortamdaki hareketleri algılar.
  - `IRAM_ATTR` ve FreeRTOS `portMUX_TYPE` kritik bölge koruması içinde 49 aktif HT20 alt taşıyıcıyı AGC'den bağımsız L1 fark analiziyle işler.
  - **3 Kademeli Hassasiyet (`LOW / MED / HIGH`):** **`GPIO 14`** tuşuna uzun basarak ölü bölgeyi anlık değiştirebilme (`LOW` sabit dururken düz `000`, `MED` dengeli varsayılan, `HIGH` maksimum hassasiyet) ve **`GPIO 0`** uzun basma ile çık-gir yapmadan **Anlık Yeniden Kalibrasyon**.
  - **Akıcı Frost-Orca Dalga & Peak-Hold (Tepe İzi):** Yumuşatılmış dalga zarfı, katmanlı buz-okyanus renk geçişi ve dalga indikten sonra süzülerek sönen *Peak-Hold* tepe izi (`[CALM // IDLE]`, `[RIPPLE // MOTION]`, `[SURGE // DETECT!]`).
- **Orca Sonar `[2D-MAP]`**:
  - Sonar içindeyken **`GPIO 14`** tuşuna basarak 180° kutup radarı görünümüne geçilebilir.
  - **`HLK-LD2450` UART mmWave radar** (`GPIO 17/18`, `256000 baud`) ve **ESP-NOW** harici sensör paketleri (`'O','R','C','A'` + `x_mm`, `y_mm`) için hazır genişleme kancası içerir.
- **Frost // Orca Açılış & Ekran Koruyucu** (`src/orca_boot.h`):
  - Özel `FROST // ORCA` açılış animasyonu (`src/main.cpp`) ve Chibi Orca ekran koruyucu (`src/core/powerSave.cpp`).

### Hazır `.bin` ile Hızlı Kurulum
**[Releases](https://github.com/xFrostWave/frost-orca/releases)** sayfasından `Orca-lilygo-t-display-s3.bin` dosyasını indirip karta yazabilirsin:

```bash
esptool --chip esp32s3 --port COM7 write-flash 0x0 Orca-lilygo-t-display-s3.bin
```
*(Kendi port numarana göre `COM7` kısmını güncelle.)*

### Kaynak Koddan Derleme (PlatformIO)
```bash
git clone https://github.com/xFrostWave/frost-orca.git
cd frost-orca
pio run -e lilygo-t-display-s3
pio run -e lilygo-t-display-s3 -t upload
```

---

## Hardware & Controls / Donanım ve Tuşlar

| Pin / Donanım | Görev / Function |
| :--- | :--- |
| **LILYGO T-Display-S3** | ESP32-S3, 16MB Flash, 8MB OPI PSRAM, `320x170` ST7789 TFT |
| **`GPIO 0` (Short / Kısa)** | Exit Orca Sonar / Çıkış & Geri |
| **`GPIO 0` (Hold / Uzun)** | Instant Re-Calibration (`1D-CSI`) / Anlık Yeniden Kalibrasyon |
| **`GPIO 14` (Short / Kısa)** | Toggle `1D-CSI` ↔ `2D-MAP` / Mod Geçişi |
| **`GPIO 14` (Hold / Uzun)** | Cycle Sensitivity `MED → LOW → HIGH` / Hassasiyet Kademesi |
| **`GPIO 17` / `GPIO 18`** | Optional `HLK-LD2450` mmWave UART RX / TX (`256000 baud`) |

---

<a name="roadmap--yol-haritası"></a>
## Roadmap / Yol Haritası

- [x] **`v1.0.0`** — Frost // Orca boot & screensaver, Orca Sonar `1D-CSI` passive Wi-Fi motion engine, `2D-MAP` radar UI & `HLK-LD2450` / `ESP-NOW` hooks.
- [x] **`v1.1.0`** — Configurable sensitivity presets (`Low / Medium / High` deadzone), instant `GPIO 0` re-calibration & smoother Frost-Orca wave visualization with Peak-Hold trail.
- [ ] **`v1.2.0`** — Sentry / Motion Alert mode with timestamped SD/LittleFS event logging and improved multi-entry CSI session recovery.
- [ ] **`v2.0.0`** — Live hardware integration & testing with `HLK-LD2450` mmWave radar and multi-node ESP-NOW 2D tracking.

---

## Custom Files / Özelleştirilen Dosyalar

- [`src/orca_sonar.h`](src/orca_sonar.h) — Wi-Fi CSI passive motion detection (`1D-CSI`) & 2D spatial radar (`2D-MAP`).
- [`src/orca_boot.h`](src/orca_boot.h) — Frost // Orca boot animation & Chibi Orca screensaver.
- [`src/modules/wifi/wifi_atks.cpp`](src/modules/wifi/wifi_atks.cpp) — `Orca Sonar` menu integration under `WiFi -> Wifi Atks`.
- [`src/main.cpp`](src/main.cpp) — Frost // Orca boot animation hook.
- [`src/core/powerSave.cpp`](src/core/powerSave.cpp) — Chibi Orca screensaver integration.
- [`platformio.ini`](platformio.ini) — `lilygo-t-display-s3` default build target.

---

## Credits & License / Lisans

- Based on the open-source **[Bruce Firmware](https://github.com/pr3y/Bruce)** by `pr3y` and contributors.
- Released under the **GNU Affero General Public License v3.0 (AGPL-3.0)** — see [`LICENSE`](LICENSE).
- *For educational, research, and authorized security testing purposes only / Yalnızca eğitim, araştırma ve yetkili test amaçlıdır.*
