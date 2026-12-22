<div align="center">

<p align="center"><img src="media/orca/frost-orca-banner.png" alt="FROST // ORCA Mascot" width="100%" /></p>

# FROST // ORCA v2.0.0

### Custom ESP32-S3 Firmware & Wi-Fi CSI Motion Sonar for LILYGO T-Display-S3

[![Latest release](https://img.shields.io/github/v/tag/xFrostWave/frost-orca?style=for-the-badge&color=00BFFF&label=RELEASE)](https://github.com/xFrostWave/frost-orca/releases)
[![Board](https://img.shields.io/badge/BOARD-LILYGO%20T--Display--S3-00BFFF?style=for-the-badge&logo=espressif&logoColor=white)](https://lilygo.cc/)
[![Framework](https://img.shields.io/badge/PLATFORMIO-ESP32--S3-00599C?style=for-the-badge&logo=platformio&logoColor=white)](https://platformio.org/)
[![License](https://img.shields.io/badge/LICENSE-AGPL--3.0-blue?style=for-the-badge)](LICENSE)

**Built & customized by [xFrostWave](https://github.com/xFrostWave)** — based on [Bruce Firmware](https://github.com/pr3y/Bruce).

[English](#english) • [Türkçe](#türkçe) • [Downloads / Releases](https://github.com/xFrostWave/frost-orca/releases) • [Roadmap](#roadmap--yol-haritası)

</div>

---

## Showcase / Ekran Görüntüleri

**Dashboard & Quick Settings · Ana Panel ve Hızlı Ayarlar**

<p align="center">
  <img src="media/orca/dashboard-themes.png" alt="Orca Dashboard in Arctic, Aurora, Crimson, Toxic, Albino and Ember" width="49%" />
  <img src="media/orca/quick-settings.png" alt="Quick Settings, Favorites, Recent and System Info" width="49%" />
</p>

**Dynamic Orca Mascots · Modüle Göre Değişen Orca Animasyonları**

<p align="center">
  <img src="media/orca/module-mascots.png" alt="Orca reacting to Wi-Fi, BLE, RF, RFID, IR, Files and other menu selections" width="100%" />
</p>

*These v2.0.0 development previews predate the final Aurora colors and Notification Center.*<br>
*Bu önizlemeler v2.0.0 geliştirilirken Aurora renkleri güncellenmeden ve Bildirim Merkezi eklenmeden önce hazırlandı.*

---

<a name="english"></a>
## English

**FROST // ORCA** is a personalized ESP32-S3 firmware fork of [Bruce](https://github.com/pr3y/Bruce), purpose-built for the **LILYGO T-Display-S3** (`320x170` TFT, 16MB Flash, 8MB OPI PSRAM). It combines the full Bruce security toolkit with a custom **Frost // Orca** visual identity and a real-time **Wi-Fi CSI passive motion radar (`Orca Sonar`)**.

### What's Inside (`v2.0.0`)
- **Frost UI Rework** — The Obsidian Dashboard pairs 17 custom icons with an Orca that reacts to the highlighted module. Six themes carry through to Bruce submenus.
  - **Quick Settings** — Pin up to six favorites, reopen the five most recent modules and review alerts in the Notification Center.
  - **Boot 2.0** — Start with your saved theme and brightness. Waking the screensaver with either button restores the saved brightness.
- **Orca Pet** (`ORCA -> Companion`) — **BOOP** lifts mood, **BYTE** restores energy and earns XP, and **SONAR** plays a round for XP. Choose **SKINS** to change costumes.
  - **Care and progress** — CRC-protected NVS records preserve mood, energy, interaction count and XP. Companion saves changes on exit or at 45-second intervals.
  - **Living screensaver** — Bubble Blowing, Stretch/Yawn and Mini Flip use the existing pixel grid. Either button wakes the Orca mid-animation.
- **Orca Spectrum** (`ORCA -> Orca Spectrum`) — RX-only CC1101 monitoring on 315 / 433 / 868 / 915 MHz.
  - **Live Spectrum** tracks peaks across 65 bins. **Waterfall** colors 80 sweeps relative to the noise floor. **Signal History** shows 60 seconds at 10 Hz. **RF Sentinel** flags spikes and repeats, retaining the latest 16 events in RAM.
  - **Controls** — Tap GPIO 14 to choose a mode and hold 500 ms to open it. Tap GPIO 0 to change bands. In a mode, tap GPIO 14 to freeze or resume and hold for diagnostics. Tap GPIO 0 to reset peaks, inspect history or open the event log. Hold GPIO 0 for 800 ms to go back.
  - **Diagnostics** — Orca Core checks for the CC1101. Spectrum shows register values, runtime pins, raw RSSI and dBm. One PSRAM sprite and a 10,320-byte workspace serve all modes.
  - **Hardware validation** — AI-assisted development with all four modes tested on a physical LILYGO T-Display-S3 at 433 and 868 MHz. The 315 and 915 MHz settings were checked in software.
- **Orca Arcade Expansion** (`ORCA -> Orca Arcade`)
  - **Six games** — Four new games join **Sonar Dash** and **Echolocation Hunt**. Time your hook in **Orca Fishing**, manage oxygen in **Deep Dive**, break reinforced ice in **Ice Breaker** and steer through glaciers in **Polar Drift**.
  - **Four pages, eight cards** — Browse six games, three pages of **Orca Stats** and **32 achievements**. All seven costumes keep the white Albino Orca body.
  - **Progress** — Completed runs save play time, scores and feats. Abandoning a run leaves progress unchanged.
- **Orca Companion (Living Screensaver & Arcade Progression)** (`ORCA -> Companion`):
  - **Living Screensaver** — The white Albino Orca swims, jumps and breathes as it sleeps. The renderer targets 25 FPS, updates only changed cells in one shared `curGrid` / `prevGrid` pair and makes no heap allocations in the render loop.
  - **Six moods** respond to battery and USB power, with fallback behavior for missing batteries and unreliable ADC readings. Wake with `GPIO 0` or `GPIO 14` without triggering a delayed menu click.
  - **Arcade XP** — Play any of the six games to progress from level 1 to 20 (9,500 XP). Track XP during play and on the game-over screen. Two CRC32-protected NVS records in `orca_pet` preserve progress and the equipped costume.
  - **Seven costumes** — Preview **Albino** (1), **Arctic** (3), **Aurora** (5), **Abyss** (8), **Neon** (10), **Golden** (15) and **Eclipse** (20). Accessories and particle effects change while the Orca stays white.
- **Orca Core (Hardware & System Diagnostics)** (`ORCA -> Orca Core`):
  - **Manual IR Loopback** tests the transmitter and receiver without a remote. Point the IR LED at the receiver and match the wiring in `IR -> Config` (tested with TX `GPIO 17`, RX `GPIO 16`).
  - **Passive by default** (`[IDLE]`). On `1/2 HW` only, hold `GPIO 0` for at least 600 ms to send one 38 kHz NEC frame per hold. Release to stay on screen or tap to exit.
  - **Live RX feedback** shows `[TX PULSE]` followed by the measured edge count (e.g. `[RX +34]`) or a no-signal indication. The ESP32-S3 pulse counter (PCNT) updates the total and waveform, with a GPIO interrupt fallback.
  - **Two Frost HUD pages** cover I²C, storage and radio status on `HW`, plus power, memory, chip temperature and uptime on `SYS`.
- **Orca Echo (BLE Proximity Radar)** (`Bluetooth -> Orca Echo`, just below `BLE Scan`):
  - **BLE Active Scan** reads advertised names and scan responses without connecting or pairing. When a name is missing, Echo replaces `Unnamed` with a known model, a brand or service label, or `BLE` plus the last four MAC digits. A `?` marks an estimated device type.
  - **Hot/Cold RSSI bar** maps filtered signal strength from `-95` to `-40 dBm` onto a 0–100% scale. A locked target shows `FADING` after 1.5 seconds of silence and `SIGNAL LOST` after 5 seconds.
  - **Nearby tracker alerts** flag Apple Find My (including AirTag), SmartTag and Tile signatures above `-55 dBm`. A match alone does not establish that someone is tracking you.
  - **`320x170` Frost HUD** pairs the screensaver's Chibi Orca with animated sonar arcs, device filters and a list that reorders every 5 seconds while RSSI stays live.
- **Top-Level `ORCA` Main Menu Tab & Orca Arcade** (`src/orca_games.h`, `src/core/menu_items/OrcaMenu.*`):
  - Dedicated **`ORCA`** tab right beside `WiFi` in Bruce's main menu with a custom 1-bit Albino Orca + sonar arc icon (Carousel & Grid compatible).
  - **Tear-Free `TFT_eSprite` Rendering (`320x170`)** with persistent ESP32 NVS high scores (`Preferences`) and a **2-second `GPIO 0` hold** to exit the two original games.
  - **`SONAR DASH`:** Rise (`GPIO 0`) & dive (`GPIO 14`) with realistic air gravity above the waterline, underwater collectible fish, deep icebergs, and sea mines.
  - **`ECHOLOCATION HUNT`:** Dark radar arena with left/right steering (`GPIO 0` / `GPIO 14`), automatic 1.6s sonar pings + instant dual-button manual ping, and 9-level progressive difficulty.
- **Orca Sonar `[1D-CSI]`** (`WiFi -> Wifi Atks -> Orca Sonar`):
  - Passive motion sensing using ESP32-S3 **Wi-Fi Channel State Information (CSI)** — no external radar sensor required.
  - Processes 49 active HT20 subcarriers with AGC-normalized L1 differential math inside an `IRAM_ATTR` + FreeRTOS spinlock (`portMUX_TYPE`) callback.
  - **3 Sensitivity Presets (`LOW / MED / HI`):** Long-press **`GPIO 14`** to switch deadzone presets on the fly (`LOW` for dead-flat calm baseline, `MED` balanced default, `HIGH` maximum sensitivity), with live `[LOW]/[MED]/[HI]` badge and instant **`GPIO 0` long-press Re-Calibration**.
  - **Layered Frost-Orca Wave, HUD & Peak-Hold:** Smoother envelope-filtered `320x170` waveform with ocean-to-ice-white gradient, corner HUD brackets, live RX pulse dot, and floating *Peak-Hold* contour (`[CALM // IDLE]`, `[RIPPLE // MOTION]`, `[SURGE // DETECT!]`).
- **Orca Sentry (`SENTRY` Mode — 3rd Screen):**
  - Cycle `GPIO 14` (`1D` → `2D` → `SENTRY`) to enter the live motion-alert dashboard featuring an animated **pixel-art Albino Frost Orca** mascot that reacts with sonar alert rings on motion surges.
  - Automatically logs `[SURGE // DETECT!]` events with timestamp, channel, and score to **`/orca_sentry.log`** on **SD card** (or internal **LittleFS** fallback, 32 KB cap, 4s anti-spam cooldown) and displays the latest 6 events live.
  - Long-press **`GPIO 0`** in `SENTRY` mode to clear `/orca_sentry.log` directly from the device.
- **Orca Sonar `[2D-MAP]`**:
  - Press **`GPIO 14`** inside Orca Sonar to switch to the 180° polar radar view.
  - Built-in expansion hooks for **UART `HLK-LD2450` mmWave radar** (`GPIO 17/18 @ 256000 baud`) and **ESP-NOW** wireless target packets (`'O','R','C','A'` + `x_mm`, `y_mm`).
- **Frost // Orca Boot & Screensaver** (`src/orca_boot.h`):
  - Custom `FROST // ORCA` startup animation (`src/main.cpp`) and Chibi Orca screensaver (`src/core/powerSave.cpp`).

### Upgrade an existing installation
Download the application image from **[Releases](https://github.com/xFrostWave/frost-orca/releases)**. Use this command only on a T-Display-S3 with the matching bootloader and `custom_16Mb.csv` partition layout. Write at **`0x10000`** without erasing flash. For a blank board, use the source build below.

```bash
esptool --chip esp32s3 --port COM7 write-flash 0x10000 FROST-ORCA-v1.8.0-lilygo-t-display-s3.bin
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

### Öne Çıkan Özellikler (`v2.0.0`)
- **Yenilenen Frost arayüzü** — Obsidian ana panelinde 17 özel simge yer alır. Orca, menüde üzerine geldiğin modüle göre hareket eder. Altı tema Bruce alt menülerinde de geçerlidir.
  - **Hızlı Ayarlar** — En fazla altı modülü favorilerine sabitle, son kullandığın beş modüle dön ve Bildirim Merkezi’nden uyarıları incele.
  - **Boot 2.0** — Cihaz kayıtlı tema ve parlaklık ayarlarıyla açılır. Ekran koruyucudan hangi tuşla çıkarsan çık ekran kayıtlı parlaklığa döner.
- **Orca Pet** (`ORCA -> Companion`) — **BOOP** ile Orca’nın keyfini artır, **BYTE** ile enerji ve XP kazan, **SONAR** ile oynayıp XP topla. Kostüm değiştirmek için **SKINS** seçeneğini aç.
  - **Bakım ve ilerleme** — Keyif, enerji, etkileşim sayısı ve XP, CRC korumalı NVS kayıtlarında saklanır. Companion yalnızca değişiklik varsa çıkışta veya 45 saniye arayla kayıt yapar.
  - **Canlı ekran koruyucu** — Baloncuk çıkarma, gerinip esneme ve mini takla animasyonları mevcut piksel ızgarasında çizilir. Animasyon sırasında iki tuştan biriyle Orca’yı uyandırabilirsin.
- **Orca Spectrum** (`ORCA -> Orca Spectrum`) — 315 / 433 / 868 / 915 MHz bantlarında CC1101 ile yalnızca alım yapar.
  - **Live Spectrum** 65 frekans noktasındaki tepe değerlerini izler. **Waterfall** son 80 taramayı gürültü tabanına göre renklendirir. **Signal History** 60 saniyelik geçmişi 10 Hz hızında örnekler. **RF Sentinel** ani ve tekrarlayan sinyal artışlarını gösterir, son 16 olayı RAM’de tutar.
  - **Tuşlar** — GPIO 14’e kısa basarak modu seç, 500 ms basılı tutarak aç. GPIO 0 ile bant değiştir. Mod içinde GPIO 14 ile dondur veya devam et, uzun basarak tanı ekranını aç. GPIO 0 ile tepe değerlerini sıfırla, geçmişi incele veya olay günlüğünü aç. Geri dönmek için GPIO 0’a 800 ms bas.
  - **Tanılama** — Orca Core, CC1101 bağlantısını denetler. Spectrum yazmaçları, etkin pinleri, ham RSSI ve dBm değerlerini gösterir. Tüm modlar PSRAM’de tek bir ekran tamponunu ve 10.320 baytlık çalışma alanını paylaşır.
  - **Donanım testi** — Yapay zekâ desteğiyle geliştirilen dört mod da fiziksel LILYGO T-Display-S3 üzerinde 433 ve 868 MHz’de doğrulandı. 315 ve 915 MHz ayarları yazılımla kontrol edildi.
- **Orca Arcade genişletmesi** (`ORCA -> Orca Arcade`)
  - **Altı oyun** — **Sonar Dash** ve **Echolocation Hunt**’a dört oyun eklendi. **Orca Fishing**’de doğru anda oltayı çek, **Deep Dive**’da oksijenini yönet, **Ice Breaker**’da buzları kır ve **Polar Drift**’te buzulların arasından geç.
  - **Dört sayfa, sekiz kart** — Altı oyun, üç sayfalık **Orca Stats** ve **32 başarım** tek menüde. Yedi kostümün tamamında Albino Orca’nın beyaz gövdesi korunur.
  - **İlerleme** — Oyun süresi, rekorlar ve istatistikler tur tamamlanınca kaydedilir. Yarıda bıraktığın tur ilerlemeni değiştirmez.
- **Orca Companion (Canlı Ekran Koruyucu ve Arcade İlerlemesi)** (`ORCA -> Companion`):
  - **Canlı ekran koruyucuda** beyaz Albino Orca yüzer, zıplar ve uyurken nefes alır. 25 FPS hedefleyen çizim döngüsü, paylaşılan tek `curGrid` / `prevGrid` tampon çiftinde yalnızca değişen hücreleri günceller ve dinamik bellek ayırmaz.
  - **Altı ruh hali** pil seviyesine ve USB beslemesine göre değişir. Pilsiz kullanım ve hatalı ADC okumaları için koruma bulunur. `GPIO 0` veya `GPIO 14` ile uyandırdığında aynı basış menüde ikinci bir işlem başlatmaz.
  - **Arcade XP** — Altı oyundan herhangi birini oynayarak 1. seviyeden 20. seviyeye (9.500 XP) ulaşabilirsin. XP ilerlemeni oyun sırasında ve oyun sonu ekranında takip edebilirsin. İlerlemen ve seçtiğin kostüm, NVS içindeki `orca_pet` alanında CRC32 korumalı çift kayıtla saklanır.
  - **Yedi kostüm** — **Albino** (1), **Arctic** (3), **Aurora** (5), **Abyss** (8), **Neon** (10), **Golden** (15) ve **Eclipse** (20) görünümlerini önizleyebilirsin. Aksesuarlar ve parçacık efektleri değişirken Orca’nın beyaz gövdesi korunur.
- **Orca Core (Donanım Testi ve Sistem Teşhisi)** (`ORCA -> Orca Core`):
  - **Manuel IR Loopback** ile verici ve alıcıyı kumanda olmadan test edebilirsin. IR LED'i alıcıya doğrult ve `IR -> Config` üzerinden pinleri bağlantına göre ayarla. Testte TX için `GPIO 17`, RX için `GPIO 16` kullanıldı.
  - **Varsayılan pasif dinleme** (`[IDLE]`). Yalnızca `1/2 HW` ekranında `GPIO 0` tuşunu en az 600 ms basılı tuttuğunda tek bir 38 kHz NEC çerçevesi gönderilir. Tuşu bıraktığında ekranda kalırsın, kısa basarak çıkabilirsin.
  - **Canlı RX takibi** ile `[TX PULSE]` sonrasında algılanan darbe sayısını (ör. `[RX +34]`) veya sinyal alınmadığı bilgisini görürsün. Toplam sayı ve dalga formu ESP32-S3 donanım sayacıyla (PCNT), bu kaynak kullanılamazsa GPIO kesmesiyle güncellenir.
  - **İki Frost HUD sekmesi** ile `HW` ekranında I²C, depolama ve radyo durumunu, `SYS` ekranında güç, bellek, çip sıcaklığı ve çalışma süresini izleyebilirsin.
- **Orca Echo (BLE Yakınlık Radarı)** (`Bluetooth -> Orca Echo`, `BLE Scan` seçeneğinin hemen altında):
  - **BLE Aktif Tarama** ile bağlantı kurmadan ve eşleşmeden yayın paketlerindeki ve tarama yanıtlarındaki cihaz adlarını okur. Ad yoksa `Unnamed` yerine bilinen modeli, marka veya servis etiketini ya da `BLE` ile MAC adresinin son dört hanesini gösterir. Tahmini cihaz türlerini `?` ile işaretler.
  - **Sıcak-soğuk yakınlık çubuğu**, filtrelenmiş RSSI değerini `-95` ile `-40 dBm` arasında %0–100 ölçeğine dönüştürür. Kilitli hedeften 1,5 saniye veri gelmezse `FADING`, 5 saniye sonra `SIGNAL LOST` görünür.
  - **Yakındaki takipçi uyarısı**, `-55 dBm` üzerindeki Apple Find My (AirTag dahil), SmartTag ve Tile yayın imzalarını işaretler. İmza eşleşmesi tek başına takip edildiğiniz anlamına gelmez.
  - **`320x170` Frost HUD**, ekran koruyucudaki Chibi Orca'yı hareketli sonar halkaları ve cihaz filtreleriyle bir araya getirir. RSSI değerleri canlı güncellenirken liste 5 saniyede bir yeniden sıralanır.
- **Ana Menüde `ORCA` Sekmesi & Orca Arcade** (`src/orca_games.h`, `src/core/menu_items/OrcaMenu.*`):
  - Bruce ana menüsünde `WiFi` sekmesinin hemen yanında özel 1-bit Albino Orca + sonar halkalı **`ORCA`** ana sekmesi (Carousel ve Grid menü uyumlu).
  - **`TFT_eSprite` (`320x170`) Yırtılmasız Çizim**, ESP32 NVS kalıcı rekor kaydı (`Preferences`) ve ilk iki oyunda **2 saniye `GPIO 0` basılı tutma** çıkış çubuğu.
  - **`SONAR DASH`:** `GPIO 0` yükselme / `GPIO 14` dalma, su üstünde gerçekçi yerçekimi kavisi, su altında balık toplama, buz kütleleri ve deniz mayınları.
  - **`ECHOLOCATION HUNT`:** Karanlık radar arenasında `GPIO 0` sola / `GPIO 14` sağa dönüş, 1.6 sn otomatik sonar + iki tuşla anlık ekstra sonar ve 9 kademeli zorluk.
- **Orca Sonar `[1D-CSI]`** (`WiFi -> Wifi Atks -> Orca Sonar`):
  - ESP32-S3'ün dahili **Wi-Fi CSI** verisini kullanarak ek donanım olmadan ortamdaki hareketleri algılar.
  - `IRAM_ATTR` ve FreeRTOS `portMUX_TYPE` kritik bölge koruması içinde 49 aktif HT20 alt taşıyıcıyı AGC'den bağımsız L1 fark analiziyle işler.
  - **3 Kademeli Hassasiyet (`LOW / MED / HI`):** **`GPIO 14`** tuşuna uzun basarak ölü bölgeyi anlık değiştirebilme (`LOW` sabit dururken düz `000`, `MED` dengeli varsayılan, `HI` maksimum hassasiyet) ve **`GPIO 0`** uzun basma ile **Anlık Yeniden Kalibrasyon**.
  - **Akıcı Frost-Orca Dalga, HUD & Peak-Hold:** Yumuşatılmış dalga zarfı, köşe HUD çerçevesi, canlı RX nabız noktası ve süzülerek sönen *Peak-Hold* tepe izi.
- **Orca Sentry (`SENTRY` Nöbetçi Modu — 3. Ekran):**
  - `GPIO 14` ile `1D` → `2D` → `SENTRY` geçişi yapıldığında canlı hareket şiddeti barı, son 6 olay tablosu ve harekette sonar alarm halkaları yayan **animasyonlu piksel Albino Frost Orca** maskotu çalışır.
  - `[SURGE // DETECT!]` olaylarını zaman damgası, kanal ve skorla birlikte **SD karta** (yoksa dahili **LittleFS**'e `/orca_sentry.log` olarak, 32 KB limit ve 4 sn cooldown ile) kalıcı kaydeder.
  - `SENTRY` ekranında **`GPIO 0`** uzun basma ile log dosyası tek tuşla temizlenebilir.
- **Orca Sonar `[2D-MAP]`**:
  - Sonar içindeyken **`GPIO 14`** tuşuna basarak 180° kutup radarı görünümüne geçilebilir.
  - **`HLK-LD2450` UART mmWave radar** (`GPIO 17/18`, `256000 baud`) ve **ESP-NOW** harici sensör paketleri (`'O','R','C','A'` + `x_mm`, `y_mm`) için hazır genişleme kancası içerir.
- **Frost // Orca Açılış & Ekran Koruyucu** (`src/orca_boot.h`):
  - Özel `FROST // ORCA` açılış animasyonu (`src/main.cpp`) ve Chibi Orca ekran koruyucu (`src/core/powerSave.cpp`).

### Mevcut kurulumu güncelleme
**[Releases](https://github.com/xFrostWave/frost-orca/releases)** sayfasından `FROST-ORCA-v1.8.0-lilygo-t-display-s3.bin` uygulama dosyasını indir. Bu komutu yalnızca uyumlu önyükleyici ve `custom_16Mb.csv` bölüm düzeni kurulu T-Display-S3 kartında kullan. Flash belleği silmeden **`0x10000`** adresine yaz. Boş kart için aşağıdaki kaynak koddan kurulum adımlarını izle.

```bash
esptool --chip esp32s3 --port COM7 write-flash 0x10000 FROST-ORCA-v1.8.0-lilygo-t-display-s3.bin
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
| **`GPIO 0` (Hold / Uzun)** | `1D`: Instant Re-Calibration • `SENTRY`: Clear `/orca_sentry.log` |
| **`GPIO 14` (Short / Kısa)** | Cycle `1D-CSI` → `2D-MAP` → `SENTRY` / Mod Geçişi |
| **`GPIO 14` (Hold / Uzun)** | Cycle Sensitivity `MED → LOW → HI` (`1D` & `SENTRY`) |
| **Arcade / Stats / Achievements** | Tap G14 for next or G0 for previous. Hold G0 for 800 ms to go back. Hold G14 for 500 ms to open a card. / G14 ileri, G0 geri. G0’a 800 ms basarak çık, G14’e 500 ms basarak kartı aç. |
| **Four new games / Dört yeni oyun** | Hold both for 350 ms to pause. Tap G14 to resume or hold G0 for 2 s to abandon. / İki tuşa 350 ms basarak duraklat. G14 ile devam et veya G0’a 2 sn basarak turu bırak. |
| **Companion • `GPIO 14`** | Tap to cycle, hold ≥600 ms to use an action, open SKINS or equip a costume / Kısa basarak gezin, işlem yapmak, SKINS menüsünü açmak veya kostüm giymek için ≥600 ms basılı tut |
| **Companion • `GPIO 0`** | Tap to return from SKINS or exit Companion / SKINS menüsünden dönmek veya Companion’dan çıkmak için kısa bas |
| **Orca Core • `GPIO 14`** | Tap to switch tabs, hold to rescan I²C / Kısa basarak sekme değiştir, basılı tutarak I²C taramasını yenile |
| **Orca Core • `GPIO 0`** | Tap to exit, hold ≥600 ms on HW for one IR test / Kısa basarak çık, HW ekranında tek IR testi için ≥600 ms basılı tut |
| **Orca Echo • `GPIO 14`** | Tap: Open list / Next • Hold or double-tap: Lock / Unlock / Kısa: Listeyi aç / İleri • Uzun veya çift: Kilitle / Kilidi aç |
| **Orca Echo • `GPIO 0`** | Tap: Change filter / Previous • Hold or double-tap: Back / Exit / Kısa: Filtre değiştir / Geri • Uzun veya çift: Listeyi kapat / Çık |
| **`GPIO 17` / `GPIO 18`** | Optional `HLK-LD2450` mmWave UART RX / TX (`256000 baud`) |

---

<a name="roadmap--yol-haritası"></a>
## Roadmap / Yol Haritası

- [x] **`v1.0.0`** — Frost // Orca boot & screensaver, Orca Sonar `1D-CSI` passive Wi-Fi motion engine, `2D-MAP` radar UI & `HLK-LD2450` / `ESP-NOW` hooks.
- [x] **`v1.1.0`** — Configurable sensitivity presets (`Low / Medium / High` deadzone), instant `GPIO 0` re-calibration & smoother Frost-Orca wave visualization with Peak-Hold trail.
- [x] **`v1.2.0`** — `SENTRY` motion alert mode with animated Albino Frost Orca mascot, persistent SD/LittleFS `/orca_sentry.log` event logging, Frost HUD corners & RX pulse dot, and clean menu-return exit guard.
- [x] **`v1.3.0`** — Dedicated top-level `ORCA` Main Menu tab with custom Albino Orca icon and `TFT_eSprite` tear-free **Albino Orca Arcade** (`SONAR DASH` & `ECHOLOCATION HUNT`) with NVS high scores.
- [x] **`v1.4.0`** — **Orca Echo** BLE proximity radar with connectionless device identification, filtered RSSI tracking, signal-loss indicators and nearby tracker alerts in the `320x170` Frost HUD.
- [x] **`v1.5.0`** — **Orca Core** hardware and system diagnostics with passive IR monitoring, manual 38 kHz NEC loopback and live RX pulse feedback.
- [x] **`v1.6.0`** — **Orca Companion** living screensaver with six moods, Arcade XP, 20 levels and seven Albino Orca costumes.
- [x] **`v1.7.0`** — **Orca Arcade Expansion** with six games, Orca Stats, 32 achievements and shared costume support.
- [x] **`v1.8.0`** — **Orca Spectrum** with four RX-only CC1101 modes and hardware diagnostics.
- [x] **`v1.9.0`** — **Orca Pet** with interactive care, persistent stats and three procedural sleep animations.
- [x] **`v2.0.0`** — **Frost UI Rework** with the Obsidian Dashboard, six synchronized themes, dynamic mascots, Quick Settings, Boot 2.0 and Notification Center.
- [ ] **`v2.1`** — Migrate UI assets to LittleFS.

---

## Custom Files / Özelleştirilen Dosyalar

- [`src/modules/orca/spectrum/`](src/modules/orca/spectrum/) — CC1101 receiver, spectrum views, signal history and RF Sentinel.

- [`src/modules/orca/arcade/`](src/modules/orca/arcade/) — Six games, shared rendering and controls, stats and achievements.

- [`src/modules/orca/orca_companion.h`](src/modules/orca/orca_companion.h) / [`orca_companion.cpp`](src/modules/orca/orca_companion.cpp) — Companion moods, XP, costume selection and dual-record NVS storage.
- [`src/modules/orca/orca_companion_render.cpp`](src/modules/orca/orca_companion_render.cpp) / [`orca_companion_assets.h`](src/modules/orca/orca_companion_assets.h) — Shared grid rendering, animated previews and pixel-art accessories.
- [`src/core/display.cpp`](src/core/display.cpp) / [`src/hal/inputs/buttons.cpp`](src/hal/inputs/buttons.cpp) — Menu idle handling and wake-button filtering.
- [`src/modules/orca/orca_core.h`](src/modules/orca/orca_core.h) / [`orca_core.cpp`](src/modules/orca/orca_core.cpp) — Orca Core diagnostics, manual IR loopback and Frost HUD.
- [`src/hal/power/gauge.h`](src/hal/power/gauge.h) / [`gauge.cpp`](src/hal/power/gauge.cpp) — Battery voltage readings for Orca Core.
- [`src/modules/ble/orca_echo.h`](src/modules/ble/orca_echo.h) / [`orca_echo.cpp`](src/modules/ble/orca_echo.cpp) — Orca Echo BLE scanning, target lock, RSSI filtering, tracker alerts and Frost HUD.
- [`src/modules/ble/orca_ble_database.h`](src/modules/ble/orca_ble_database.h) — Manufacturer, BLE Appearance, service and Fast Pair model mappings for device identification.
- [`src/core/menu_items/BleMenu.cpp`](src/core/menu_items/BleMenu.cpp) — `Orca Echo` entry in the Bluetooth menu below `BLE Scan`.
- [`src/orca_games.h`](src/orca_games.h) — Compatibility entry point for `runOrcaGames()`.
- [`src/core/menu_items/OrcaMenu.h`](src/core/menu_items/OrcaMenu.h) / [`OrcaMenu.cpp`](src/core/menu_items/OrcaMenu.cpp) — Top-level `ORCA` tab, Companion entry and custom 1-bit Albino Orca icon.
- [`src/core/main_menu.h`](src/core/main_menu.h) / [`main_menu.cpp`](src/core/main_menu.cpp) — Main Menu registration for the `ORCA` tab.
- [`src/orca_sonar.h`](src/orca_sonar.h) — Wi-Fi CSI passive motion detection (`1D-CSI`), 2D spatial radar (`2D-MAP`), and `SENTRY` alert/logger mode.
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
