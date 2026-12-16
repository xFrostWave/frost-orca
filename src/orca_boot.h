#ifndef ORCA_BOOT_H
#define ORCA_BOOT_H

#include <Arduino.h>

// Önden Görünüm Frost Orca (56x44) - Ana Beyaz Gövde ve Yüzgeçler
const uint8_t orca_front_body[] PROGMEM = {
    0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, // 0  Sırt yüzgeci ucu
    0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, // 1
    0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x00, // 2
    0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x00, // 3
    0x00, 0x00, 0x00, 0x7e, 0x00, 0x00, 0x00, // 4
    0x00, 0x00, 0x00, 0x7e, 0x00, 0x00, 0x00, // 5
    0x00, 0x00, 0x00, 0x7e, 0x00, 0x00, 0x00, // 6
    0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, // 7
    0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, // 8
    0x00, 0x00, 0x01, 0xff, 0x80, 0x00, 0x00, // 9
    0x00, 0x00, 0x01, 0xff, 0x80, 0x00, 0x00, // 10
    0x00, 0x00, 0x03, 0xff, 0xc0, 0x00, 0x00, // 11 Sırt yüzgeci tabanı
    0x00, 0x00, 0x0f, 0xff, 0xf0, 0x00, 0x00, // 12 Kafa kubbesi başlangıcı
    0x00, 0x00, 0x3f, 0xff, 0xfc, 0x00, 0x00, // 13
    0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, // 14
    0x00, 0x01, 0xff, 0xff, 0xff, 0x80, 0x00, // 15
    0x00, 0x03, 0xff, 0xff, 0xff, 0xc0, 0x00, // 16
    0x00, 0x07, 0xff, 0xff, 0xff, 0xe0, 0x00, // 17
    0x00, 0x07, 0xff, 0xff, 0xff, 0xe0, 0x00, // 18
    0x00, 0x0f, 0xff, 0xff, 0xff, 0xf0, 0x00, // 19
    0x00, 0x0f, 0xff, 0xff, 0xff, 0xf0, 0x00, // 20 Göz hizası
    0x00, 0x1f, 0xff, 0xff, 0xff, 0xf8, 0x00, // 21
    0x00, 0x1f, 0xff, 0xff, 0xff, 0xf8, 0x00, // 22
    0x00, 0x3f, 0xff, 0xff, 0xff, 0xfc, 0x00, // 23
    0x00, 0x7f, 0xff, 0xff, 0xff, 0xfe, 0x00, // 24 Yan yüzgeç çıkışı
    0x01, 0xff, 0xff, 0xff, 0xff, 0xff, 0x80, // 25
    0x07, 0xff, 0xff, 0xff, 0xff, 0xff, 0xe0, // 26
    0x1f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xf8, // 27
    0x3f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfc, // 28 Yan yüzgeçler tam açıklık
    0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfe, // 29
    0x7f, 0xfc, 0xff, 0xff, 0xff, 0x3f, 0xfe, // 30 Yüzgeç-gövde ayrımı
    0x3f, 0xf0, 0x7f, 0xff, 0xfe, 0x0f, 0xfc, // 31
    0x1f, 0xc0, 0x7f, 0xff, 0xfe, 0x03, 0xf8, // 32
    0x07, 0x00, 0x3f, 0xff, 0xfc, 0x00, 0xe0, // 33 Yüzgeç uçları
    0x00, 0x00, 0x3f, 0xff, 0xfc, 0x00, 0x00, // 34 Alt gövde
    0x00, 0x00, 0x1f, 0xff, 0xf8, 0x00, 0x00, // 35
    0x00, 0x00, 0x0f, 0xff, 0xf0, 0x00, 0x00, // 36
    0x00, 0x00, 0x07, 0xff, 0xe0, 0x00, 0x00, // 37
    0x00, 0x00, 0x03, 0xff, 0xc0, 0x00, 0x00, // 38
    0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, // 39 Alt çene ucu
    0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x00, // 40
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 41
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 42
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // 43
};

// Önden Görünüm Frost Orca (56x44) - Buz Grisi Gölge ve Kontur Katmanı
const uint8_t orca_front_shade[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 0
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 1
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 2
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 3
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 4
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 5
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 6
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 7
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 8
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 9
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 10
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 11
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 12
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 13
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 14
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 15
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 16
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 17
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 18
    0x00, 0x0c, 0x00, 0x00, 0x00, 0x30, 0x00, // 19 Göz arkası leke konturu
    0x00, 0x0c, 0x00, 0x00, 0x00, 0x30, 0x00, // 20
    0x00, 0x18, 0x00, 0x00, 0x00, 0x18, 0x00, // 21
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 22
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 23
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 24
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 25
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 26
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 27
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 28
    0x60, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, // 29 Yüzgeç alt kenar gölgesi
    0x7f, 0xf0, 0x07, 0xff, 0xe0, 0x0f, 0xfe, // 30 Alt çene + yüzgeç gölgesi
    0x3f, 0xf0, 0x1f, 0xff, 0xf8, 0x0f, 0xfc, // 31
    0x1f, 0xc0, 0x3f, 0xff, 0xfc, 0x03, 0xf8, // 32
    0x07, 0x00, 0x3f, 0xff, 0xfc, 0x00, 0xe0, // 33
    0x00, 0x00, 0x3f, 0xff, 0xfc, 0x00, 0x00, // 34 Alt karın gölgesi
    0x00, 0x00, 0x1f, 0xff, 0xf8, 0x00, 0x00, // 35
    0x00, 0x00, 0x0f, 0xff, 0xf0, 0x00, 0x00, // 36
    0x00, 0x00, 0x07, 0xff, 0xe0, 0x00, 0x00, // 37
    0x00, 0x00, 0x03, 0xff, 0xc0, 0x00, 0x00, // 38
    0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, // 39
    0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x00, // 40
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 41
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // 42
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00  // 43
};

inline void drawScaledFrontOrca(int16_t cx, int16_t cy, float scale, uint8_t frame, int16_t clipMaxY) {
    const int16_t srcW = 56;
    const int16_t srcH = 44;
    int16_t dstW = (int16_t)(srcW * scale);
    int16_t dstH = (int16_t)(srcH * scale);
    if (dstW < 8) dstW = 8;
    if (dstH < 6) dstH = 6;

    int16_t startX = cx - (dstW / 2);
    int16_t startY = cy - (dstH / 2);

    // Yan yüzgeçlerin doğal süzülme/çırpma hareketi
    int8_t finPhase = (frame / 4) % 4;
    int8_t finShift = (finPhase == 1) ? -1 : ((finPhase == 3) ? 1 : 0);

    for (int16_t dy = 0; dy < dstH; dy++) {
        int16_t drawY = startY + dy;
        if (drawY < 24 || drawY > clipMaxY) continue;

        int16_t sy = (dy * srcH) / dstH;
        int16_t dx = 0;
        while (dx < dstW) {
            int16_t sx = (dx * srcW) / dstW;
            int16_t sampleY = sy;
            if ((sx < 14 || sx > 41) && sy >= 24 && sy <= 34) {
                sampleY = sy + finShift;
                if (sampleY < 0) sampleY = 0;
                if (sampleY >= srcH) sampleY = srcH - 1;
            }

            uint8_t bBody = pgm_read_byte(&orca_front_body[sampleY * 7 + (sx >> 3)]);
            bool isBody = (bBody & (0x80 >> (sx & 7))) != 0;

            uint8_t bShade = pgm_read_byte(&orca_front_shade[sampleY * 7 + (sx >> 3)]);
            bool isShade = (bShade & (0x80 >> (sx & 7))) != 0;

            uint16_t color = TFT_BLACK;
            if (isBody) {
                color = isShade ? 0xAD55 : TFT_WHITE; // Buz grisi gölge + kar beyazı gövde
            }

            int16_t runStart = dx;
            dx++;
            while (dx < dstW) {
                int16_t nsx = (dx * srcW) / dstW;
                int16_t nSampleY = sy;
                if ((nsx < 14 || nsx > 41) && sy >= 24 && sy <= 34) {
                    nSampleY = sy + finShift;
                    if (nSampleY < 0) nSampleY = 0;
                    if (nSampleY >= srcH) nSampleY = srcH - 1;
                }
                uint8_t nbBody = pgm_read_byte(&orca_front_body[nSampleY * 7 + (nsx >> 3)]);
                bool nIsBody = (nbBody & (0x80 >> (nsx & 7))) != 0;
                uint8_t nbShade = pgm_read_byte(&orca_front_shade[nSampleY * 7 + (nsx >> 3)]);
                bool nIsShade = (nbShade & (0x80 >> (nsx & 7))) != 0;

                uint16_t nColor = TFT_BLACK;
                if (nIsBody) nColor = nIsShade ? 0xAD55 : TFT_WHITE;
                if (nColor != color) break;
                dx++;
            }

            if (color != TFT_BLACK) { tft.fillRect(startX + runStart, drawY, dx - runStart, 1, color); }
        }
    }

    // İki yandaki koyu gözler + göz kırpma
    int16_t eyeY = startY + (int16_t)(20 * scale);
    if (eyeY >= 25 && eyeY <= clipMaxY - 2) {
        int16_t eyeW = (scale > 0.85f) ? 3 : ((scale > 0.50f) ? 2 : 1);
        int16_t eyeH = (scale > 0.75f) ? 2 : 1;
        int16_t eyeOffX = (int16_t)(12 * scale);

        if ((frame >= 28 && frame <= 31) || (frame >= 58 && frame <= 61)) {
            tft.fillRect(cx - eyeOffX, eyeY, eyeW + 1, 1, 0x7BEF);
            tft.fillRect(cx + eyeOffX - eyeW, eyeY, eyeW + 1, 1, 0x7BEF);
        } else {
            tft.fillRect(cx - eyeOffX, eyeY, eyeW, eyeH, TFT_BLACK);
            tft.fillRect(cx + eyeOffX - eyeW, eyeY, eyeW, eyeH, TFT_BLACK);
        }
    }

    // Kavisli ağız çizgisi
    int16_t mouthY = startY + (int16_t)(27 * scale);
    if (scale > 0.45f && mouthY >= 26 && mouthY <= clipMaxY - 1) {
        int16_t halfMouth = (int16_t)(7 * scale);
        tft.fillRect(cx - halfMouth, mouthY, halfMouth * 2, 1, 0x4208);
        if (scale > 0.80f) {
            tft.fillRect(cx - halfMouth - 1, mouthY - 1, 2, 1, 0x4208);
            tft.fillRect(cx + halfMouth - 1, mouthY - 1, 2, 1, 0x4208);
        }
    }
}

inline void playOrcaBootAnimation(uint16_t priColor, const char *brandTitle = "FROST // ORCA") {
    tft.fillScreen(TFT_BLACK);

    // 1. Üst Sol Sistem Yazısı
    tft.setTextSize(1);
    tft.setTextColor(0xCE79, TFT_BLACK);
    tft.setCursor(10, 8);
    tft.print("SYS.BOOT > INIT_HW...");

    // 2. Alt Başlık (Başlangıçta koyu gri)
    tft.setTextSize(2);
    int16_t titleW = strlen(brandTitle) * 12;
    int16_t titleX = (320 - titleW) / 2;
    const int16_t titleY = 120;
    tft.setTextColor(0x2945, TFT_BLACK);
    tft.setCursor(titleX, titleY);
    tft.print(brandTitle);

    // 3. Alt Yükleme Çubuğu ve Sağ Ucundaki 'x' İşareti
    const int16_t barX = 24, barY = 146, barW = 256, barH = 10;
    tft.drawRect(barX, barY, barW, barH, priColor);
    tft.setTextSize(1);
    tft.setTextColor(priColor, TFT_BLACK);
    tft.setCursor(barX + barW + 6, barY + 1);
    tft.print("x");

    const uint8_t totalFrames = 84;
    const int8_t bobTable[12] = {0, -1, -2, -2, -1, 0, 1, 2, 2, 1, 0, 0};
    uint8_t titleStage = 0;

    for (uint8_t f = 0; f <= totalFrames; f++) {
        uint8_t pct = (f * 100) / totalFrames;

        // Dinamik sistem durumu aşamaları
        if (f == 22) {
            tft.fillRect(10, 8, 225, 10, TFT_BLACK);
            tft.setTextSize(1);
            tft.setTextColor(0xCE79, TFT_BLACK);
            tft.setCursor(10, 8);
            tft.print("SYS.BOOT > LOAD_MODULES...");
        } else if (f == 48) {
            tft.fillRect(10, 8, 225, 10, TFT_BLACK);
            tft.setTextSize(1);
            tft.setTextColor(0xCE79, TFT_BLACK);
            tft.setCursor(10, 8);
            tft.print("SYS.BOOT > CORE_ONLINE...");
        } else if (f == 72) {
            tft.fillRect(10, 8, 225, 10, TFT_BLACK);
            tft.setTextSize(1);
            tft.setTextColor(priColor, TFT_BLACK);
            tft.setCursor(10, 8);
            tft.print("SYS.BOOT > SYSTEM_READY");
        }

        // Sağ üst yüzde sayacı (0% -> 100%)
        tft.fillRect(254, 6, 58, 16, TFT_BLACK);
        tft.setTextSize(2);
        tft.setTextColor(priColor, TFT_BLACK);
        int16_t pctX = (pct < 10) ? 286 : ((pct < 100) ? 274 : 262);
        tft.setCursor(pctX, 6);
        tft.print(pct);
        tft.print("%");

        // Merkez Orca sahnesini temizle
        tft.fillRect(65, 24, 190, 92, TFT_BLACK);

        float progress = (float)f / (float)totalFrames;
        float scale = 0.25f;
        int16_t cy = 68 + bobTable[f % 12];
        int16_t cx = 160 + ((f % 16 < 8) ? -1 : 1);

        if (progress < 0.80f) {
            // Uzaktan yumuşakça ekrana yaklaşma
            float p = progress / 0.80f;
            float smooth = p * p * (3.0f - 2.0f * p);
            scale = 0.25f + (1.30f * smooth);
        } else {
            // Yakın planda yüzgeç çırpıp aşağı dalış yaparak çıkış
            float dive = (progress - 0.80f) / 0.20f;
            scale = 1.55f + (0.20f * dive);
            cy = 68 + (int16_t)(48 * dive * dive);
        }

        if (cy - (int16_t)(22 * scale) < 114) { drawScaledFrontOrca(cx, cy, scale, f, 114); }

        // Mikro su kabarcıkları
        int16_t b1Y = 86 - ((f * 2) % 44);
        int16_t b2Y = 92 - (((f + 9) * 2) % 48);
        if (b1Y > 28) tft.fillRect(114, b1Y, 2, 2, 0xBDF7);
        if (b2Y > 28) tft.fillRect(204, b2Y, 2, 2, priColor);

        // Başlığı yükleme yüzdesine göre kademeli aydınlat
        if (titleStage == 0 && pct >= 40) {
            tft.setTextSize(2);
            tft.setTextColor(0x8410, TFT_BLACK);
            tft.setCursor(titleX, titleY);
            tft.print(brandTitle);
            titleStage = 1;
        } else if (titleStage == 1 && pct >= 75) {
            tft.setTextSize(2);
            tft.setTextColor(TFT_WHITE, TFT_BLACK);
            tft.setCursor(titleX, titleY);
            tft.print(brandTitle);
            titleStage = 2;
        }

        // Alt ilerleme çubuğunu doldur
        int16_t fillW = ((barW - 4) * f) / totalFrames;
        if (fillW > 0) { tft.fillRect(barX + 2, barY + 2, fillW, barH - 4, priColor); }

        delay(42);
    }

    delay(320);
    tft.fillScreen(TFT_BLACK);
}
// ============================================================================
// CHIBI FROST ORCA MASKOTU (36x32 Birebir Piksel Matrisi - 5 Byte/Satır)
// ============================================================================
const uint8_t orca_chibi_body[] PROGMEM = {
    0x00, 0x00, 0xf0, 0x00, 0x00, // 0  Sırt yüzgeci ucu
    0x00, 0x01, 0xf0, 0x00, 0x00, // 1
    0x00, 0x03, 0xf0, 0x00, 0x00, // 2
    0x00, 0x07, 0xf0, 0x00, 0x00, // 3
    0x00, 0x0f, 0xf0, 0x00, 0x00, // 4
    0x00, 0x1f, 0xf0, 0x00, 0x00, // 5
    0x00, 0x7f, 0xf8, 0x00, 0x00, // 6  Sırt yüzgeci tabanı
    0x01, 0xff, 0xfe, 0x00, 0x00, // 7  Kafa kubbesi
    0x03, 0xff, 0xff, 0x00, 0x00, // 8
    0x07, 0xff, 0xff, 0x80, 0x00, // 9
    0x0f, 0xff, 0xff, 0x80, 0x00, // 10
    0x0f, 0xff, 0xff, 0xc0, 0x00, // 11
    0x1f, 0xff, 0xff, 0xc0, 0x18, // 12 Çatallı kuyruk ucu üst (V-çentik)
    0x1f, 0xff, 0xff, 0xc0, 0x3c, // 13
    0x1f, 0xff, 0xff, 0xc3, 0xfc, // 14 Kuyruk yelpazesi birleşimi
    0x1f, 0xff, 0xff, 0xc3, 0xf8, // 15 Göz ve yanak lekesi hizası
    0x1f, 0xff, 0xff, 0xe7, 0xf8, // 16
    0x1f, 0xff, 0xff, 0xff, 0xf8, // 17 Kuyruk gövde bağlantısı
    0x0f, 0xff, 0xff, 0xff, 0xf8, // 18 Yukarı kıvrılan kuyruk kavisi
    0x0f, 0xff, 0xff, 0xff, 0xf0, // 19
    0x07, 0xff, 0xff, 0xff, 0xe0, // 20
    0x03, 0xff, 0xff, 0xff, 0x80, // 21
    0x03, 0xff, 0xff, 0xf0, 0x00, // 22 Alt gövde
    0x07, 0xff, 0xff, 0xe0, 0x00, // 23
    0x0f, 0xff, 0xff, 0xe0, 0x00, // 24
    0x0f, 0xff, 0xff, 0xf0, 0x00, // 25 Sol ve sağ ön yüzgeçler
    0x0f, 0x7f, 0xcf, 0xf0, 0x00, // 26 Yüzgeç - karın ayrımı
    0x0f, 0x3f, 0x87, 0xf0, 0x00, // 27
    0x07, 0x00, 0x03, 0xe0, 0x00, // 28 Yüzgeç uçları
    0x00, 0x00, 0x00, 0x00, 0x00, // 29
    0x00, 0x00, 0x00, 0x00, 0x00, // 30
    0x00, 0x00, 0x00, 0x00, 0x00  // 31
};

const uint8_t orca_chibi_shade[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, // 0
    0x00, 0x00, 0x00, 0x00, 0x00, // 1
    0x00, 0x00, 0x00, 0x00, 0x00, // 2
    0x00, 0x00, 0x00, 0x00, 0x00, // 3
    0x00, 0x00, 0x00, 0x00, 0x00, // 4
    0x00, 0x00, 0x00, 0x00, 0x00, // 5
    0x00, 0x00, 0x00, 0x00, 0x00, // 6
    0x00, 0x00, 0x00, 0x00, 0x00, // 7
    0x00, 0x00, 0x00, 0x00, 0x00, // 8
    0x00, 0x00, 0x00, 0x00, 0x00, // 9
    0x00, 0x00, 0x00, 0x00, 0x00, // 10
    0x00, 0x00, 0x00, 0x00, 0x00, // 11
    0x00, 0x00, 0x00, 0x00, 0x00, // 12
    0x00, 0x00, 0x00, 0x00, 0x00, // 13
    0x00, 0x03, 0x00, 0x00, 0x00, // 14 Göz sağındaki oval gri benek
    0x00, 0x07, 0x80, 0x00, 0x00, // 15
    0x00, 0x03, 0x00, 0x00, 0x00, // 16
    0x00, 0x00, 0x00, 0x00, 0x00, // 17
    0x00, 0x00, 0x00, 0x00, 0x00, // 18
    0x00, 0x00, 0x00, 0x00, 0x00, // 19
    0x00, 0x7f, 0x00, 0x00, 0x00, // 20 Yuvarlak gri karın lekesi üst
    0x00, 0xff, 0x80, 0x00, 0x00, // 21
    0x01, 0xff, 0xc0, 0x00, 0x00, // 22
    0x01, 0xff, 0xc0, 0x00, 0x00, // 23
    0x01, 0xff, 0xc0, 0x00, 0x00, // 24
    0x00, 0xff, 0x80, 0x00, 0x00, // 25
    0x00, 0x7f, 0x00, 0x00, 0x00, // 26 Yuvarlak gri karın lekesi alt
    0x00, 0x3e, 0x00, 0x00, 0x00, // 27
    0x00, 0x00, 0x00, 0x00, 0x00, // 28
    0x00, 0x00, 0x00, 0x00, 0x00, // 29
    0x00, 0x00, 0x00, 0x00, 0x00, // 30
    0x00, 0x00, 0x00, 0x00, 0x00  // 31
};

// 3x3 Piksellik Sıfır Titreşimli Fark Izgarası (106x46 Hücre = 318x138 px)
#define ORCA_GRID_W 106
#define ORCA_GRID_H 46

// Both savers use the same pair. The idle owner is selected in checkPowerSaveTime().
namespace orcaGrid {
extern uint8_t curGrid[ORCA_GRID_H][ORCA_GRID_W];
extern uint8_t prevGrid[ORCA_GRID_H][ORCA_GRID_W];
}

inline void setGridCell(uint8_t grid[ORCA_GRID_H][ORCA_GRID_W], int16_t gx, int16_t gy, uint8_t val) {
    if (gx >= 0 && gx < ORCA_GRID_W && gy >= 0 && gy < ORCA_GRID_H) { grid[gy][gx] = val; }
}

inline void stampSnowflakeToGrid(
    uint8_t grid[ORCA_GRID_H][ORCA_GRID_W], int16_t gx, int16_t gy, uint8_t style, uint8_t colCode
) {
    setGridCell(grid, gx, gy, colCode);
    if (style == 0) {
        setGridCell(grid, gx - 1, gy, colCode);
        setGridCell(grid, gx + 1, gy, colCode);
        setGridCell(grid, gx, gy - 1, colCode);
        setGridCell(grid, gx, gy + 1, colCode);
    } else if (style == 1) {
        setGridCell(grid, gx + 1, gy, colCode);
        setGridCell(grid, gx, gy + 1, colCode);
    }
}

// Orca'yı RAM ızgarasına yazar (cellScale: 3 = tam boy, 2 = orta, 1 = uzak/dalış)
inline void stampChibiToGrid(
    uint8_t grid[ORCA_GRID_H][ORCA_GRID_W], int16_t gx0, int16_t gy0, int8_t cellScale, bool flipX,
    uint8_t frame
) {
    int8_t tailWave = ((frame % 12) < 6) ? 0 : -1;
    bool isBlinking = (frame % 48 >= 45);
    bool altSparkle = (frame % 18 >= 14);

    for (int16_t row = 0; row < 29; row++) {
        for (int16_t col = 0; col < 36; col++) {
            int16_t srcCol = flipX ? (35 - col) : col;
            int16_t sampleRow = row;

            if (srcCol >= 26 && row >= 12 && row <= 19) {
                sampleRow = row + tailWave;
                if (sampleRow < 0) sampleRow = 0;
                if (sampleRow >= 29) sampleRow = 28;
            }

            uint8_t bBody = pgm_read_byte(&orca_chibi_body[sampleRow * 5 + (srcCol >> 3)]);
            if (!(bBody & (0x80 >> (srcCol & 7)))) continue;

            uint8_t bShade = pgm_read_byte(&orca_chibi_shade[sampleRow * 5 + (srcCol >> 3)]);
            bool isShade = (bShade & (0x80 >> (srcCol & 7))) != 0;
            uint8_t code = isShade ? 2 : 1; // 1: Beyaz, 2: Buz Grisi

            for (int8_t dy = 0; dy < cellScale; dy++) {
                for (int8_t dx = 0; dx < cellScale; dx++) {
                    setGridCell(grid, gx0 + col * cellScale + dx, gy0 + row * cellScale + dy, code);
                }
            }
        }
    }

    // Büyük Sevimli Göz ve Parlayan Çift Piksel Işıltısı
    int16_t eyeCol = flipX ? (36 - 10) : 7;
    if (isBlinking) {
        for (int16_t ec = 0; ec < 3 * cellScale; ec++) {
            for (int8_t dy = 0; dy < cellScale; dy++) {
                setGridCell(grid, gx0 + eyeCol * cellScale + ec, gy0 + (15 * cellScale) + dy, 0);
            }
        }
    } else {
        for (int16_t er = 0; er < 3 * cellScale; er++) {
            for (int16_t ec = 0; ec < 3 * cellScale; ec++) {
                setGridCell(grid, gx0 + eyeCol * cellScale + ec, gy0 + (14 * cellScale) + er, 0);
            }
        }
        if (!altSparkle) {
            for (int8_t dy = 0; dy < cellScale; dy++) {
                for (int8_t dx = 0; dx < cellScale; dx++) {
                    setGridCell(grid, gx0 + eyeCol * cellScale + dx, gy0 + 14 * cellScale + dy, 1);
                    setGridCell(grid, gx0 + (eyeCol + 2) * cellScale + dx, gy0 + 16 * cellScale + dy, 1);
                }
            }
        } else {
            for (int8_t dy = 0; dy < cellScale; dy++) {
                for (int8_t dx = 0; dx < cellScale; dx++) {
                    setGridCell(grid, gx0 + (eyeCol + 1) * cellScale + dx, gy0 + 14 * cellScale + dy, 3);
                }
            }
        }
    }
}

// Yalnızca bir önceki kareye göre değişen hücreleri tek seferde ekrana basar
inline void flushDiffGridColors(
    uint8_t cur[ORCA_GRID_H][ORCA_GRID_W], uint8_t prev[ORCA_GRID_H][ORCA_GRID_W], const uint16_t (&palette)[4]
) {
    for (int16_t gy = 0; gy < ORCA_GRID_H; gy++) {
        int16_t gx = 0;
        while (gx < ORCA_GRID_W) {
            uint8_t c = cur[gy][gx];
            if (c == prev[gy][gx]) {
                gx++;
                continue;
            }
            int16_t runStart = gx;
            gx++;
            while (gx < ORCA_GRID_W && cur[gy][gx] == c && cur[gy][gx] != prev[gy][gx]) { gx++; }
            tft.fillRect(1 + (runStart * 3), 26 + (gy * 3), (gx - runStart) * 3, 3, palette[c]);
        }
    }
    memcpy(prev, cur, ORCA_GRID_H * ORCA_GRID_W);
}

inline void flushDiffGrid(
    uint8_t cur[ORCA_GRID_H][ORCA_GRID_W], uint8_t prev[ORCA_GRID_H][ORCA_GRID_W], uint16_t priColor
) {
    const uint16_t palette[4] = {TFT_BLACK, TFT_WHITE, 0xBDF7, priColor};
    flushDiffGridColors(cur, prev, palette);
}

inline void runOrcaScreensaver_Chibi(uint16_t priColor = 0x05FF) {
    tft.fillScreen(TFT_BLACK);

    using orcaGrid::curGrid;
    using orcaGrid::prevGrid;
    memset(prevGrid, 0, sizeof(prevGrid));

    const int16_t centerGX = 35; // Tam yatay merkez (35 * 3 = 105px)
    const int16_t baseGY = 8;
    int16_t currGX = centerGX;
    int16_t currGY = baseGY;
    uint16_t step = 0;

    const int8_t floatGY[16] = {0, 0, -1, -1, -1, -1, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0};

    // Arka planda süzülen piksel kar kristalleri (ızgara koordinatları)
    int16_t sX[8] = {8, 18, 28, 78, 90, 98, 12, 94};
    int16_t sY[8] = {4, 24, 38, 6, 28, 41, 35, 16};

    while (digitalRead(0) == LOW || digitalRead(14) == LOW) delay(20);

    while (digitalRead(0) == HIGH && digitalRead(14) == HIGH) {
        // 240 karelik (~10 saniye) tam ekran yatay yüzüş döngüsü
        uint16_t cycle = step % 240;
        bool flipX = false;

        if (cycle < 50) {
            // 1. Merkezde sevimli duruş ve hafif süzülme
            currGX = centerGX;
            flipX = false;
        } else if (cycle < 105) {
            // 2. Sağa dön ve ekranın en sağına kadar (gx = 68) yüz
            flipX = true;
            currGX = centerGX + ((cycle - 50) * 33) / 55;
        } else if (cycle < 195) {
            // 3. Sola dön ve tüm ekranı boydan boya geçip en sola (gx = 2) yüz
            flipX = false;
            currGX = 68 - ((cycle - 105) * 66) / 90;
        } else {
            // 4. Tekrar sağa dönüp merkeze (gx = 35) geri süzül
            flipX = true;
            currGX = 2 + ((cycle - 195) * 33) / 45;
        }

        currGY = baseGY + floatGY[step % 16];

        // Yanma önleyici üst HUD yazısı
        if (step % 45 == 0) {
            tft.fillRect(0, 0, 320, 22, TFT_BLACK);
            int16_t hudX = 16 + ((step / 45) % 4) * 34;
            tft.setTextSize(1);
            tft.setTextColor(priColor, TFT_BLACK);
            tft.setCursor(hudX, 7);
            tft.print("FROST // ORCA  [STANDBY]");
        }

        // Yeni kareyi RAM ızgarasında oluştur
        memset(curGrid, 0, sizeof(curGrid));

        for (uint8_t i = 0; i < 8; i++) {
            if (step % 2 == 0 || i % 2 == 1) {
                sY[i]--;
                if (sY[i] < 1) sY[i] = ORCA_GRID_H - 2;
            }
            stampSnowflakeToGrid(curGrid, sX[i], sY[i], i % 3, (i % 2 == 0) ? 3 : 1);
        }

        // Orca kar tanelerinin üstüne çizilir; beyaz gövde asla delinmez veya titreşmez
        stampChibiToGrid(curGrid, currGX, currGY, 1, flipX, (uint8_t)(step & 0xFF));

        // Sadece değişen pikselleri ekrana aktar (Sıfır titreşim)
        flushDiffGrid(curGrid, prevGrid, priColor);

        step++;
        delay(40);
    }

    // Tuşa basıldı: Açılış animasyonundaki gibi dalış yaparak çıkış (~0.38 sn)
    while (digitalRead(0) == LOW || digitalRead(14) == LOW) delay(15);

    int16_t diveGX = currGX;
    int16_t diveGY = currGY;

    for (uint8_t f = 0; f < 9; f++) {
        if (digitalRead(0) == LOW || digitalRead(14) == LOW) break;

        memset(curGrid, 0, sizeof(curGrid));
        diveGY += 3;

        // Dalış sırasında yukarı yükselen camgöbeği su kabarcıkları
        setGridCell(curGrid, diveGX + 16, diveGY - 2 - f, 3);
        setGridCell(curGrid, diveGX + 20, diveGY - 4 - f, 1);

        if (diveGY < ORCA_GRID_H) { stampChibiToGrid(curGrid, diveGX, diveGY, 1, false, f); }

        flushDiffGrid(curGrid, prevGrid, priColor);
        delay(40);
    }

    tft.fillScreen(TFT_BLACK);
    while (digitalRead(0) == LOW || digitalRead(14) == LOW) delay(15);
}

// ============================================================================
// SEÇİCİ FONKSİYON
// ============================================================================
inline void runOrcaScreensaver(uint16_t priColor = 0x05FF) { runOrcaScreensaver_Chibi(priColor); }

#endif
