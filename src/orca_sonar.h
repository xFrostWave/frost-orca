#ifndef ORCA_SONAR_H
#define ORCA_SONAR_H

#include "core/powerSave.h"
#include "core/sd_functions.h"
#include <WiFi.h>
#include <esp_idf_version.h>
#include <esp_now.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <float.h>
#include <globals.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// ---------------------------------------------------------------- Ayarlar
#ifndef ORCA_BTN_EXIT
#define ORCA_BTN_EXIT 0
#endif
#ifndef ORCA_BTN_MODE
#define ORCA_BTN_MODE 14
#endif
#ifndef ORCA_LD2450_RX
#define ORCA_LD2450_RX 17
#endif
#ifndef ORCA_LD2450_TX
#define ORCA_LD2450_TX 18
#endif
#ifndef ORCA_LD2450_BAUD
#define ORCA_LD2450_BAUD 256000
#endif

#define ORCA_COLS 76
#define ORCA_NSUB 49
#define ORCA_GX 8
#define ORCA_GY0 22
#define ORCA_GH 123
#define ORCA_CY 83
#define ORCA_HMAX 61
#define ORCA_RCX 160
#define ORCA_RCY 144
#define ORCA_RR 120
#define ORCA_SENTRY_LOG "/orca_sentry.log"
#define ORCA_SENTRY_MAX_BYTES 32768U
#define ORCA_SENTRY_COOLDOWN_MS 4000U
#define ORCA_SENTRY_SHOW 6

// ---------------------------------------------------------------- Durum
static portMUX_TYPE orcaMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool orcaRunning = false;
static volatile bool orcaLocked = false;
static volatile uint32_t orcaLockSeq = 0;
static uint8_t orcaLockedMac[6];
static uint32_t orcaLastPktMs = 0;
static uint32_t orcaPktTotal = 0;
static uint32_t orcaAccSum = 0, orcaAccMax = 0, orcaAccCnt = 0;
static uint16_t orcaRef[ORCA_NSUB];

struct OrcaCand {
    uint8_t mac[6];
    uint8_t cnt;
    uint32_t first;
};
static OrcaCand orcaCand[6];

static uint8_t orcaChList[11];
static uint8_t orcaChCount = 0;
static uint8_t orcaChIdx = 0;
static volatile uint32_t orcaDbgCb = 0;
static int orcaDbgTx = 0;

static uint8_t orcaProbe[48];
static uint8_t orcaProbeLen = 0;
static uint8_t orcaProbeChPos = 0;
static wifi_interface_t orcaTxIf = WIFI_IF_STA;

static uint16_t orcaPri = 0x05FF;
static uint8_t orcaMode = 0; // 0 = 1D-CSI, 1 = 2D-MAP, 2 = SENTRY
static bool orcaForceRedraw = false;

// Sentry & HUD durumu
static char orcaSentryLines[ORCA_SENTRY_SHOW][32];
static uint8_t orcaSentryLineCnt = 0;
static uint16_t orcaSentryTotal = 0;
static int orcaSentryPeak = 0;
static bool orcaSentryIsSd = false;
static bool orcaSentryFsOk = false;
static bool orcaSentryLoaded = false;
static bool orcaSentryDirty = true;
static uint32_t orcaSentryLastLogMs = 0;
static uint32_t orcaSentryAlertUntil = 0;
static bool orcaSentryPrevAlert = false;
static int orcaSentryPrevBarW = -1;
static uint8_t orcaSentryAnimStep = 0;
static uint32_t orcaPulseLastPkts = 0;
static bool orcaPulseLit = false;

// 24x18 Piksel Albino Frost Orca (PROGMEM - 2x olcekte 48x36 cizilir)
static const uint8_t orcaMiniBody[54] PROGMEM = {
    0x00, 0x00, 0x00, // 0
    0x00, 0x18, 0x00, // 1  Sirt yuzgeci ucu
    0x00, 0x38, 0x00, // 2
    0x00, 0x7C, 0x00, // 3
    0x00, 0xFC, 0x00, // 4
    0x03, 0xFF, 0x00, // 5  Kafa & sirt
    0x0F, 0xFF, 0x80, // 6
    0x3F, 0xFF, 0xC0, // 7
    0x7F, 0xFF, 0xE0, // 8  Burun & govde
    0x7F, 0xFF, 0xF0, // 9
    0x3F, 0xFF, 0xF8, // 10
    0x1F, 0xFF, 0xFC, // 11 Alt govde & kuyruk sapi
    0x07, 0xEF, 0xFE, // 12 Yan yuzgec & kuyruk
    0x03, 0xC3, 0xFE, // 13
    0x03, 0x81, 0xFC, // 14
    0x00, 0x00, 0xFC, // 15 Kuyruk ucu
    0x00, 0x00, 0x38, // 16
    0x00, 0x00, 0x00  // 17
};

static const uint8_t orcaMiniShade[54] PROGMEM = {
    0x00, 0x00, 0x00, // 0
    0x00, 0x00, 0x00, // 1
    0x00, 0x08, 0x00, // 2
    0x00, 0x1C, 0x00, // 3
    0x00, 0x3C, 0x00, // 4
    0x00, 0x7E, 0x00, // 5
    0x00, 0x7F, 0x80, // 6
    0x00, 0x3F, 0xC0, // 7
    0x00, 0x0F, 0xE0, // 8
    0x00, 0x07, 0xF0, // 9
    0x00, 0x03, 0xF8, // 10
    0x00, 0x01, 0xFC, // 11
    0x03, 0xC0, 0xFE, // 12
    0x03, 0xC0, 0xFE, // 13
    0x03, 0x80, 0x7C, // 14
    0x00, 0x00, 0x7C, // 15
    0x00, 0x00, 0x18, // 16
    0x00, 0x00, 0x00  // 17
};

// Sinyal isleme
static bool orcaCalibrating = true;
static uint32_t orcaCalibStart = 0;
static float orcaCalibMin = FLT_MAX;
static int orcaCalibTicks = 0;
static float orcaNoise = 1000.0f;
static float orcaVsm = 0.0f;
static bool orcaVInit = false;
static float orcaShown = 0.0f;
static uint32_t orcaSeenSeq = 0;
static uint32_t orcaMotionSince = 0;
static uint32_t orcaLowSince = 0;
static uint32_t orcaLockedAt = 0;
static uint32_t orcaDwellStart = 0;
static uint32_t orcaLastRateT = 0;
static uint32_t orcaLastRatePkts = 0;
static int orcaRate = 0;
static float orcaDeadzone = 0.0f;
static float orcaGain = 0.0f;
static int orcaScore = 0;
static uint8_t orcaSens = 1; // 0 = LOW, 1 = MED (varsayilan), 2 = HIGH
static uint32_t orcaToastUntil = 0;
static int orcaToastState = 0;

// Grafik
static int8_t orcaColH[ORCA_COLS];
static int8_t orcaPeakH[ORCA_COLS];
static uint8_t orcaPeakHold[ORCA_COLS];
static int8_t orcaDrawnH[ORCA_COLS];
static int8_t orcaDrawnPeak[ORCA_COLS];

// UI onbellegi
static int orcaTopCh = -1, orcaTopRate = -1, orcaTopMode = -1, orcaTopSens = -1;
static int orcaBotState = -1, orcaBotScore = -1, orcaBotMode = -1;

// Radar
static float orcaCosT[61], orcaSinT[61];
static bool orcaTrigInit = false;
static float orcaRadAng = 0.0f, orcaRadDir = 1.0f;
static float orcaTrail[6];
static int orcaTrailN = 0;
static bool orcaPrevTgtValid = false;
static int orcaPrevTgtX = 0, orcaPrevTgtY = 0;
static int orcaRadState = 4;
static int orcaRadScore = 0;

// Harici sensor (UART HLK-LD2450 / ESP-NOW)
static bool orcaUartOn = false;
static bool orcaNowOn = false;
static uint8_t orcaLdBuf[30];
static uint8_t orcaLdIdx = 0;
static int16_t orcaUartX = 0, orcaUartY = 0;
static uint32_t orcaUartTgtMs = 0;
static uint32_t orcaSensorSeenMs = 0;
static volatile int16_t orcaNowX = 0, orcaNowY = 0;
static volatile uint32_t orcaNowMs = 0;

struct OrcaBtn {
    uint8_t pin;
    bool stable;
    bool raw;
    bool longFired;
    uint32_t t;
    uint32_t downAt;
};

// ---------------------------------------------------------------- Yardimcilar
static uint16_t orcaDim(uint16_t c, uint8_t s) {
    uint16_t r = ((c >> 11) & 0x1F) >> s;
    uint16_t g = ((c >> 5) & 0x3F) >> s;
    uint16_t b = (c & 0x1F) >> s;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

static void orcaClearFlags() {
    EscPress = false;
    SelPress = false;
    PrevPress = false;
    NextPress = false;
}

static void orcaWaitRelease(uint8_t pin) {
    uint32_t t = millis();
    while (digitalRead(pin) == LOW && (millis() - t) < 1500) delay(10);
}

// Donus: 0 = yok, 1 = kisa basma (birakinca), 2 = uzun basma (basili tutarken tek sefer)
static uint8_t orcaBtnPoll(OrcaBtn &b, uint32_t now, uint32_t holdMs = 550) {
    bool r = (digitalRead(b.pin) == LOW);
    if (r != b.raw) {
        b.raw = r;
        b.t = now;
    }
    if ((now - b.t) > 30 && r != b.stable) {
        b.stable = r;
        if (r) {
            b.downAt = now;
            b.longFired = false;
        } else {
            if (!b.longFired) return 1;
            b.longFired = false;
        }
    }
    if (b.stable && !b.longFired && (now - b.downAt) >= holdMs) {
        b.longFired = true;
        return 2;
    }
    return 0;
}

// ---------------------------------------------------------------- CSI callback
static bool IRAM_ATTR orcaCandHit(const uint8_t *mac, uint32_t now) {
    int freeSlot = -1, oldest = 0;
    uint32_t oldAge = 0;
    for (int i = 0; i < 6; i++) {
        OrcaCand &c = orcaCand[i];
        if (c.cnt && (now - c.first) > 650) c.cnt = 0;
        if (c.cnt && memcmp(c.mac, mac, 6) == 0) {
            c.cnt++;
            return c.cnt >= 3;
        }
        if (!c.cnt) {
            if (freeSlot < 0) freeSlot = i;
        } else {
            uint32_t age = now - c.first;
            if (age >= oldAge) {
                oldAge = age;
                oldest = i;
            }
        }
    }
    int slot = (freeSlot >= 0) ? freeSlot : oldest;
    memcpy(orcaCand[slot].mac, mac, 6);
    orcaCand[slot].cnt = 1;
    orcaCand[slot].first = now;
    return false;
}

static void IRAM_ATTR orcaCsiCb(void *ctx, wifi_csi_info_t *info) {
    orcaDbgCb = orcaDbgCb + 1;
    if (!orcaRunning || !info || !info->buf || info->len < 128) return;
    if (info->rx_ctrl.rssi < -92) return;
    const uint8_t *mac = info->mac;
    if (mac[0] & 0x01) return;

    const int8_t *b = (const int8_t *)info->buf;
    uint32_t mag[ORCA_NSUB];
    uint32_t total = 0;
    int k = 0;
    for (int i = 6; i <= 57; i++) {
        if (i >= 31 && i <= 33) continue;
        int im = b[2 * i];
        int re = b[2 * i + 1];
        int a = re < 0 ? -re : re;
        int c = im < 0 ? -im : im;
        int mx = a > c ? a : c;
        int mn = a > c ? c : a;
        uint32_t m = (uint32_t)((mx << 3) + mn * 3);
        mag[k++] = m;
        total += m;
    }
    if (!total) return;

    uint16_t cur[ORCA_NSUB];
    for (int j = 0; j < ORCA_NSUB; j++) cur[j] = (uint16_t)((mag[j] << 15) / total);

    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000ULL);

    portENTER_CRITICAL(&orcaMux);
    if (!orcaLocked) {
        if (orcaCandHit(mac, now)) {
            memcpy(orcaLockedMac, mac, 6);
            for (int j = 0; j < ORCA_NSUB; j++) orcaRef[j] = cur[j];
            orcaLastPktMs = now;
            orcaAccSum = 0;
            orcaAccMax = 0;
            orcaAccCnt = 0;
            for (int s = 0; s < 6; s++) orcaCand[s].cnt = 0;
            orcaLockSeq = orcaLockSeq + 1;
            orcaLocked = true;
        }
    } else if (memcmp(mac, orcaLockedMac, 6) == 0) {
        uint32_t d = 0;
        for (int j = 0; j < ORCA_NSUB; j++) {
            int diff = (int)cur[j] - (int)orcaRef[j];
            d += (uint32_t)(diff < 0 ? -diff : diff);
            orcaRef[j] = (uint16_t)((((uint32_t)orcaRef[j] * 7) + cur[j]) >> 3);
        }
        orcaAccSum += d;
        if (d > orcaAccMax) orcaAccMax = d;
        orcaAccCnt++;
        orcaPktTotal++;
        orcaLastPktMs = now;
    }
    portEXIT_CRITICAL(&orcaMux);
}

static void IRAM_ATTR orcaPromiscCb(void *buf, wifi_promiscuous_pkt_type_t type) {
    (void)buf;
    (void)type;
}

// ---------------------------------------------------------------- ESP-NOW (harici 2D sensor)
// Beklenen paket: 'O','R','C','A', int16 x_mm (little-endian), int16 y_mm
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void orcaEspNowCb(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    (void)info;
#else
static void orcaEspNowCb(const uint8_t *mac, const uint8_t *data, int len) {
    (void)mac;
#endif
    if (len >= 8 && data[0] == 'O' && data[1] == 'R' && data[2] == 'C' && data[3] == 'A') {
        orcaNowX = (int16_t)(data[4] | (data[5] << 8));
        orcaNowY = (int16_t)(data[6] | (data[7] << 8));
        orcaNowMs = millis();
    }
}

static void orcaUartBegin() {
    if (orcaUartOn) return;
    Serial1.begin(ORCA_LD2450_BAUD, SERIAL_8N1, ORCA_LD2450_RX, ORCA_LD2450_TX);
    orcaLdIdx = 0;
    orcaUartOn = true;
}

static void orcaUartEnd() {
    if (!orcaUartOn) return;
    Serial1.end();
    orcaUartOn = false;
}

static int16_t orcaLdDecode(uint16_t raw) {
    int16_t v = (int16_t)(raw & 0x7FFF);
    return (raw & 0x8000) ? v : (int16_t)(-v);
}

// Genisleme kancasi: taze hedef varsa true doner, x/y milimetre (x yanal, y ileri).
inline bool probeExternalSpatialHardware(int16_t &xMm, int16_t &yMm) {
    uint32_t now = millis();

    if (orcaUartOn) {
        int guard = 96;
        while (Serial1.available() && guard-- > 0) {
            uint8_t c = (uint8_t)Serial1.read();
            static const uint8_t hdr[4] = {0xAA, 0xFF, 0x03, 0x00};
            if (orcaLdIdx < 4) {
                if (c == hdr[orcaLdIdx]) {
                    orcaLdBuf[orcaLdIdx++] = c;
                } else if (c == 0xAA) {
                    orcaLdBuf[0] = c;
                    orcaLdIdx = 1;
                } else {
                    orcaLdIdx = 0;
                }
                continue;
            }
            orcaLdBuf[orcaLdIdx++] = c;
            if (orcaLdIdx >= 30) {
                orcaLdIdx = 0;
                if (orcaLdBuf[28] == 0x55 && orcaLdBuf[29] == 0xCC) {
                    orcaSensorSeenMs = now;
                    int32_t bestR = 0x7FFFFFFF;
                    bool found = false;
                    for (int t = 0; t < 3; t++) {
                        int o = 4 + t * 8;
                        int16_t x = orcaLdDecode((uint16_t)(orcaLdBuf[o] | (orcaLdBuf[o + 1] << 8)));
                        int16_t y = orcaLdDecode((uint16_t)(orcaLdBuf[o + 2] | (orcaLdBuf[o + 3] << 8)));
                        if (x == 0 && y == 0) continue;
                        int32_t r2 = (int32_t)x * x + (int32_t)y * y;
                        if (r2 < bestR) {
                            bestR = r2;
                            orcaUartX = x;
                            orcaUartY = y;
                            found = true;
                        }
                    }
                    if (found) orcaUartTgtMs = now;
                }
            }
        }
    }

    if (orcaUartTgtMs && (now - orcaUartTgtMs) < 800) {
        xMm = orcaUartX;
        yMm = orcaUartY;
        return true;
    }
    if (orcaNowMs && (now - orcaNowMs) < 1000) {
        xMm = orcaNowX;
        yMm = orcaNowY;
        orcaSensorSeenMs = now;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- Radyo
static void orcaScanChannels() {
    WiFi.mode(WIFI_OFF);
    delay(150);
    int8_t best[12];
    bool used[12];
    for (int i = 0; i < 12; i++) {
        best[i] = -127;
        used[i] = false;
    }
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(60);
    int n = WiFi.scanNetworks(false, true, false, 110);
    for (int i = 0; i < n; i++) {
        int ch = WiFi.channel(i);
        int r = WiFi.RSSI(i);
        if (ch >= 1 && ch <= 11 && r > best[ch]) best[ch] = (int8_t)r;
    }
    WiFi.scanDelete();

    orcaChCount = 0;
    while (orcaChCount < 11) {
        int pick = -1;
        for (int c = 1; c <= 11; c++) {
            if (!used[c] && best[c] > -127 && (pick < 0 || best[c] > best[pick])) pick = c;
        }
        if (pick < 0) break;
        used[pick] = true;
        orcaChList[orcaChCount++] = (uint8_t)pick;
    }
    const uint8_t fb[3] = {1, 6, 11};
    for (int i = 0; i < 3; i++) {
        if (!used[fb[i]]) {
            used[fb[i]] = true;
            orcaChList[orcaChCount++] = fb[i];
        }
    }
    orcaChIdx = 0;
}

static void orcaBuildProbe(uint8_t ch) {
    uint8_t mac[6];
    esp_wifi_get_mac(WIFI_IF_STA, mac);
    int i = 0;
    orcaProbe[i++] = 0x40; // Probe Request
    orcaProbe[i++] = 0x00;
    orcaProbe[i++] = 0x00; // duration
    orcaProbe[i++] = 0x00;
    for (int k = 0; k < 6; k++) orcaProbe[i++] = 0xFF;   // addr1 broadcast
    for (int k = 0; k < 6; k++) orcaProbe[i++] = mac[k]; // addr2
    for (int k = 0; k < 6; k++) orcaProbe[i++] = 0xFF;   // addr3 broadcast BSSID
    orcaProbe[i++] = 0x00;                               // seq
    orcaProbe[i++] = 0x00;
    orcaProbe[i++] = 0x00; // SSID IE (wildcard)
    orcaProbe[i++] = 0x00;
    orcaProbe[i++] = 0x01; // Supported Rates: yalnizca OFDM 6..54 Mbps
    orcaProbe[i++] = 0x08;
    orcaProbe[i++] = 0x0C;
    orcaProbe[i++] = 0x12;
    orcaProbe[i++] = 0x18;
    orcaProbe[i++] = 0x24;
    orcaProbe[i++] = 0x30;
    orcaProbe[i++] = 0x48;
    orcaProbe[i++] = 0x60;
    orcaProbe[i++] = 0x6C;
    orcaProbe[i++] = 0x03; // DS Parameter Set
    orcaProbe[i++] = 0x01;
    orcaProbeChPos = (uint8_t)i;
    orcaProbe[i++] = ch;
    orcaProbeLen = (uint8_t)i;
}

static void orcaSendProbe(uint8_t ch) {
    orcaProbe[orcaProbeChPos] = ch;
    esp_err_t e = esp_wifi_80211_tx(orcaTxIf, orcaProbe, orcaProbeLen, false);
    orcaDbgTx = (int)e;
    if (e == ESP_ERR_WIFI_IF && orcaTxIf == WIFI_IF_STA) orcaTxIf = WIFI_IF_AP;
}

static bool orcaStartRadio(uint8_t firstCh) {
    WiFi.mode(WIFI_AP_STA);
    delay(80);

    wifi_country_t country;
    memset(&country, 0, sizeof(country));
    country.cc[0] = 'C';
    country.cc[1] = 'N';
    country.cc[2] = 0;
    country.schan = 1;
    country.nchan = 13;
    country.max_tx_power = 20;
    country.policy = WIFI_COUNTRY_POLICY_MANUAL;
    esp_wifi_set_country(&country);

    wifi_config_t ap;
    memset(&ap, 0, sizeof(ap));
    memcpy(ap.ap.ssid, "orca", 4);
    ap.ap.ssid_len = 4;
    ap.ap.channel = firstCh;
    ap.ap.authmode = WIFI_AUTH_OPEN;
    ap.ap.ssid_hidden = 1;
    ap.ap.max_connection = 0;
    ap.ap.beacon_interval = 100;
    esp_err_t e = esp_wifi_set_config(WIFI_IF_AP, &ap);
    if (e != ESP_OK) {
        ap.ap.max_connection = 1;
        e = esp_wifi_set_config(WIFI_IF_AP, &ap);
    }
    if (e != ESP_OK) return false;

    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20);
    esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20);
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(4, 4, 0)
    esp_wifi_config_80211_tx_rate(WIFI_IF_STA, WIFI_PHY_RATE_6M);
    esp_wifi_config_80211_tx_rate(WIFI_IF_AP, WIFI_PHY_RATE_6M);
#endif
    esp_wifi_set_channel(firstCh, WIFI_SECOND_CHAN_NONE);

    orcaRunning = true;

    wifi_promiscuous_filter_t filt;
    filt.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA;
    esp_wifi_set_promiscuous_filter(&filt);
    esp_wifi_set_promiscuous_rx_cb(orcaPromiscCb);
    esp_wifi_set_promiscuous(true);

    wifi_csi_config_t csi;
    memset(&csi, 0, sizeof(csi));
    csi.lltf_en = true;
    csi.htltf_en = true;
    csi.stbc_htltf2_en = true;
    csi.ltf_merge_en = true;
    csi.channel_filter_en = true;
    csi.manu_scale = false;
    csi.shift = 0;
    csi.dump_ack_en = false;
    if (esp_wifi_set_csi_config(&csi) != ESP_OK) {
        orcaRunning = false;
        return false;
    }
    esp_wifi_set_csi_rx_cb(orcaCsiCb, NULL);
    if (esp_wifi_set_csi(true) != ESP_OK) {
        orcaRunning = false;
        return false;
    }

    orcaTxIf = WIFI_IF_STA;
    orcaBuildProbe(firstCh);

    if (esp_now_init() == ESP_OK) {
        esp_now_register_recv_cb(orcaEspNowCb);
        orcaNowOn = true;
    }
    return true;
}

static void orcaStopRadio() {
    orcaRunning = false;
    esp_wifi_set_csi(false);
    esp_wifi_set_csi_rx_cb(NULL, NULL);
    esp_wifi_set_promiscuous(false);
    esp_wifi_set_promiscuous_rx_cb(NULL);
    if (orcaNowOn) {
        esp_now_unregister_recv_cb();
        esp_now_deinit();
        orcaNowOn = false;
    }
    orcaUartEnd();
    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true, false);
    WiFi.mode(WIFI_OFF);
    delay(150);
}

// ---------------------------------------------------------------- Cizim & Sentry
static void orcaClearGraphArea() { tft.fillRect(0, 21, 320, 125, TFT_BLACK); }

static void orcaDrawHudCorners(uint16_t col) {
    // 1D (x=8..311) ve SENTRY alaninin disinda kalan kose HUD parantezleri
    tft.drawFastHLine(2, 22, 6, col);
    tft.drawFastVLine(2, 22, 6, col);
    tft.drawFastHLine(312, 22, 6, col);
    tft.drawFastVLine(317, 22, 6, col);
    tft.drawFastHLine(2, 144, 6, col);
    tft.drawFastVLine(2, 139, 6, col);
    tft.drawFastHLine(312, 144, 6, col);
    tft.drawFastVLine(317, 139, 6, col);
}

static void orcaDrawRxPulse(bool active) {
    uint16_t c = active ? 0xDFDF : orcaDim(orcaPri, 2);
    tft.fillRect(186, 9, 3, 3, c);
}

static FS *orcaSentryFs(bool &isSd) {
    if (sdcardMounted) {
        isSd = true;
        return &SD;
    }
    if (checkLittleFsSizeNM()) {
        isSd = false;
        return &LittleFS;
    }
    isSd = false;
    return nullptr;
}

static void orcaFormatTime(char *out, size_t sz, uint32_t nowMs) {
    time_t t = time(NULL);
    if (t > 1700000000L) {
        struct tm ti;
        localtime_r(&t, &ti);
        snprintf(out, sz, "%02d:%02d:%02d", ti.tm_hour, ti.tm_min, ti.tm_sec);
    } else {
        uint32_t s = nowMs / 1000U;
        uint32_t h = (s / 3600U) % 100U;
        uint32_t m = (s / 60U) % 60U;
        uint32_t sec = s % 60U;
        snprintf(out, sz, "U%02lu:%02lu:%02lu", (unsigned long)h, (unsigned long)m, (unsigned long)sec);
    }
}

static void orcaSentryPushLine(const char *line) {
    for (int i = ORCA_SENTRY_SHOW - 1; i > 0; i--) {
        memcpy(orcaSentryLines[i], orcaSentryLines[i - 1], sizeof(orcaSentryLines[i]));
    }
    snprintf(orcaSentryLines[0], sizeof(orcaSentryLines[0]), "%s", line);
    if (orcaSentryLineCnt < ORCA_SENTRY_SHOW) orcaSentryLineCnt++;
}

static void orcaSentryLoadLog() {
    orcaSentryLineCnt = 0;
    orcaSentryTotal = 0;
    orcaSentryPeak = 0;
    orcaSentryDirty = true;
    orcaSentryLoaded = true;

    FS *fs = orcaSentryFs(orcaSentryIsSd);
    orcaSentryFsOk = (fs != nullptr);
    if (!fs || !fs->exists(ORCA_SENTRY_LOG)) return;

    File f = fs->open(ORCA_SENTRY_LOG, FILE_READ);
    if (!f) return;

    char buf[64];
    int pos = 0;
    while (f.available()) {
        int ch = f.read();
        if (ch < 0) break;
        if (ch == '\r') continue;
        if (ch == '\n' || pos >= (int)sizeof(buf) - 1) {
            buf[pos] = '\0';
            if (pos > 4) {
                orcaSentryTotal++;
                const char *sp = strstr(buf, "S:");
                if (sp) {
                    int sc = atoi(sp + 2);
                    if (sc > orcaSentryPeak) orcaSentryPeak = sc;
                }
                orcaSentryPushLine(buf);
            }
            pos = 0;
        } else {
            buf[pos++] = (char)ch;
        }
    }
    if (pos > 4) {
        buf[pos] = '\0';
        orcaSentryTotal++;
        const char *sp = strstr(buf, "S:");
        if (sp) {
            int sc = atoi(sp + 2);
            if (sc > orcaSentryPeak) orcaSentryPeak = sc;
        }
        orcaSentryPushLine(buf);
    }
    f.close();
}

static void orcaSentryLogEvent(uint32_t nowMs, int ch, int score) {
    char tbuf[12];
    orcaFormatTime(tbuf, sizeof(tbuf), nowMs);
    orcaSentryTotal++;
    if (score > orcaSentryPeak) orcaSentryPeak = score;

    char line[32];
    snprintf(line, sizeof(line), "#%02u %s C%02d S:%03d", (unsigned)(orcaSentryTotal % 100U), tbuf, ch, score);
    orcaSentryPushLine(line);
    orcaSentryDirty = true;

    FS *fs = orcaSentryFs(orcaSentryIsSd);
    orcaSentryFsOk = (fs != nullptr);
    if (!fs) return;

    if (fs->exists(ORCA_SENTRY_LOG)) {
        File chk = fs->open(ORCA_SENTRY_LOG, FILE_READ);
        bool tooBig = (chk && chk.size() >= ORCA_SENTRY_MAX_BYTES);
        if (chk) chk.close();
        if (tooBig) fs->remove(ORCA_SENTRY_LOG);
    }

    File f = fs->open(ORCA_SENTRY_LOG, FILE_APPEND);
    if (!f) f = fs->open(ORCA_SENTRY_LOG, FILE_WRITE);
    if (f) {
        f.println(line);
        f.close();
    }
}

static void orcaSentryClearLog() {
    FS *fs = orcaSentryFs(orcaSentryIsSd);
    orcaSentryFsOk = (fs != nullptr);
    if (fs && fs->exists(ORCA_SENTRY_LOG)) {
        fs->remove(ORCA_SENTRY_LOG);
    }
    orcaSentryLineCnt = 0;
    orcaSentryTotal = 0;
    orcaSentryPeak = 0;
    orcaSentryDirty = true;
}

static void orcaDrawMiniAlbinoOrca(int ox, int oy, bool alert) {
    const uint16_t cBody = TFT_WHITE;
    const uint16_t cShade = 0x9E7F; // Yumusak buz-mavisi golge
    const uint16_t cEdge = alert ? 0xFD20 : orcaPri;
    const uint16_t cEye = alert ? 0xF800 : orcaDim(orcaPri, 1);

    // 2x olcekli 24x18 -> 48x36 piksel albino Orca (sinir: 236..312, 38..118)
    for (int r = 0; r < 18; r++) {
        for (int c = 0; c < 24; c++) {
            uint8_t mask = (uint8_t)(0x80 >> (c & 7));
            int idx = r * 3 + (c >> 3);
            bool b = (pgm_read_byte(&orcaMiniBody[idx]) & mask) != 0;
            if (!b) continue;
            bool sh = (pgm_read_byte(&orcaMiniShade[idx]) & mask) != 0;

            // Kenar kontrolu (parlak cyan / alarm konturu)
            bool edge = (r == 0 || r == 17 || c == 0 || c == 23);
            if (!edge) {
                const int dr[4] = {-1, 1, 0, 0};
                const int dc[4] = {0, 0, -1, 1};
                for (int n = 0; n < 4; n++) {
                    int nr = r + dr[n], nc = c + dc[n];
                    uint8_t nm = (uint8_t)(0x80 >> (nc & 7));
                    if ((pgm_read_byte(&orcaMiniBody[nr * 3 + (nc >> 3)]) & nm) == 0) {
                        edge = true;
                        break;
                    }
                }
            }
            uint16_t col = edge ? cEdge : (sh ? cShade : cBody);
            tft.fillRect(ox + c * 2, oy + r * 2, 2, 2, col);
        }
    }
    // Goz detayi
    tft.fillRect(ox + 10, oy + 16, 2, 2, cEye);
}

static void orcaSentryDrawMascot(bool alert) {
    // Sag panel: x = 234..314, y = 24..142
    tft.fillRect(234, 24, 80, 118, TFT_BLACK);

    tft.setTextDatum(TL_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(alert ? 0xFD20 : orcaDim(orcaPri, 1), TFT_BLACK);
    const char *st = orcaSentryFsOk ? (orcaSentryIsSd ? "LOG:SD" : "LOG:FS") : "LOG:--";
    tft.drawString(st, 256, 27);

    int bob = (orcaSentryAnimStep & 2) ? -2 : 1;
    int ox = 250;
    int oy = 60 + bob;

    if (alert) {
        uint16_t rCol = (orcaSentryAnimStep & 1) ? 0xF800 : 0xFD20;
        tft.drawCircle(274, 77, 27, rCol);
        tft.drawCircle(274, 77, 32, orcaDim(rCol, 1));
    } else {
        // Sakin modda yukselen minik buz kabarciklari
        int b1y = 54 - (orcaSentryAnimStep % 4) * 3;
        int b2y = 50 - ((orcaSentryAnimStep + 2) % 4) * 3;
        tft.fillRect(246, b1y, 2, 2, orcaPri);
        tft.fillRect(253, b2y, 2, 2, orcaDim(orcaPri, 1));
    }

    orcaDrawMiniAlbinoOrca(ox, oy, alert);

    tft.setTextColor(alert ? 0xF800 : orcaPri, TFT_BLACK);
    tft.drawString(alert ? "ALERT!" : "FROST", alert ? 256 : 259, 114);
    tft.setTextColor(orcaDim(orcaPri, 1), TFT_BLACK);
    tft.drawString("HOLD 0:CLR", 244, 128);
}

static void orcaSentryDrawFrame(uint32_t now, bool full) {
    bool alert = (orcaSentryAlertUntil && (int32_t)(orcaSentryAlertUntil - now) > 0);
    if (!alert) orcaSentryAlertUntil = 0;

    if (full) {
        orcaClearGraphArea();
        tft.drawFastVLine(232, 24, 118, orcaDim(orcaPri, 2));
        tft.setTextDatum(TL_DATUM);
        tft.setTextSize(1);
        tft.setTextColor(orcaDim(orcaPri, 1), TFT_BLACK);
        tft.drawString("LVL", 8, 27);
        tft.drawRect(30, 26, 194, 9, orcaDim(orcaPri, 1));
        tft.drawFastHLine(8, 52, 218, orcaDim(orcaPri, 2));
        orcaSentryPrevBarW = -1;
        orcaSentryDirty = true;
        orcaSentryPrevAlert = !alert;
    }

    if (full || alert != orcaSentryPrevAlert) {
        uint16_t bCol = alert ? 0xFD20 : orcaPri;
        orcaDrawHudCorners(bCol);
        tft.drawFastHLine(0, 20, 320, alert ? 0xFD20 : orcaDim(orcaPri, 1));
        tft.drawFastHLine(0, 146, 320, alert ? 0xFD20 : orcaDim(orcaPri, 1));
        orcaSentryPrevAlert = alert;
    }

    // Canli sinyal siddeti bari (x=31..222, w=192, y=27..33)
    int sc = orcaCalibrating ? 0 : orcaScore;
    int bw = (sc > 700 ? 700 : sc) * 192 / 700;
    if (bw != orcaSentryPrevBarW) {
        tft.fillRect(31, 27, 192, 7, TFT_BLACK);
        if (bw > 0) {
            uint16_t bc = (sc >= 300) ? 0xFD20 : orcaPri;
            tft.fillRect(31, 27, bw, 7, bc);
            if (bw > 3) tft.drawFastVLine(31 + bw - 1, 27, 7, 0xDFDF);
        }
        orcaSentryPrevBarW = bw;
    }

    if (orcaSentryDirty) {
        // Ozet istatistik satiri (y=40..49)
        tft.fillRect(8, 39, 220, 11, TFT_BLACK);
        char sbuf[32];
        snprintf(sbuf, sizeof(sbuf), "EVT:%03u  PEAK:%03d", (unsigned)orcaSentryTotal, orcaSentryPeak);
        tft.setTextDatum(TL_DATUM);
        tft.setTextSize(1);
        tft.setTextColor(0xDFDF, TFT_BLACK);
        tft.drawString(sbuf, 8, 41);

        // Son 6 olay listesi (y=56..140)
        tft.fillRect(8, 55, 220, 86, TFT_BLACK);
        if (orcaSentryLineCnt == 0) {
            tft.setTextColor(orcaDim(orcaPri, 1), TFT_BLACK);
            tft.drawString("NO SURGE EVENTS YET", 26, 86);
            tft.setTextColor(orcaDim(orcaPri, 2), TFT_BLACK);
            tft.drawString("MONITORING WI-FI CSI...", 18, 100);
        } else {
            for (int i = 0; i < (int)orcaSentryLineCnt; i++) {
                uint16_t lc = (i == 0) ? 0xDFDF : (i < 3 ? orcaPri : orcaDim(orcaPri, 1));
                tft.setTextColor(lc, TFT_BLACK);
                tft.drawString(orcaSentryLines[i], 8, 58 + i * 14);
            }
        }
        orcaSentryDirty = false;
    }

    orcaSentryDrawMascot(alert);
}

static void orcaDrawColumn(int i) {
    const int x = ORCA_GX + i * 4;
    int h = orcaColH[i];
    int pk = orcaPeakH[i];
    if (h > ORCA_HMAX) h = ORCA_HMAX;
    if (pk > ORCA_HMAX) pk = ORCA_HMAX;

    const uint16_t cGrid = orcaDim(orcaPri, 2);
    const uint16_t cMid = orcaDim(orcaPri, 1);
    const uint16_t cCore = 0xDFDF; // Yumusak buz-beyazi

    tft.fillRect(x, ORCA_GY0, 4, ORCA_GH, TFT_BLACK);

    if ((i & 3) == 0) {
        tft.drawPixel(x + 1, ORCA_CY - 20, cGrid);
        tft.drawPixel(x + 1, ORCA_CY + 20, cGrid);
        tft.drawPixel(x + 1, ORCA_CY - 40, cGrid);
        tft.drawPixel(x + 1, ORCA_CY + 40, cGrid);
    }

    if (h <= 0) {
        tft.drawFastHLine(x, ORCA_CY, 4, cGrid);
    } else {
        tft.fillRect(x, ORCA_CY - h, 3, 2 * h + 1, cMid);
        int hMid = (h * 2) / 3;
        if (hMid >= 1) {
            tft.fillRect(x, ORCA_CY - hMid, 3, 2 * hMid + 1, orcaPri);
        }
        int hCore = h / 4;
        if (h >= 16 && hCore >= 1) {
            tft.fillRect(x, ORCA_CY - hCore, 3, 2 * hCore + 1, cCore);
        } else {
            tft.drawFastHLine(x, ORCA_CY, 3, orcaPri);
        }
        uint16_t tipCol = (h >= 34) ? cCore : orcaPri;
        tft.drawFastHLine(x, ORCA_CY - h, 3, tipCol);
        tft.drawFastHLine(x, ORCA_CY + h, 3, tipCol);
        tft.drawPixel(x + 3, ORCA_CY, cGrid);
    }

    if (pk > h + 1 && pk <= ORCA_HMAX) {
        uint16_t pkCol = (pk >= 36) ? cCore : orcaPri;
        tft.drawFastHLine(x, ORCA_CY - pk, 3, pkCol);
        tft.drawFastHLine(x, ORCA_CY + pk, 3, pkCol);
    }

    orcaDrawnH[i] = (int8_t)h;
    orcaDrawnPeak[i] = (int8_t)pk;
}

static void orcaRedrawColumns() {
    for (int i = 0; i < ORCA_COLS; i++) {
        if (orcaDrawnH[i] != orcaColH[i] || orcaDrawnPeak[i] != orcaPeakH[i]) orcaDrawColumn(i);
    }
}

static void orcaInvalidateColumns() {
    for (int i = 0; i < ORCA_COLS; i++) {
        orcaDrawnH[i] = -1;
        orcaDrawnPeak[i] = -1;
    }
}

static void orcaTopBar(bool full) {
    if (full || orcaTopMode != orcaMode) {
        tft.fillRect(0, 0, 320, 20, TFT_BLACK);
        tft.setTextDatum(TL_DATUM);
        tft.setTextSize(2);
        tft.setTextColor(orcaPri, TFT_BLACK);
        const char *title = (orcaMode == 0) ? "ORCA SONAR [1D]" : (orcaMode == 1 ? "ORCA SONAR [2D]" : "ORCA SENTRY");
        tft.drawString(title, 4, 2);
        tft.drawFastHLine(0, 20, 320, orcaDim(orcaPri, 1));
        tft.drawFastHLine(0, 146, 320, orcaDim(orcaPri, 1));
        if (orcaMode == 0) orcaDrawHudCorners(orcaPri);
        orcaDrawRxPulse(orcaPulseLit);
        orcaTopMode = orcaMode;
        orcaTopCh = -1;
        orcaTopSens = -1;
    }
    int ch = orcaChList[orcaChIdx];
    int sensKey = (orcaMode != 1) ? (int)orcaSens : -2;
    if (ch != orcaTopCh || orcaRate != orcaTopRate || sensKey != orcaTopSens) {
        static const char *sTag[3] = {"LOW", "MED", "HI"};
        char buf[28];
        if (orcaMode != 1) {
            uint8_t si = (orcaSens <= 2) ? orcaSens : 1;
            snprintf(buf, sizeof(buf), "[%s] CH:%02d %2dp/s", sTag[si], ch, orcaRate);
        } else {
            snprintf(buf, sizeof(buf), "CH:%02d  %2dp/s", ch, orcaRate);
        }
        tft.fillRect(192, 0, 128, 20, TFT_BLACK);
        tft.setTextDatum(TL_DATUM);
        tft.setTextSize(1);
        tft.setTextColor(orcaPri, TFT_BLACK);
        tft.drawString(buf, 320 - tft.textWidth(buf) - 4, 6);
        orcaTopCh = ch;
        orcaTopRate = orcaRate;
        orcaTopSens = sensKey;
    }
}

static void orcaBottomBar(int state, int score) {
    if (state == orcaBotState && score == orcaBotScore && orcaMode == orcaBotMode) return;
    static const char *labels[14] = {
        "[CALIBRATING...]",
        "[CALM // IDLE]",
        "[RIPPLE // MOTION]",
        "[SURGE // DETECT!]",
        "[NO SENSOR]",
        "[SENSOR // CLEAR]",
        "[TARGET // LOCK]",
        "[SENS // LOW]",
        "[SENS // MED]",
        "[SENS // HIGH]",
        "[RE-CALIBRATE]",
        "[SENTRY // ARMED]",
        "[SURGE // LOGGED!]",
        "[LOG // CLEARED]"
    };
    static const uint16_t colors[14] = {
        0xFFE0, 0x0000, 0x0000, 0xFD20, 0x7BEF, 0x0000, 0xF800,
        0x7BEF, 0x0000, 0xFFE0, 0xFFE0, 0x0000, 0xFD20, 0xFFE0
    };
    if (state < 0 || state > 13) state = 1;
    uint16_t col = colors[state];
    if (state == 1 || state == 5) col = orcaDim(orcaPri, 0);
    else if (state == 2 || state == 8 || state == 11) col = orcaPri;

    tft.fillRect(0, 147, 320, 23, TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.setTextSize(2);
    tft.setTextColor(col, TFT_BLACK);
    tft.drawString(labels[state], 2, 151);

    const char *nextTag = (orcaMode == 0) ? "2D" : (orcaMode == 1 ? "SN" : "1D");
    char buf[24];
    snprintf(buf, sizeof(buf), "%03d [14:%s][0:X]", score, nextTag);
    tft.setTextSize(1);
    tft.setTextColor(orcaPri, TFT_BLACK);
    tft.drawString(buf, 320 - tft.textWidth(buf) - 3, 155);

    orcaBotState = state;
    orcaBotScore = score;
    orcaBotMode = orcaMode;
}

static void orcaRadarInitTrig() {
    if (orcaTrigInit) return;
    for (int i = 0; i <= 60; i++) {
        float rad = (float)(i * 3) * 0.01745329252f;
        orcaCosT[i] = cosf(rad);
        orcaSinT[i] = sinf(rad);
    }
    orcaTrigInit = true;
}

static void orcaRadarGrid() {
    const uint16_t cO = orcaDim(orcaPri, 1);
    const uint16_t cI = orcaDim(orcaPri, 2);
    for (int r = 30; r <= ORCA_RR; r += 30) {
        uint16_t col = (r == ORCA_RR) ? cO : cI;
        int px = ORCA_RCX + (int)(r * orcaCosT[0]);
        int py = ORCA_RCY - (int)(r * orcaSinT[0]);
        for (int a = 1; a <= 60; a++) {
            int nx = ORCA_RCX + (int)(r * orcaCosT[a] + (orcaCosT[a] >= 0 ? 0.5f : -0.5f));
            int ny = ORCA_RCY - (int)(r * orcaSinT[a] + 0.5f);
            tft.drawLine(px, py, nx, ny, col);
            px = nx;
            py = ny;
        }
    }
    tft.drawFastHLine(ORCA_RCX - ORCA_RR, ORCA_RCY, 2 * ORCA_RR + 1, cO);
    for (int a = 30; a <= 150; a += 30) {
        int i = a / 3;
        int x = ORCA_RCX + (int)(ORCA_RR * orcaCosT[i] + (orcaCosT[i] >= 0 ? 0.5f : -0.5f));
        int y = ORCA_RCY - (int)(ORCA_RR * orcaSinT[i] + 0.5f);
        tft.drawLine(ORCA_RCX, ORCA_RCY, x, y, cI);
    }
}

static void orcaBeamLine(float angDeg, uint16_t col) {
    float rad = angDeg * 0.01745329252f;
    int x = ORCA_RCX + (int)(ORCA_RR * cosf(rad) + (cosf(rad) >= 0 ? 0.5f : -0.5f));
    int y = ORCA_RCY - (int)(ORCA_RR * sinf(rad) + 0.5f);
    tft.drawLine(ORCA_RCX, ORCA_RCY, x, y, col);
}

static void orcaRadarReset() {
    orcaRadarInitTrig();
    orcaTrailN = 0;
    orcaPrevTgtValid = false;
    orcaRadAng = 0.0f;
    orcaRadDir = 1.0f;
    orcaRadState = 4;
    orcaRadScore = 0;
}

static void orcaRadarFrame() {
    // 1) eski izi ve hedefi sil
    for (int k = 0; k < orcaTrailN; k++) orcaBeamLine(orcaTrail[k], TFT_BLACK);
    if (orcaPrevTgtValid) tft.fillCircle(orcaPrevTgtX, orcaPrevTgtY, 7, TFT_BLACK);

    // 2) izgara
    orcaRadarGrid();

    // 3) tarama isini ilerlet
    orcaRadAng += orcaRadDir * 4.0f;
    if (orcaRadAng >= 180.0f) {
        orcaRadAng = 180.0f;
        orcaRadDir = -1.0f;
    } else if (orcaRadAng <= 0.0f) {
        orcaRadAng = 0.0f;
        orcaRadDir = 1.0f;
    }
    for (int k = 5; k > 0; k--) orcaTrail[k] = orcaTrail[k - 1];
    orcaTrail[0] = orcaRadAng;
    if (orcaTrailN < 6) orcaTrailN++;
    for (int k = orcaTrailN - 1; k >= 0; k--) {
        uint16_t c = (k == 0) ? orcaPri : orcaDim(orcaPri, (uint8_t)(k < 3 ? 1 : 2));
        orcaBeamLine(orcaTrail[k], c);
    }

    // 4) harici sensor
    int16_t xm = 0, ym = 0;
    bool tgt = probeExternalSpatialHardware(xm, ym);
    bool alive = orcaSensorSeenMs && ((millis() - orcaSensorSeenMs) < 2000);
    orcaPrevTgtValid = false;
    orcaRadScore = 0;
    if (tgt && ym > 0) {
        int px = ORCA_RCX + (int)((int32_t)xm * ORCA_RR / 6000);
        int py = ORCA_RCY - (int)((int32_t)ym * ORCA_RR / 6000);
        if (px < ORCA_RCX - ORCA_RR) px = ORCA_RCX - ORCA_RR;
        if (px > ORCA_RCX + ORCA_RR) px = ORCA_RCX + ORCA_RR;
        if (py < ORCA_GY0 + 6) py = ORCA_GY0 + 6;
        if (py > ORCA_RCY - 2) py = ORCA_RCY - 2;
        tft.fillCircle(px, py, 3, 0xF800);
        tft.drawCircle(px, py, 6, TFT_WHITE);
        orcaPrevTgtValid = true;
        orcaPrevTgtX = px;
        orcaPrevTgtY = py;
        int32_t dcm = (int32_t)(sqrtf((float)((int32_t)xm * xm + (int32_t)ym * ym)) / 10.0f);
        if (dcm > 999) dcm = 999;
        orcaRadScore = (int)dcm;
        orcaRadState = 6;
    } else {
        orcaRadState = alive ? 5 : 4;
    }
}

// ---------------------------------------------------------------- Motor
static void orcaResetCalib(uint32_t now) {
    orcaCalibrating = true;
    orcaCalibStart = now;
    orcaCalibMin = FLT_MAX;
    orcaCalibTicks = 0;
    orcaVInit = false;
    orcaVsm = 0.0f;
    orcaShown = 0.0f;
    orcaScore = 0;
    orcaMotionSince = 0;
}

static void orcaClearGraphState() {
    memset(orcaColH, 0, sizeof(orcaColH));
    memset(orcaPeakH, 0, sizeof(orcaPeakH));
    memset(orcaPeakHold, 0, sizeof(orcaPeakHold));
    orcaInvalidateColumns();
    if (orcaMode == 0) orcaClearGraphArea();
}

static void orcaHop(uint32_t now) {
    orcaChIdx = (uint8_t)((orcaChIdx + 1) % orcaChCount);
    esp_wifi_set_channel(orcaChList[orcaChIdx], WIFI_SECOND_CHAN_NONE);
    portENTER_CRITICAL(&orcaMux);
    orcaLocked = false;
    for (int s = 0; s < 6; s++) orcaCand[s].cnt = 0;
    orcaAccSum = 0;
    orcaAccMax = 0;
    orcaAccCnt = 0;
    portEXIT_CRITICAL(&orcaMux);
    orcaResetCalib(now);
    orcaRate = 0;
    orcaLowSince = 0;
    orcaLastRateT = now;
    orcaLastRatePkts = orcaPktTotal;
    orcaDwellStart = now;
    orcaClearGraphState();
}

static void orcaEngineTick(uint32_t now) {
    uint32_t sum, mx, cnt, total, last;
    bool locked;
    uint32_t seq;
    portENTER_CRITICAL(&orcaMux);
    sum = orcaAccSum;
    mx = orcaAccMax;
    cnt = orcaAccCnt;
    orcaAccSum = 0;
    orcaAccMax = 0;
    orcaAccCnt = 0;
    total = orcaPktTotal;
    last = orcaLastPktMs;
    locked = orcaLocked;
    seq = orcaLockSeq;
    portEXIT_CRITICAL(&orcaMux);

    if (seq != orcaSeenSeq) {
        orcaSeenSeq = seq;
        orcaResetCalib(now);
        orcaLockedAt = now;
        orcaLastRateT = now;
        orcaLastRatePkts = total;
        orcaRate = 0;
        orcaLowSince = 0;
        orcaClearGraphState();
    }

    // Paket hizi (1 sn pencere)
    if ((now - orcaLastRateT) >= 1000) {
        orcaRate = (int)(total - orcaLastRatePkts);
        orcaLastRatePkts = total;
        orcaLastRateT = now;
    }

    // Otomatik kanal atlama
    if (locked) {
        if ((int32_t)(now - last) > 1200) {
            orcaHop(now);
            return;
        }
        if ((now - orcaLockedAt) > 1100) {
            if (orcaRate < 5) {
                if (!orcaLowSince) orcaLowSince = now;
                else if ((now - orcaLowSince) > 3000) {
                    orcaHop(now);
                    return;
                }
            } else {
                orcaLowSince = 0;
            }
        }
    } else if ((now - orcaDwellStart) > 2500) {
        orcaHop(now);
        return;
    }

    int h = 0;
    if (locked) {
        if (cnt) {
            float v = ((float)mx + (float)sum / (float)cnt) * 0.5f;
            if (!orcaVInit) {
                orcaVsm = v;
                orcaVInit = true;
            } else {
                orcaVsm += (v - orcaVsm) * 0.35f;
            }
        }

        if (orcaCalibrating) {
            if (cnt) {
                orcaCalibTicks++;
                if (orcaCalibTicks > 3 && orcaVsm < orcaCalibMin) orcaCalibMin = orcaVsm;
            }
            uint32_t el = now - orcaCalibStart;
            if (el >= 900 && orcaCalibMin < FLT_MAX && orcaCalibTicks >= 6) {
                orcaNoise = orcaCalibMin;
                orcaCalibrating = false;
            } else if (el >= 2500) {
                orcaNoise = (orcaCalibMin < FLT_MAX) ? orcaCalibMin : (orcaVInit ? orcaVsm : 1000.0f);
                orcaCalibrating = false;
            }
            orcaScore = 0;
            orcaShown = 0.0f;
        } else {
            static const float kDzMult[3] = {1.85f, 1.60f, 1.35f};
            static const float kDzAdd[3] = {280.0f, 210.0f, 135.0f};
            static const float kGainSc[3] = {0.80f, 0.95f, 1.15f};
            const uint8_t si = (orcaSens <= 2) ? orcaSens : 1;

            float dz = orcaNoise * kDzMult[si] + kDzAdd[si];
            if (cnt) {
                if (orcaVsm < orcaNoise) orcaNoise += (orcaVsm - orcaNoise) * 0.125f;
                else if (orcaVsm < dz) orcaNoise += (orcaVsm - orcaNoise) / 256.0f;
                else if (orcaMotionSince && (now - orcaMotionSince) > 6000 && orcaShown < 300.0f)
                    orcaNoise += (orcaVsm - orcaNoise) / 48.0f;
            }
            orcaDeadzone = orcaNoise * kDzMult[si] + kDzAdd[si];
            orcaGain = (1000.0f / (orcaNoise * 4.0f + 900.0f)) * kGainSc[si];
            float s = orcaVsm - orcaDeadzone;
            float sc = (s > 0.0f) ? s * orcaGain : 0.0f;
            if (sc > 999.0f) sc = 999.0f;
            if (sc > orcaShown) orcaShown += (sc - orcaShown) * 0.6f;
            else orcaShown *= 0.82f;
            if (orcaShown < 4.0f) orcaShown = 0.0f;
            orcaScore = (int)orcaShown;
            if (orcaScore > 0) {
                if (!orcaMotionSince) orcaMotionSince = now;
            } else {
                orcaMotionSince = 0;
            }
            if (orcaScore > 0) {
                float sq = sqrtf((float)(orcaScore > 700 ? 700 : orcaScore) / 700.0f);
                h = (int)(ORCA_HMAX * sq);
                if (h < 2) h = 2;
                if (h > ORCA_HMAX) h = ORCA_HMAX;
            }
        }
    } else {
        orcaScore = 0;
        orcaShown = 0.0f;
    }

    int prevLastH = orcaColH[ORCA_COLS - 1];
    int prevLastPk = orcaPeakH[ORCA_COLS - 1];
    uint8_t prevLastHold = orcaPeakHold[ORCA_COLS - 1];

    memmove(&orcaColH[0], &orcaColH[1], ORCA_COLS - 1);
    memmove(&orcaPeakH[0], &orcaPeakH[1], ORCA_COLS - 1);
    memmove(&orcaPeakHold[0], &orcaPeakHold[1], ORCA_COLS - 1);

    // Eski sutunlarin Peak-Hold tepe izini yumusakca asagi suzdur
    for (int i = 0; i < ORCA_COLS - 1; i++) {
        if (orcaPeakH[i] > orcaColH[i]) {
            if (orcaPeakHold[i] > 0) {
                orcaPeakHold[i]--;
            } else {
                int dec = (orcaPeakH[i] - orcaColH[i] > 18) ? 2 : 1;
                int np = (int)orcaPeakH[i] - dec;
                if (np <= (int)orcaColH[i] || np < 3) np = orcaColH[i];
                orcaPeakH[i] = (int8_t)np;
            }
        } else {
            orcaPeakH[i] = orcaColH[i];
        }
    }

    // Yeni sutun zarf yumusatmasi + kesintisiz Peak-Hold konturu
    int smoothH = 0;
    if (h == 0) {
        smoothH = (prevLastH >= 5) ? (prevLastH / 3) : 0;
    } else {
        smoothH = (prevLastH + h * 2 + 1) / 3;
        if (smoothH < 2) smoothH = 2;
        if (smoothH > ORCA_HMAX) smoothH = ORCA_HMAX;
    }
    orcaColH[ORCA_COLS - 1] = (int8_t)smoothH;

    if (smoothH >= prevLastPk) {
        orcaPeakH[ORCA_COLS - 1] = (int8_t)smoothH;
        orcaPeakHold[ORCA_COLS - 1] = 5;
    } else {
        int np = prevLastPk;
        uint8_t nh = prevLastHold;
        if (nh > 0) {
            nh--;
        } else {
            int dec = (np - smoothH > 18) ? 2 : 1;
            np -= dec;
            if (np < smoothH || np < 3) np = smoothH;
        }
        orcaPeakH[ORCA_COLS - 1] = (int8_t)np;
        orcaPeakHold[ORCA_COLS - 1] = nh;
    }

    if (orcaMode == 0) {
        orcaRedrawColumns();
        orcaDrawHudCorners(orcaPri);
    }

    // Canli RX nabiz noktasi
    bool rxNow = (total != orcaPulseLastPkts);
    orcaPulseLastPkts = total;
    if (rxNow != orcaPulseLit) {
        orcaPulseLit = rxNow;
        orcaDrawRxPulse(orcaPulseLit);
    }

    // SENTRY modu: yuksek hareket (SURGE >= 300) olunca cooldown korumasiyla SD/LittleFS logla
    if (orcaMode == 2 && locked && !orcaCalibrating && orcaScore >= 300) {
        if (!orcaSentryLastLogMs || (now - orcaSentryLastLogMs) >= ORCA_SENTRY_COOLDOWN_MS) {
            orcaSentryLastLogMs = now;
            orcaSentryAlertUntil = now + 1200;
            orcaSentryLogEvent(now, orcaChList[orcaChIdx], orcaScore);
        }
    }
}

static void orcaApplyFullUi() {
    tft.fillScreen(TFT_BLACK);
    orcaTopCh = -1;
    orcaTopRate = -1;
    orcaTopMode = -1;
    orcaTopSens = -1;
    orcaBotState = -1;
    orcaBotScore = -1;
    orcaBotMode = -1;
    orcaInvalidateColumns();
    orcaRadarReset();
    orcaTopBar(true);
}

static void orcaKeepAwake(bool &woke) {
    if (isSleeping || isScreenOff) {
        sleepModeOff();
        isSleeping = false;
        isScreenOff = false;
        woke = true;
    }
    previousMillis = millis();
}
static void orcaResetAll() {
    portENTER_CRITICAL(&orcaMux);
    orcaLocked = false;
    orcaLockSeq = 0;
    memset(orcaCand, 0, sizeof(orcaCand));
    memset(orcaLockedMac, 0, sizeof(orcaLockedMac));
    memset(orcaRef, 0, sizeof(orcaRef));
    orcaAccSum = 0;
    orcaAccMax = 0;
    orcaAccCnt = 0;
    orcaPktTotal = 0;
    orcaLastPktMs = 0;
    portEXIT_CRITICAL(&orcaMux);

    orcaRunning = false;
    orcaSeenSeq = 0;
    orcaChIdx = 0;
    orcaTxIf = WIFI_IF_STA;
    orcaMode = 0;
    orcaForceRedraw = false;
    orcaNoise = 1000.0f;
    orcaVsm = 0.0f;
    orcaVInit = false;
    orcaShown = 0.0f;
    orcaScore = 0;
    orcaRate = 0;
    orcaDeadzone = 0.0f;
    orcaGain = 0.0f;
    orcaLastRatePkts = 0;
    orcaMotionSince = 0;
    orcaLowSince = 0;
    if (orcaSens > 2) orcaSens = 1;
    orcaToastUntil = 0;
    orcaToastState = 0;
    orcaSentryLoaded = false;
    orcaSentryDirty = true;
    orcaSentryLastLogMs = 0;
    orcaSentryAlertUntil = 0;
    orcaSentryPrevAlert = false;
    orcaSentryPrevBarW = -1;
    orcaSentryAnimStep = 0;
    orcaPulseLastPkts = 0;
    orcaPulseLit = false;
    memset(orcaColH, 0, sizeof(orcaColH));
    memset(orcaPeakH, 0, sizeof(orcaPeakH));
    memset(orcaPeakHold, 0, sizeof(orcaPeakHold));
    orcaInvalidateColumns();
    orcaUartTgtMs = 0;
    orcaSensorSeenMs = 0;
    orcaNowMs = 0;
    orcaLdIdx = 0;
    orcaTrailN = 0;
    orcaPrevTgtValid = false;
}

// ---------------------------------------------------------------- Ana giris

inline void runOrcaSonar(uint16_t priColor = 0x05FF) {
    orcaPri = priColor;
    orcaResetAll();
    orcaClearFlags();
    pinMode(ORCA_BTN_EXIT, INPUT_PULLUP);
    pinMode(ORCA_BTN_MODE, INPUT_PULLUP);
    orcaWaitRelease(ORCA_BTN_EXIT);
    orcaWaitRelease(ORCA_BTN_MODE);
    previousMillis = millis();

    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.setTextSize(2);
    tft.setTextColor(orcaPri, TFT_BLACK);
    tft.drawString("ORCA SONAR", 4, 60);
    tft.setTextSize(1);
    tft.drawString("SCANNING WI-FI CHANNELS...", 4, 92);

    orcaScanChannels();
    tft.fillScreen(TFT_BLACK);

    if (!orcaStartRadio(orcaChList[0])) {
        tft.setTextSize(2);
        tft.setTextColor(0xF800, TFT_BLACK);
        tft.drawString("WIFI INIT FAILED", 4, 70);
        delay(1500);
        orcaStopRadio();
        orcaClearFlags();
        returnToMenu = true;
        tft.fillScreen(TFT_BLACK);
        previousMillis = millis();
        return;
    }

    uint32_t now = millis();
    orcaMode = 0;
    orcaSeenSeq = orcaLockSeq;
    orcaResetCalib(now);
    orcaRate = 0;
    orcaLowSince = 0;
    orcaDwellStart = now;
    orcaLastRateT = now;
    orcaLastRatePkts = orcaPktTotal;
    orcaNoise = 1000.0f;
    memset(orcaColH, 0, sizeof(orcaColH));
    memset(orcaPeakH, 0, sizeof(orcaPeakH));
    memset(orcaPeakHold, 0, sizeof(orcaPeakHold));
    orcaApplyFullUi();

    OrcaBtn exitBtn = {ORCA_BTN_EXIT, false, false, false, now, now};
    OrcaBtn modeBtn = {ORCA_BTN_MODE, false, false, false, now, now};
    uint32_t nextTx = now + 50, nextTick = now + 60, nextRadar = now + 50, nextSentryUi = now + 220;

    while (true) {
        now = millis();

        bool woke = false;
        orcaKeepAwake(woke);
        if (woke) {
            orcaApplyFullUi();
            if (orcaMode == 0) {
                orcaClearGraphArea();
                orcaDrawHudCorners(orcaPri);
            } else if (orcaMode == 2) {
                orcaSentryDrawFrame(now, true);
            }
        }
        orcaClearFlags();

        uint8_t evExit = orcaBtnPoll(exitBtn, now, (orcaMode == 2) ? 800 : 600);
        if (evExit == 1 || (evExit == 2 && orcaMode == 1)) {
            break;
        } else if (evExit == 2 && orcaMode == 0) {
            // GPIO 0 uzun basma (1D): anlik yeniden kalibrasyon
            orcaResetCalib(now);
            orcaClearGraphState();
            orcaRedrawColumns();
            orcaDrawHudCorners(orcaPri);
            orcaToastState = 10;
            orcaToastUntil = now + 600;
            orcaBotState = -1;
        } else if (evExit == 2 && orcaMode == 2) {
            // GPIO 0 uzun basma (SENTRY): /orca_sentry.log temizle
            orcaSentryClearLog();
            orcaSentryAlertUntil = 0;
            orcaToastState = 13;
            orcaToastUntil = now + 950;
            orcaBotState = -1;
            orcaSentryDrawFrame(now, false);
        }

        uint8_t evMode = orcaBtnPoll(modeBtn, now, 520);
        if (evMode == 1 || (evMode == 2 && orcaMode == 1)) {
            // GPIO 14 kisa basma: 1D -> 2D -> SENTRY -> 1D
            orcaMode = (uint8_t)((orcaMode + 1) % 3);
            orcaToastUntil = 0;
            orcaClearGraphArea();
            orcaInvalidateColumns();
            orcaRadarReset();
            orcaBotState = -1;
            if (orcaMode == 1) orcaUartBegin();
            else orcaUartEnd();
            orcaTopBar(true);
            if (orcaMode == 2) {
                if (!orcaSentryLoaded) orcaSentryLoadLog();
                orcaSentryDrawFrame(now, true);
                nextSentryUi = now + 220;
            }
        } else if (evMode == 2 && (orcaMode == 0 || orcaMode == 2)) {
            // GPIO 14 uzun basma (1D & SENTRY): MED -> LOW -> HI -> MED
            if (orcaSens == 1) orcaSens = 0;
            else if (orcaSens == 0) orcaSens = 2;
            else orcaSens = 1;
            orcaShown = 0.0f;
            orcaScore = 0;
            orcaToastState = 7 + (int)orcaSens;
            orcaToastUntil = now + 950;
            orcaTopSens = -1;
            orcaBotState = -1;
        }

        if ((int32_t)(now - nextTx) >= 0) {
            orcaSendProbe(orcaChList[orcaChIdx]);
            nextTx += 50;
            if ((int32_t)(now - nextTx) > 100) nextTx = now + 50;
        }

        if ((int32_t)(now - nextTick) >= 0) {
            orcaEngineTick(now);
            nextTick += 60;
            if ((int32_t)(now - nextTick) > 120) nextTick = now + 60;
        }

        if (orcaMode == 1 && (int32_t)(now - nextRadar) >= 0) {
            orcaRadarFrame();
            nextRadar += 50;
            if ((int32_t)(now - nextRadar) > 100) nextRadar = now + 50;
        }

        if (orcaMode == 2 && (int32_t)(now - nextSentryUi) >= 0) {
            orcaSentryAnimStep++;
            orcaSentryDrawFrame(now, false);
            nextSentryUi += 220;
            if ((int32_t)(now - nextSentryUi) > 440) nextSentryUi = now + 220;
        }

        orcaTopBar(false);
        if (orcaMode == 0) {
            int st;
            if (orcaToastUntil && (int32_t)(orcaToastUntil - now) > 0) {
                st = orcaToastState;
            } else {
                orcaToastUntil = 0;
                if (orcaCalibrating || !orcaLocked) st = 0;
                else if (orcaScore == 0) st = 1;
                else if (orcaScore < 300) st = 2;
                else st = 3;
            }
            orcaBottomBar(st, orcaCalibrating ? 0 : orcaScore);
        } else if (orcaMode == 1) {
            orcaBottomBar(orcaRadState, orcaRadScore);
        } else {
            int st;
            if (orcaToastUntil && (int32_t)(orcaToastUntil - now) > 0) {
                st = orcaToastState;
            } else {
                orcaToastUntil = 0;
                if (orcaCalibrating || !orcaLocked) st = 0;
                else if (orcaSentryAlertUntil && (int32_t)(orcaSentryAlertUntil - now) > 0) st = 12;
                else st = 11;
            }
            orcaBottomBar(st, orcaCalibrating ? 0 : orcaScore);
        }

        delay(1);
    }

    // Temiz cikis
    orcaStopRadio();
    orcaWaitRelease(ORCA_BTN_EXIT);
    orcaWaitRelease(ORCA_BTN_MODE);
    if (isSleeping || isScreenOff) sleepModeOff();
    isSleeping = false;
    isScreenOff = false;
    orcaClearFlags();
    returnToMenu = true;
    tft.setTextDatum(TL_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.fillScreen(TFT_BLACK);
    previousMillis = millis();
}

#endif // ORCA_SONAR_H
