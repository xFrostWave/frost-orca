#ifndef ORCA_GAMES_H
#define ORCA_GAMES_H

#include "core/powerSave.h"
#include "modules/orca/orca_companion.h"
#include <Arduino.h>
#include <Preferences.h>
#include <globals.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef ORCA_GAME_BTN_EXIT
#define ORCA_GAME_BTN_EXIT 0
#endif
#ifndef ORCA_GAME_BTN_ACT
#define ORCA_GAME_BTN_ACT 14
#endif

#define OG_SCREEN_W 320
#define OG_SCREEN_H 170

#define OG_EXIT_SHOW_MS 500U // GPIO 0 bu sureden uzun tutulursa EXIT cubugu gorunur
#define OG_EXIT_HOLD_MS 2000U // GPIO 0 bu kadar kesintisiz tutulursa oyundan cikilir

// ---------------------------------------------------------------- Yardimci Renk & Giris
static inline uint16_t ogDim(uint16_t c, uint8_t s) {
    uint16_t r = ((c >> 11) & 0x1F) >> s;
    uint16_t g = ((c >> 5) & 0x3F) >> s;
    uint16_t b = (c & 0x1F) >> s;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

static inline void ogClearFlags() {
    EscPress = false;
    SelPress = false;
    PrevPress = false;
    NextPress = false;
}

static inline void ogKeepAwake(bool &woke) {
    if (isSleeping || isScreenOff) {
        sleepModeOff();
        isSleeping = false;
        isScreenOff = false;
        woke = true;
    }
    previousMillis = millis();
}

static inline void ogWaitRelease(uint8_t pin) {
    uint32_t t = millis();
    while (digitalRead(pin) == LOW && (millis() - t) < 1500) {
        previousMillis = millis();
        delay(10);
    }
}

struct OgMenuBtn {
    uint8_t pin;
    bool stable;
    bool raw;
    bool longFired;
    uint32_t t;
    uint32_t downAt;
};

// Menu icin kisa (< holdMs, birakinca = 1) ve uzun (>= holdMs, basili tutarken = 2) algilayici
static inline uint8_t ogMenuBtnPoll(OgMenuBtn &b, uint32_t now, uint32_t holdMs) {
    bool r = (digitalRead(b.pin) == LOW);
    if (r != b.raw) {
        b.raw = r;
        b.t = now;
    }
    if ((now - b.t) > 25 && r != b.stable) {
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

struct OgActBtn {
    uint8_t pin;
    bool stable;
    bool raw;
    uint32_t t;
};

// Oyun ici anlik tepki: basma kenarinda (press-edge) true doner, b.stable basili tutma durumunu tutar
static inline bool ogActBtnEdge(OgActBtn &b, uint32_t now) {
    bool r = (digitalRead(b.pin) == LOW);
    if (r != b.raw) {
        b.raw = r;
        b.t = now;
    }
    if ((now - b.t) > 18 && r != b.stable) {
        b.stable = r;
        if (r) return true;
    }
    return false;
}

// GPIO 0 kesintisiz basili kalma suresi (ms). Birakilinca 0'a doner.
static inline uint32_t ogExitHeld(const OgActBtn &b, bool pressEdge, uint32_t &downAt, uint32_t now) {
    if (pressEdge) downAt = now;
    if (!b.stable) return 0;
    return now - downAt;
}

// ---------------------------------------------------------------- NVS Rekor Kaydi (Preferences)
static inline void ogLoadBestScores(uint32_t &bestDash, uint32_t &bestHunt) {
    Preferences prefs;
    if (prefs.begin("orca_games", false)) {
        bestDash = prefs.getUInt("best_dash", 0);
        bestHunt = prefs.getUInt("best_hunt", 0);
        prefs.end();
    } else {
        bestDash = 0;
        bestHunt = 0;
    }
}

static inline void ogSaveBestScore(const char *key, uint32_t val) {
    Preferences prefs;
    if (prefs.begin("orca_games", false)) {
        prefs.putUInt(key, val);
        prefs.end();
    }
}

// ---------------------------------------------------------------- TFT_eSprite Tamponu (titresimsiz cizim)
struct OgCanvas {
    tft_sprite g;
    bool ok;
    OgCanvas() : g(&tft), ok(false) {
        g.setColorDepth(16);
        if (g.createSprite(OG_SCREEN_W, OG_SCREEN_H) != nullptr) {
            ok = true;
        } else {
            g.setColorDepth(8); // Bellek dar ise 8-bit tampona dus
            ok = (g.createSprite(OG_SCREEN_W, OG_SCREEN_H) != nullptr);
        }
    }
    ~OgCanvas() {
        if (ok) g.deleteSprite();
    }
};

static inline void ogPush(tft_sprite &g) {
#if defined(USE_TFT_ESPI)
    g.nativeSprite()->pushSprite(0, 0);
#else
    g.pushSprite(0, 0);
#endif
}

// ---------------------------------------------------------------- Ortak Cizim Yardimcilari (tft veya sprite)
template <class G> static inline void ogHLine(G &g, int x, int y, int w, uint16_t c) {
    if (w > 0) g.fillRect(x, y, w, 1, c);
}

template <class G> static inline void ogVLine(G &g, int x, int y, int h, uint16_t c) {
    if (h > 0) g.fillRect(x, y, 1, h, c);
}

// Ana menudeki ORCA sekmesi ikonunun silueti (36x29, saga bakan, sirt yuzgeci + V-kuyruk)
static const uint8_t ogOrcaIcon[29 * 5] PROGMEM = {
    0x00, 0x00, 0x0f, 0x00, 0x00, // 0  Sirt yuzgeci ucu
    0x00, 0x00, 0x0f, 0x80, 0x00, // 1
    0x00, 0x00, 0x0f, 0xc0, 0x00, // 2
    0x00, 0x00, 0x0f, 0xe0, 0x00, // 3
    0x00, 0x00, 0x0f, 0xf0, 0x00, // 4
    0x00, 0x00, 0x0f, 0xf8, 0x00, // 5
    0x00, 0x00, 0x1f, 0xfe, 0x00, // 6  Sirt yuzgeci tabani
    0x00, 0x00, 0x7f, 0xff, 0x80, // 7  Govde / kafa kubbesi
    0x00, 0x00, 0xff, 0xff, 0xc0, // 8
    0x00, 0x01, 0xff, 0xff, 0xe0, // 9
    0x00, 0x01, 0xff, 0xff, 0xf0, // 10
    0x00, 0x03, 0xff, 0xff, 0xf0, // 11
    0x18, 0x03, 0xff, 0xff, 0xf8, // 12 Catalli kuyruk ucu + burun
    0x3c, 0x03, 0xff, 0xff, 0xf8, // 13
    0x3f, 0xc3, 0xff, 0xff, 0xf8, // 14 Kuyruk yelpazesi
    0x1f, 0xc3, 0xff, 0xff, 0xf8, // 15 Goz hizasi
    0x1f, 0xe7, 0xff, 0xff, 0xf8, // 16
    0x1f, 0xff, 0xff, 0xff, 0xf8, // 17 Kuyruk govde baglantisi
    0x1f, 0xff, 0xff, 0xff, 0xf0, // 18
    0x0f, 0xff, 0xff, 0xff, 0xf0, // 19
    0x07, 0xff, 0xff, 0xff, 0xe0, // 20
    0x01, 0xff, 0xff, 0xff, 0xc0, // 21
    0x00, 0x0f, 0xff, 0xff, 0xc0, // 22 Alt govde
    0x00, 0x07, 0xff, 0xff, 0xe0, // 23
    0x00, 0x07, 0xff, 0xff, 0xf0, // 24
    0x00, 0x0f, 0xff, 0xff, 0xf0, // 25 On yuzgecler
    0x00, 0x0f, 0xf3, 0xff, 0xe0, // 26 Yuzgec - karin ayrimi
    0x00, 0x0f, 0xe1, 0xfc, 0xf0, // 27
    0x00, 0x07, 0xc0, 0x00, 0xe0  // 28 Yuzgec uclari
};

#define OG_ORCA_W 30
#define OG_ORCA_H 24

static inline bool ogOrcaPix(int dx, int dy) {
    int sx = (dx * 36) / OG_ORCA_W;
    int sy = (dy * 29) / OG_ORCA_H;
    return (pgm_read_byte(&ogOrcaIcon[sy * 5 + (sx >> 3)]) & (0x80 >> (sx & 7))) != 0;
}

// Beyaz govdeli, parlak mavi gozlu Albino Orca (sol-ust x, y). anim: kuyruk cirpma karesi
template <class G> static void ogDrawAlbinoOrcaSide(G &g, int x, int y, uint16_t pri, uint8_t anim) {
    int flap = ((anim >> 1) & 1) ? 1 : -1;
    for (int dy = 0; dy < OG_ORCA_H; dy++) {
        int dx = 0;
        while (dx < OG_ORCA_W) {
            if (!ogOrcaPix(dx, dy)) {
                dx++;
                continue;
            }
            int rs = dx;
            dx++;
            while (dx < OG_ORCA_W && dx != 6 && ogOrcaPix(dx, dy)) dx++;
            int off = (rs < 6) ? flap : 0; // kuyruk kanadi yuzme hareketi
            g.fillRect(x + rs, y + dy + off, dx - rs, 1, TFT_WHITE);
        }
    }
    g.fillRect(x + 21, y + 11, 2, 2, pri); // parlak mavi goz
}

// Buz Kutlesi: 16 piksel genis, su ustunde 12 satir zirve, su altinda 26 satir koku (toplam 38)
template <class G> static void ogDrawIceberg(G &g, int x, int waterY, uint16_t pri) {
    uint16_t dimPri = ogDim(pri, 1);
    for (int r = 0; r < 38; r++) {
        int y = waterY - 12 + r;
        int hw;
        uint16_t col;
        if (r < 12) {
            hw = 1 + (r * 7) / 11;
            col = TFT_WHITE;
        } else {
            int d = r - 12;
            hw = 8 - (d * 5) / 25;
            col = (d < 8) ? pri : dimPri;
        }
        g.fillRect(x + 8 - hw, y, hw * 2, 1, col);
        if (r >= 4 && r < 12 && (r % 3) == 0) g.fillRect(x + 6, y, 4, 1, pri);
    }
}

// Deniz Mayini (13x13, merkez cx, cy)
template <class G> static void ogDrawMine(G &g, int cx, int cy, uint16_t pri, bool blink) {
    g.fillRect(cx - 3, cy - 3, 7, 7, pri);
    g.drawRect(cx - 4, cy - 2, 9, 5, TFT_WHITE);
    g.drawRect(cx - 2, cy - 4, 5, 9, TFT_WHITE);
    ogHLine(g, cx - 6, cy, 13, TFT_WHITE);
    ogVLine(g, cx, cy - 6, 13, TFT_WHITE);
    g.drawPixel(cx - 4, cy - 4, pri);
    g.drawPixel(cx + 4, cy - 4, pri);
    g.drawPixel(cx - 4, cy + 4, pri);
    g.drawPixel(cx + 4, cy + 4, pri);
    g.fillRect(cx - 1, cy - 1, 3, 3, blink ? TFT_WHITE : TFT_BLACK);
}

// Parlak Balik (10x6, sol-ust x, y)
template <class G> static void ogDrawFish(G &g, int x, int y, uint16_t pri, uint16_t bodyCol) {
    static const uint16_t fRows[6] = {
        0x0E00 >> 2, //   ###
        0x3F40 >> 2, //  ###### #
        0x7FC0 >> 2, // #########
        0x7FC0 >> 2, // #########
        0x3F40 >> 2, //  ###### #
        0x0E00 >> 2  //   ###
    };
    for (int r = 0; r < 6; r++) {
        uint16_t bits = fRows[r];
        for (int c = 0; c < 10; c++) {
            if (bits & (0x0200 >> c)) {
                uint16_t col = (c >= 7) ? pri : bodyCol;
                if (r == 2 && c == 2) col = TFT_BLACK; // goz
                g.drawPixel(x + c, y + r, col);
            }
        }
    }
}

template <class G> static void ogDrawHudCorners(G &g, int yTop, int yBot, uint16_t col) {
    ogHLine(g, 2, yTop, 6, col);
    ogVLine(g, 2, yTop, 6, col);
    ogHLine(g, OG_SCREEN_W - 8, yTop, 6, col);
    ogVLine(g, OG_SCREEN_W - 3, yTop, 6, col);
    ogHLine(g, 2, yBot, 6, col);
    ogVLine(g, 2, yBot - 5, 6, col);
    ogHLine(g, OG_SCREEN_W - 8, yBot, 6, col);
    ogVLine(g, OG_SCREEN_W - 3, yBot - 5, 6, col);
}

// Ust kosede ince EXIT dolum cubugu: GPIO 0 > 500 ms basili tutulunca gorunur, 2000 ms'de dolar
template <class G> static void ogDrawExitBar(G &g, uint32_t heldMs, uint16_t pri) {
    if (heldMs < OG_EXIT_SHOW_MS) return;
    uint32_t span = OG_EXIT_HOLD_MS - OG_EXIT_SHOW_MS;
    uint32_t p = heldMs - OG_EXIT_SHOW_MS;
    if (p > span) p = span;
    int w = (int)((p * 86U) / span);
    g.drawRect(4, 0, 90, 4, TFT_WHITE);
    g.fillRect(5, 1, 88, 2, TFT_BLACK);
    if (w > 0) g.fillRect(5, 1, w, 2, pri);
    g.setTextDatum(TL_DATUM);
    g.setTextSize(1);
    g.setTextColor(TFT_WHITE);
    g.drawString("EXIT", 97, 0);
}

#ifdef ORCA_COMPANION_AVAILABLE
static uint32_t ogXPBar(tft_sprite &g, const orcaCompanion::ArcadeReward &r, int x, int y, int w, uint16_t pri) {
    const bool maxed = r.newLevel == orcaCompanion::maxLevel;
    const uint32_t start = orcaCompanion::levelStartXP(r.newLevel);
    const uint32_t end = maxed ? start : orcaCompanion::levelStartXP(r.newLevel + 1);
    const int filled = maxed ? w : int((r.newTotalXP - start) * w / (end - start));
    g.fillRect(x, y, w, 4, ogDim(pri, 2));
    if (filled) g.fillRect(x, y, filled, 4, pri);
    return end;
}

// One snapshot per run. A preview never changes the checkpoint or the best score.
struct OgArcadeHud {
    const orcaCompanion::StateV1 start = orcaCompanion::state();
    orcaCompanion::ArcadeReward xp = orcaCompanion::previewArcadeXP(start, 0, false);
    uint32_t lastScore = 0, noticeAt = 0;
    bool notice = false;

    void draw(tft_sprite &g, uint32_t now, uint32_t score, uint32_t best, uint32_t held, uint16_t pri,
              int huntLevel = 0, int energyWidth = 0) {
        if (lastScore != score) {
            const uint8_t previous = xp.newLevel;
            xp = orcaCompanion::previewArcadeXP(start, score, score > best);
            if (xp.newLevel > previous) {
                notice = true;
                noticeAt = now;
            }
            lastScore = score;
        }
        if (notice && now - noticeAt >= 1500) notice = false;

        // Keep the playfield below y=18 and clear any sonar ring behind the text.
        g.fillRect(0, 0, OG_SCREEN_W, 18, TFT_BLACK);
        g.setTextSize(1);
        g.setTextDatum(TL_DATUM);
        const bool exiting = held >= OG_EXIT_SHOW_MS;
        if (exiting) ogDrawExitBar(g, held, pri);
        else {
            g.setTextColor(pri);
            g.drawString(huntLevel ? "ECHO HUNT" : "SONAR DASH", 6, 5);
        }
        char text[32];
        g.setTextColor(TFT_WHITE);
        snprintf(text, sizeof(text), "S:%04lu", (unsigned long)score);
        g.drawString(text, exiting ? 6 : 74, exiting ? 10 : 1);
        snprintf(text, sizeof(text), "B:%04lu", (unsigned long)(score > best ? score : best));
        g.drawString(text, exiting ? 82 : 74, 10);

        g.setTextDatum(TC_DATUM);
        if (huntLevel) {
            snprintf(text, sizeof(text), "L%d", huntLevel);
            g.drawString(text, 177, 1);
            g.drawRect(156, 11, 42, 6, ogDim(pri, 1));
            if (energyWidth) g.fillRect(157, 12, energyWidth, 4, energyWidth < 12 ? TFT_WHITE : pri);
        } else {
            snprintf(text, sizeof(text), "+%lu XP", (unsigned long)xp.xpGained);
            g.drawString(text, 177, 5);
        }

        const uint32_t end = ogXPBar(g, xp, 206, 12, 108, pri);
        if (notice) {
            g.fillRect(206, 0, 108, 10, pri);
            g.setTextColor(TFT_BLACK);
            if (xp.newSkinUnlocked)
                snprintf(text, sizeof(text), "SKIN: %s", orcaCompanion::skinNameAtLevel(xp.newLevel));
            else snprintf(text, sizeof(text), "LVL UP!  LVL %u", (unsigned)xp.newLevel);
        } else {
            g.setTextColor(TFT_WHITE);
            snprintf(text, sizeof(text), "LVL%u %lu/%lu XP", (unsigned)xp.newLevel,
                     (unsigned long)xp.newTotalXP, (unsigned long)end);
        }
        g.drawString(text, 260, 1);
        g.setTextDatum(TL_DATUM);
    }
};

static void ogDrawArcadeReward(tft_sprite &g, const orcaCompanion::ArcadeReward &reward, int y, uint16_t pri) {
    const bool maxed = reward.newLevel == orcaCompanion::maxLevel;
    const char *notice = "";
    if (reward.saveFailed) notice = "  SAVE FAILED";
    else if (reward.newSkinUnlocked) notice = "  LEVEL UP! +SKIN";
    else if (reward.leveledUp) notice = "  LEVEL UP!";
    else if (maxed) notice = "  MAX LEVEL";

    char line[40];
    snprintf(line, sizeof(line), "+%lu XP  LVL %u%s", (unsigned long)reward.xpGained,
             (unsigned)reward.newLevel, notice);
    g.setTextColor(reward.saveFailed ? 0xF9CB : reward.leveledUp ? pri : TFT_WHITE, TFT_BLACK);
    g.drawString(line, 160, y);
    const uint32_t end = ogXPBar(g, reward, 70, y + 11, 180, pri);
    snprintf(line, sizeof(line), "%lu / %lu XP", (unsigned long)reward.newTotalXP, (unsigned long)end);
    g.setTextColor(TFT_WHITE, TFT_BLACK);
    g.drawString(line, 160, y + 18);
}
#endif

// Ortak Game Over kutusu: true = yeniden basla (GPIO 14), false = menuye don (GPIO 0)
static bool ogGameOverModal(
    tft_sprite &canvas, const char *title, uint32_t score, uint32_t best, bool isNewBest, uint16_t pri
) {
#ifdef ORCA_COMPANION_AVAILABLE
    // Both games reach this point exactly once after the score check and before the input loop.
    const auto reward = orcaCompanion::awardArcadeXP(score, isNewBest);
    auto &panel = canvas;
    const int bx = 46, by = 19, bw = 228, bh = 132;
#else
    (void)canvas;
    auto &panel = tft;
    const int bx = 46, by = 32, bw = 228, bh = 108;
#endif
    panel.fillRect(bx, by, bw, bh, TFT_BLACK);
    panel.drawRect(bx, by, bw, bh, pri);
    panel.drawRect(bx + 2, by + 2, bw - 4, bh - 4, TFT_WHITE);

    panel.setTextDatum(TC_DATUM);
    panel.setTextSize(2);
    panel.setTextColor(TFT_WHITE, TFT_BLACK);
    panel.drawString("GAME OVER", 160, by + 10);

    panel.setTextSize(1);
    panel.setTextColor(pri, TFT_BLACK);
    panel.drawString(title, 160, by + 30);

    char sBuf[32];
    snprintf(sBuf, sizeof(sBuf), "SCORE: %04lu", (unsigned long)score);
    panel.setTextSize(2);
    panel.setTextColor(TFT_WHITE, TFT_BLACK);
    panel.drawString(sBuf, 160, by + 46);

    char bBuf[36];
    if (isNewBest) {
        snprintf(bBuf, sizeof(bBuf), "BEST: %04lu  [NEW!]", (unsigned long)best);
        panel.setTextColor(pri, TFT_BLACK);
    } else {
        snprintf(bBuf, sizeof(bBuf), "BEST: %04lu", (unsigned long)best);
        panel.setTextColor(ogDim(pri, 1), TFT_BLACK);
    }
    panel.setTextSize(1);
    panel.drawString(bBuf, 160, by + 68);

#ifdef ORCA_COMPANION_AVAILABLE
    ogDrawArcadeReward(canvas, reward, by + 83, pri);
#endif
    panel.setTextColor(TFT_WHITE, TFT_BLACK);
    panel.drawString("[14: RETRY]    [0: MENU]", 160, by + bh - 18);
    panel.setTextDatum(TL_DATUM);
#ifdef ORCA_COMPANION_AVAILABLE
    ogPush(canvas);
#endif

    // Oyun sirasinda basili kalan tuslar kutuyu yanlislikla kapatmasin
    ogWaitRelease(ORCA_GAME_BTN_ACT);
    ogWaitRelease(ORCA_GAME_BTN_EXIT);
    uint32_t guard = millis();
    while ((millis() - guard) < 350) {
        previousMillis = millis();
        delay(10);
    }

    uint32_t now = millis();
    OgActBtn actBtn = {ORCA_GAME_BTN_ACT, false, false, now};
    OgActBtn exitBtn = {ORCA_GAME_BTN_EXIT, false, false, now};

    while (true) {
        now = millis();
        bool woke = false;
        ogKeepAwake(woke);
        ogClearFlags();

        if (ogActBtnEdge(actBtn, now)) {
            ogWaitRelease(ORCA_GAME_BTN_ACT);
            return true;
        }
        if (ogActBtnEdge(exitBtn, now)) {
            ogWaitRelease(ORCA_GAME_BTN_EXIT);
            return false;
        }
        delay(10);
    }
}

static void ogShowNoMemory(uint16_t pri) {
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TC_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(pri, TFT_BLACK);
    tft.drawString("LOW MEMORY - CANNOT START", 160, 80);
    tft.setTextDatum(TL_DATUM);
    uint32_t t = millis();
    while ((millis() - t) < 1500) {
        previousMillis = millis();
        delay(10);
    }
}

// ============================================================================
// OYUN 1: SONAR DASH (Yukselme + Dalma - 320x170, TFT_eSprite tamponlu)
// GPIO 0 = yuksel / su ustune hamle, GPIO 14 = dal / derinlige in
// ============================================================================
struct OgDashEntity {
    bool active;
    uint8_t type; // 0 = buz kutlesi, 1 = deniz mayini, 2 = parlak balik
    float x;
    int16_t y;
};

static void ogPlaySonarDash(uint16_t pri, uint32_t &bestDash) {
    OgCanvas cv;
    if (!cv.ok) {
        ogShowNoMemory(pri);
        return;
    }
    tft_sprite &g = cv.g;

    const int waterY = 56; // su yuzeyi yukari alindi: genis su alti, yeterli gokyuzu
    const int orcaX = 26;
    const float minY = 20.0f;
    const float maxY = 142.0f;
    const float cruiseY = 92.0f;
    const int MAXE = 8;

    while (true) {
        uint32_t score = 0;
#ifdef ORCA_COMPANION_AVAILABLE
        OgArcadeHud hud;
#endif
        float distAcc = 0.0f;
        float orcaY = cruiseY;
        float vy = 0.0f;
        float impulse = 0.0f;
        uint8_t animTick = 0;

        OgDashEntity ents[MAXE];
        memset(ents, 0, sizeof(ents));
        float nextObsDist = 60.0f;
        float nextFishDist = 130.0f;
        uint8_t lastType = 255;
        uint8_t sameCount = 0;
        int glintX[5] = {20, 84, 152, 218, 282};

        uint32_t now = millis();
        OgActBtn upBtn = {ORCA_GAME_BTN_EXIT, false, false, now}; // GPIO 0: yuksel
        OgActBtn dnBtn = {ORCA_GAME_BTN_ACT, false, false, now};  // GPIO 14: dal
        uint32_t upDownAt = now;
        uint32_t lastFrameMs = now;
        bool collided = false;

        while (true) {
            now = millis();
            bool woke = false;
            ogKeepAwake(woke);
            ogClearFlags();

            // Orca govde merkezi su cizgisinin altindaysa "suda" sayilir
            bool inWater = (orcaY + 12.0f) >= (float)waterY;
            bool upEdge = ogActBtnEdge(upBtn, now);
            bool dnEdge = ogActBtnEdge(dnBtn, now);
            if (upEdge && inWater) impulse -= 1.3f; // havada ekstra itme yok
            if (dnEdge) impulse += 1.3f;

            uint32_t exitHeld = ogExitHeld(upBtn, upEdge, upDownAt, now);
            if (exitHeld >= OG_EXIT_HOLD_MS) {
                ogWaitRelease(ORCA_GAME_BTN_EXIT);
                return; // Secim menusune don
            }

            if ((now - lastFrameMs) < 30) {
                delay(1);
                continue;
            }
            float k = (float)(now - lastFrameMs) / 30.0f;
            if (k < 0.7f) k = 0.7f;
            if (k > 2.2f) k = 2.2f;
            lastFrameMs = now;
            animTick++;

            // Yumusak hiz egrisi: yavas baslar, skorla dogru doygunluga yaklasir
            float prog = (float)score / ((float)score + 350.0f);
            float speed = 1.8f + 2.9f * prog;
            float step = speed * k;

            // 1) Orca fizigi (yumusak, hizli yapismayan)
            float ay = 0.0f;
            if (inWater) {
                if (upBtn.stable) ay -= 0.50f; // yukselme kuvveti yalnizca suda
                if (dnBtn.stable) ay += 0.50f;
                if (ay == 0.0f) ay += (cruiseY - orcaY) * 0.0045f; // hafif dengeye donus
            } else {
                ay += 0.28f; // havada yalnizca yercekimi (GPIO 0 etkisiz)
                if (dnBtn.stable) ay += 0.25f;
            }
            vy += impulse;
            impulse = 0.0f;
            vy += ay * k;
            vy *= inWater ? (1.0f - 0.10f * k) : (1.0f - 0.015f * k);
            if (vy > 4.2f) vy = 4.2f;
            if (vy < -4.2f) vy = -4.2f;
            orcaY += vy * k;
            if (orcaY < minY) {
                orcaY = minY;
                if (vy < 0.0f) vy = -vy * 0.25f;
            }
            if (orcaY > maxY) {
                orcaY = maxY;
                if (vy > 0.0f) vy = -vy * 0.25f;
            }
            int iy = (int)(orcaY + 0.5f);

            // 2) Skor (mesafe bazli)
            distAcc += step;
            while (distAcc >= 36.0f) {
                distAcc -= 36.0f;
                score++;
            }

            // 3) Engel uretimi (genis ve adil aralik)
            nextObsDist -= step;
            if (nextObsDist <= 0.0f) {
                int slot = -1;
                for (int i = 0; i < MAXE; i++) {
                    if (!ents[i].active) {
                        slot = i;
                        break;
                    }
                }
                uint32_t r = esp_random();
                if (slot >= 0) {
                    uint8_t t = ((r % 100U) < 45U) ? 0 : 1;
                    if (t == lastType && sameCount >= 2) t = (t == 0) ? 1 : 0;
                    if (t == lastType) sameCount++;
                    else sameCount = 1;
                    lastType = t;
                    OgDashEntity &e = ents[slot];
                    e.active = true;
                    e.type = t;
                    e.x = (t == 1) ? (float)(OG_SCREEN_W + 8) : (float)(OG_SCREEN_W + 4);
                    e.y = (t == 0) ? (int16_t)waterY : (int16_t)(waterY + 24 + (int)((r >> 8) % 6U) * 16);
                }
                float gap = (150.0f + speed * 14.0f) * (1.0f - 0.2f * prog) + (float)((r >> 16) % 50U);
                nextObsDist = gap;
            }

            // 4) Parlak balik uretimi (engellere yakin dogmaz)
            nextFishDist -= step;
            if (nextFishDist <= 0.0f) {
                bool clear = true;
                for (int i = 0; i < MAXE; i++) {
                    if (ents[i].active && ents[i].type != 2 && fabsf(ents[i].x - (float)(OG_SCREEN_W + 4)) < 70.0f) {
                        clear = false;
                    }
                }
                int slot = -1;
                for (int i = 0; i < MAXE; i++) {
                    if (!ents[i].active) {
                        slot = i;
                        break;
                    }
                }
                if (!clear || slot < 0) {
                    nextFishDist = 15.0f;
                } else {
                    uint32_t r = esp_random();
                    // Balik yalnizca su altinda: waterY + 12 ... ekran tabani - 12 (balik 6 px yuksek)
                    const int fyMin = waterY + 12;
                    const int fyMax = OG_SCREEN_H - 12 - 6;
                    OgDashEntity &e = ents[slot];
                    e.active = true;
                    e.type = 2;
                    e.x = (float)(OG_SCREEN_W + 4);
                    e.y = (int16_t)(fyMin + (int)((r >> 4) % (uint32_t)(fyMax - fyMin + 1)));
                    nextFishDist = 90.0f + (float)((r >> 12) % 110U);
                }
            }

            // 5) Cisimleri ilerlet ve carpisma testi (affedici hitbox)
            int ox0 = orcaX + 7, ox1 = orcaX + 24, oy0 = iy + 8, oy1 = iy + 17;
            for (int i = 0; i < MAXE; i++) {
                OgDashEntity &e = ents[i];
                if (!e.active) continue;
                e.x -= step;
                int cx = (int)(e.x + 0.5f);
                if (cx < -24) {
                    e.active = false;
                    continue;
                }
                if (e.type == 2) {
                    int fx0 = cx - 2, fy0 = e.y - 2, fx1 = cx + 11, fy1 = e.y + 8;
                    if (ox1 >= fx0 && ox0 <= fx1 && oy1 >= fy0 && oy0 <= fy1) {
                        score += 10;
                        e.active = false;
                    }
                } else if (e.type == 0) {
                    int ix0 = cx + 4, ix1 = cx + 11, iy0 = waterY - 9, iy1 = waterY + 22;
                    if (ox1 >= ix0 && ox0 <= ix1 && oy1 >= iy0 && oy0 <= iy1) collided = true;
                } else {
                    int mx0 = cx - 3, mx1 = cx + 3, my0 = e.y - 3, my1 = e.y + 3;
                    if (ox1 >= mx0 && ox0 <= mx1 && oy1 >= my0 && oy0 <= my1) collided = true;
                }
            }

            // 6) Tum kareyi bellekte ciz (siyah yirtilma yok)
            g.fillScreen(TFT_BLACK);
            g.fillRect(0, waterY + 1, OG_SCREEN_W, OG_SCREEN_H - waterY - 1, 0x0003);
            ogHLine(g, 0, waterY, OG_SCREEN_W, pri);
            for (int gl = 0; gl < 5; gl++) {
                glintX[gl] -= (int)(speed * 0.7f * k + 1.0f);
                if (glintX[gl] < 8) glintX[gl] += 304;
                ogHLine(g, glintX[gl], waterY, 3, TFT_WHITE);
            }

            for (int i = 0; i < MAXE; i++) {
                OgDashEntity &e = ents[i];
                if (!e.active) continue;
                int cx = (int)(e.x + 0.5f);
                if (e.type == 0) ogDrawIceberg(g, cx, waterY, pri);
                else if (e.type == 1) ogDrawMine(g, cx, e.y, pri, ((animTick >> 3) & 1) != 0);
                else ogDrawFish(g, cx, e.y, pri, TFT_WHITE);
            }

            ogDrawAlbinoOrcaSide(g, orcaX, iy, pri, animTick >> 2);

            // HUD
#ifdef ORCA_COMPANION_AVAILABLE
            hud.draw(g, now, score, bestDash, exitHeld, pri);
            ogHLine(g, 0, 18, OG_SCREEN_W, ogDim(pri, 1));
            ogDrawHudCorners(g, 20, 167, ogDim(pri, 1));
#else
            g.setTextDatum(TL_DATUM);
            g.setTextSize(1);
            g.setTextColor(pri);
            g.drawString("SONAR DASH", 6, 5);
            ogHLine(g, 0, 18, OG_SCREEN_W, ogDim(pri, 1));
            ogDrawHudCorners(g, 20, 167, ogDim(pri, 1));
            uint32_t liveBest = (score > bestDash) ? score : bestDash;
            char buf[36];
            snprintf(buf, sizeof(buf), "SCORE:%04lu  BEST:%04lu", (unsigned long)score, (unsigned long)liveBest);
            g.setTextDatum(TR_DATUM);
            g.setTextColor(TFT_WHITE);
            g.drawString(buf, 314, 5);
            g.setTextDatum(TL_DATUM);
            ogDrawExitBar(g, exitHeld, pri);
#endif

            ogPush(g);

            if (collided) break;
        }

        bool isNewBest = false;
        if (score > bestDash) {
            bestDash = score;
            ogSaveBestScore("best_dash", bestDash);
            isNewBest = true;
        }

        if (!ogGameOverModal(g, "SONAR DASH", score, bestDash, isNewBest, pri)) {
            return; // Secim menusune don
        }
    }
}

// ============================================================================
// OYUN 2: ECHOLOCATION HUNT (Sonar Avi - 320x170, TFT_eSprite tamponlu)
// GPIO 0 = sola don, GPIO 14 = saga don, ikisi birden = ekstra sonar
// ============================================================================
struct OgHuntItem {
    bool active;
    bool isMine;
    int16_t x;
    int16_t y;
    uint8_t litTicks;
};

// ustten gorunum yonlu Albino Orca (merkez cx, cy, aci radyan)
template <class G> static void ogDrawArenaOrca(G &g, int cx, int cy, float ang, uint16_t pri) {
    float cs = cosf(ang);
    float sn = sinf(ang);
    int nx = cx + (int)(cs * 7.0f);
    int ny = cy + (int)(sn * 7.0f);
    int tx = cx - (int)(cs * 7.0f);
    int ty = cy - (int)(sn * 7.0f);
    int lx = cx + (int)(-sn * 4.5f);
    int ly = cy + (int)(cs * 4.5f);
    int rx = cx + (int)(sn * 4.5f);
    int ry = cy + (int)(-cs * 4.5f);

    g.fillCircle(cx, cy, 4, TFT_WHITE);
    g.fillTriangle(nx, ny, lx, ly, rx, ry, TFT_WHITE);
    g.drawLine(cx, cy, tx, ty, TFT_WHITE);
    int flx = tx + (int)(-sn * 3.5f);
    int fly = ty + (int)(cs * 3.5f);
    int frx = tx + (int)(sn * 3.5f);
    int fry = ty + (int)(-cs * 3.5f);
    g.drawLine(tx, ty, flx, fly, pri);
    g.drawLine(tx, ty, frx, fry, pri);

    g.fillRect(cx - 1, cy - 1, 3, 3, pri);
    int gx = cx + (int)(cs * 11.0f);
    int gy = cy + (int)(sn * 11.0f);
    g.drawPixel(gx, gy, pri);
}

static void ogSpawnHuntItem(OgHuntItem &it, bool isMine, float ox, float oy, float minDist) {
    it.active = true;
    it.isMine = isMine;
    it.litTicks = 0;
    float md2 = minDist * minDist;
    for (int tries = 0; tries < 30; tries++) {
        uint32_t r = esp_random();
        int nx = 22 + (int)(r % 276U);
        int ny = 34 + (int)((r >> 10) % 120U);
        float dx = (float)nx - ox;
        float dy = (float)ny - oy;
        if ((dx * dx + dy * dy) >= md2) {
            it.x = (int16_t)nx;
            it.y = (int16_t)ny;
            return;
        }
    }
    it.x = (ox < 160.0f) ? 270 : 50;
    it.y = (oy < 95.0f) ? 140 : 44;
}

static void ogPlayEcholocationHunt(uint16_t pri, uint32_t &bestHunt) {
    OgCanvas cv;
    if (!cv.ok) {
        ogShowNoMemory(pri);
        return;
    }
    tft_sprite &g = cv.g;

    const int MAX_FISH = 7;
    const int MAX_MINES = 7;
    const int TOTAL_ITEMS = MAX_FISH + MAX_MINES;
    const float maxEnergy = 30.0f;
    const uint32_t PING_INTERVAL_MS = 1600;

    while (true) {
        uint32_t score = 0;
#ifdef ORCA_COMPANION_AVAILABLE
        OgArcadeHud hud;
#endif
        float energy = maxEnergy;

        float ox = 160.0f, oy = 96.0f;
        float ang = -0.35f;

        bool ringActive = true;
        int ringCx = (int)ox, ringCy = (int)oy;
        float ringR = 8.0f;
        uint32_t lastPingMs = millis();

        OgHuntItem items[TOTAL_ITEMS];
        memset(items, 0, sizeof(items));
        for (int i = 0; i < MAX_FISH; i++) ogSpawnHuntItem(items[i], false, ox, oy, 45.0f);
        for (int i = 0; i < 2; i++) ogSpawnHuntItem(items[MAX_FISH + i], true, ox, oy, 80.0f);

        uint32_t now = millis();
        OgActBtn leftBtn = {ORCA_GAME_BTN_EXIT, false, false, now};  // GPIO 0: sola
        OgActBtn rightBtn = {ORCA_GAME_BTN_ACT, false, false, now}; // GPIO 14: saga
        uint32_t leftDownAt = now;
        uint32_t bothSince = 0;
        bool comboLatched = false;
        uint32_t lastFrameMs = now;
        uint8_t tick = 0;
        bool gameOver = false;

        while (true) {
            now = millis();
            bool woke = false;
            ogKeepAwake(woke);
            ogClearFlags();

            bool leftEdge = ogActBtnEdge(leftBtn, now);
            ogActBtnEdge(rightBtn, now);

            uint32_t exitHeld = ogExitHeld(leftBtn, leftEdge, leftDownAt, now);
            if (exitHeld >= OG_EXIT_HOLD_MS) {
                ogWaitRelease(ORCA_GAME_BTN_EXIT);
                return; // Secim menusune don
            }

            bool l = leftBtn.stable;
            bool r = rightBtn.stable;

            // Iki tus birlikte: anlik ekstra sonar dalgasi
            if (l && r) {
                if (bothSince == 0) bothSince = now;
                if (!comboLatched && (now - bothSince) >= 40) {
                    comboLatched = true;
                    if ((now - lastPingMs) >= 400) {
                        ringActive = true;
                        ringCx = (int)(ox + 0.5f);
                        ringCy = (int)(oy + 0.5f);
                        ringR = 8.0f;
                        lastPingMs = now;
                    }
                }
            } else {
                bothSince = 0;
                comboLatched = false;
            }

            if ((now - lastFrameMs) < 30) {
                delay(1);
                continue;
            }
            float k = (float)(now - lastFrameMs) / 30.0f;
            if (k < 0.7f) k = 0.7f;
            if (k > 2.2f) k = 2.2f;
            float dt = (float)(now - lastFrameMs) * 0.001f;
            lastFrameMs = now;
            tick++;

            // Kademeli zorluk seviyesi (skorla yumusakca artar)
            int level = (int)(score / 60U);
            if (level > 8) level = 8;
            float swimSpd = 1.7f + 0.16f * (float)level;
            uint8_t litFrames = (uint8_t)(105 - 6 * level);
            float drain = 0.75f + 0.07f * (float)level;
            int wantMines = 2 + level;
            if (wantMines > MAX_MINES) wantMines = MAX_MINES;

            int activeMines = 0;
            for (int i = 0; i < MAX_MINES; i++) {
                if (items[MAX_FISH + i].active) activeMines++;
            }
            if (activeMines < wantMines) {
                for (int i = 0; i < MAX_MINES; i++) {
                    if (!items[MAX_FISH + i].active) {
                        ogSpawnHuntItem(items[MAX_FISH + i], true, ox, oy, 80.0f);
                        break;
                    }
                }
            }

            // Enerji tuketimi
            energy -= dt * drain;
            if (energy <= 0.0f) {
                energy = 0.0f;
                gameOver = true;
            }

            // Direksiyon: GPIO 0 sola, GPIO 14 saga (seri donus)
            if (!(l && r)) {
                if (l) ang -= 0.13f * k;
                else if (r) ang += 0.13f * k;
                if (ang > 3.14159265f) ang -= 6.2831853f;
                if (ang < -3.14159265f) ang += 6.2831853f;
            }

            // Otomatik sonar (~1.6 sn'de bir)
            if ((now - lastPingMs) >= PING_INTERVAL_MS) {
                ringActive = true;
                ringCx = (int)(ox + 0.5f);
                ringCy = (int)(oy + 0.5f);
                ringR = 8.0f;
                lastPingMs = now;
            }

            ox += cosf(ang) * swimSpd * k;
            oy += sinf(ang) * swimSpd * k;
            if (ox < 16.0f) {
                ox = 16.0f;
                ang = 3.14159265f - ang;
            } else if (ox > 303.0f) {
                ox = 303.0f;
                ang = 3.14159265f - ang;
            }
            if (oy < 32.0f) {
                oy = 32.0f;
                ang = -ang;
            } else if (oy > 155.0f) {
                oy = 155.0f;
                ang = -ang;
            }

            // Sonar halkasi genisler ve gectigi cisimleri aydinlatir
            float prevR = ringR;
            if (ringActive) {
                ringR += 5.0f * k;
                for (int i = 0; i < TOTAL_ITEMS; i++) {
                    if (!items[i].active) continue;
                    float dx = (float)items[i].x - (float)ringCx;
                    float dy = (float)items[i].y - (float)ringCy;
                    float dist = sqrtf(dx * dx + dy * dy);
                    if (dist >= prevR - 1.5f && dist <= ringR + 1.5f) items[i].litTicks = litFrames;
                }
                if (ringR > 150.0f) ringActive = false;
            }

            // Balik toplama, mayin carpmasi ve gorunurluk sonumu
            for (int i = 0; i < TOTAL_ITEMS; i++) {
                OgHuntItem &it = items[i];
                if (!it.active) continue;
                float dx = (float)it.x - ox;
                float dy = (float)it.y - oy;
                float d2 = dx * dx + dy * dy;
                if (it.isMine) {
                    if (d2 <= 81.0f) { // r <= 9 px (affedici)
                        gameOver = true;
                        it.litTicks = litFrames;
                    }
                } else if (it.litTicks > 0 && d2 <= 256.0f) { // r <= 16 px
                    score += 10;
                    energy += 4.5f;
                    if (energy > maxEnergy) energy = maxEnergy;
                    ogSpawnHuntItem(it, false, ox, oy, 45.0f);
                    continue;
                }
                if (it.litTicks > 0) it.litTicks--;
            }

            // Tum kareyi bellekte ciz
            g.fillScreen(TFT_BLACK);
            uint16_t gridCol = ogDim(pri, 3);
            for (int gy = 40; gy < 165; gy += 40) {
                for (int gx = 40; gx < 310; gx += 40) g.drawPixel(gx, gy, gridCol);
            }

            for (int i = 0; i < TOTAL_ITEMS; i++) {
                OgHuntItem &it = items[i];
                if (!it.active || it.litTicks == 0) continue;
                bool fading = it.litTicks < 20;
                if (it.isMine) {
                    ogDrawMine(g, it.x, it.y, fading ? ogDim(pri, 1) : pri, ((tick >> 2) & 1) != 0);
                } else {
                    ogDrawFish(g, it.x - 5, it.y - 3, fading ? ogDim(pri, 2) : pri, fading ? ogDim(pri, 1) : TFT_WHITE);
                }
            }

            if (ringActive) {
                int rr = (int)(ringR + 0.5f);
                uint16_t rc = (ringR > 105.0f) ? ogDim(pri, 1) : pri;
                g.drawCircle(ringCx, ringCy, rr, rc);
                g.drawCircle(ringCx, ringCy, rr - 1, rc);
            }

            ogDrawArenaOrca(g, (int)(ox + 0.5f), (int)(oy + 0.5f), ang, pri);

            // HUD
#ifdef ORCA_COMPANION_AVAILABLE
            hud.draw(g, now, score, bestHunt, exitHeld, pri, level + 1,
                     constrain(int(energy * 40 / maxEnergy + 0.5f), 0, 40));
#else
            g.setTextDatum(TL_DATUM);
            g.setTextSize(1);
            g.setTextColor(pri);
            g.drawString("ECHO HUNT", 6, 5);
            g.drawRect(122, 5, 86, 8, ogDim(pri, 1));
            int bw = (int)((energy / maxEnergy) * 84.0f + 0.5f);
            if (bw < 0) bw = 0;
            if (bw > 84) bw = 84;
            if (bw > 0) g.fillRect(123, 6, bw, 6, (bw < 24) ? (uint16_t)TFT_WHITE : pri);
            char sBuf[24];
            snprintf(sBuf, sizeof(sBuf), "S:%04lu", (unsigned long)score);
            g.setTextColor(TFT_WHITE);
            g.drawString(sBuf, 70, 5);
            snprintf(sBuf, sizeof(sBuf), "L%d", level + 1);
            g.drawString(sBuf, 222, 5);
            uint32_t liveBest = (score > bestHunt) ? score : bestHunt;
            char bBuf[20];
            snprintf(bBuf, sizeof(bBuf), "BEST:%04lu", (unsigned long)liveBest);
            g.setTextDatum(TR_DATUM);
            g.drawString(bBuf, 314, 5);
            g.setTextDatum(TL_DATUM);
#endif
            ogHLine(g, 0, 18, OG_SCREEN_W, ogDim(pri, 1));
            ogDrawHudCorners(g, 20, 167, ogDim(pri, 1));
#ifndef ORCA_COMPANION_AVAILABLE
            ogDrawExitBar(g, exitHeld, pri);
#endif

            ogPush(g);

            if (gameOver) break;
        }

        bool isNewBest = false;
        if (score > bestHunt) {
            bestHunt = score;
            ogSaveBestScore("best_hunt", bestHunt);
            isNewBest = true;
        }

        if (!ogGameOverModal(g, "ECHOLOCATION HUNT", score, bestHunt, isNewBest, pri)) {
            return; // Secim menusune don
        }
    }
}

// ============================================================================
// OYUN SECIM MENUSU & ANA GIRIS: runOrcaGames
// ============================================================================
static void ogDrawMenuCard(int idx, bool selected, uint32_t bestScore, uint16_t pri) {
    const int cx = (idx == 0) ? 8 : 164;
    const int cy = 26;
    const int cw = 148;
    const int ch = 114;

    uint16_t borderOuter = selected ? TFT_WHITE : ogDim(pri, 2);
    uint16_t borderInner = selected ? pri : TFT_BLACK;

    tft.fillRect(cx, cy, cw, ch, TFT_BLACK);
    tft.drawRect(cx, cy, cw, ch, borderOuter);
    tft.drawRect(cx + 1, cy + 1, cw - 2, ch - 2, borderInner);

    tft.setTextDatum(TC_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(selected ? TFT_WHITE : ogDim(pri, 1), TFT_BLACK);
    tft.drawString(idx == 0 ? "SONAR DASH" : "ECHOLOCATION HUNT", cx + cw / 2, cy + 8);
    ogHLine(tft, cx + 8, cy + 20, cw - 16, selected ? ogDim(pri, 1) : ogDim(pri, 2));

    // Mini piksel-art kart onizlemesi
    if (idx == 0) {
        ogHLine(tft, cx + 12, cy + 56, cw - 24, pri);
        ogDrawAlbinoOrcaSide(tft, cx + 20, cy + 32, pri, 0);
        ogDrawIceberg(tft, cx + 100, cy + 56, pri);
        ogDrawFish(tft, cx + 66, cy + 70, pri, TFT_WHITE);
    } else {
        int rcx = cx + 52, rcy = cy + 54;
        tft.drawCircle(rcx, rcy, 15, pri);
        tft.drawCircle(rcx, rcy, 25, ogDim(pri, 1));
        ogDrawArenaOrca(tft, rcx, rcy, -0.3f, pri);
        ogDrawFish(tft, cx + 96, cy + 40, pri, TFT_WHITE);
        ogDrawMine(tft, cx + 108, cy + 66, pri, true);
    }

    tft.setTextColor(selected ? pri : ogDim(pri, 1), TFT_BLACK);
    tft.drawString(idx == 0 ? "RISE & DIVE" : "STEER & PING", cx + cw / 2, cy + 84);

    char bBuf[24];
    snprintf(bBuf, sizeof(bBuf), "BEST: %04lu", (unsigned long)bestScore);
    tft.setTextColor(selected ? TFT_WHITE : ogDim(pri, 1), TFT_BLACK);
    tft.drawString(bBuf, cx + cw / 2, cy + 98);
    tft.setTextDatum(TL_DATUM);
}

static void ogDrawMenuScreen(uint8_t sel, uint32_t bestDash, uint32_t bestHunt, uint16_t pri) {
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.setTextSize(2);
    tft.setTextColor(pri, TFT_BLACK);
    tft.drawString("ORCA ARCADE", 6, 2);
    tft.setTextDatum(TR_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("2 GAMES", 314, 6);
    tft.setTextDatum(TL_DATUM);

    ogHLine(tft, 0, 20, OG_SCREEN_W, ogDim(pri, 1));
    ogHLine(tft, 0, 146, OG_SCREEN_W, ogDim(pri, 1));

    ogDrawMenuCard(0, sel == 0, bestDash, pri);
    ogDrawMenuCard(1, sel == 1, bestHunt, pri);

    tft.setTextDatum(TC_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("[14:SWITCH]  [HOLD 14:START]  [0:EXIT]", 160, 155);
    tft.setTextDatum(TL_DATUM);
}

inline void runOrcaGames(uint16_t priColor = 0x05FF) {
    pinMode(ORCA_GAME_BTN_EXIT, INPUT_PULLUP);
    pinMode(ORCA_GAME_BTN_ACT, INPUT_PULLUP);
    ogClearFlags();
    ogWaitRelease(ORCA_GAME_BTN_EXIT);
    ogWaitRelease(ORCA_GAME_BTN_ACT);
    previousMillis = millis();

    uint32_t bestDash = 0, bestHunt = 0;
    ogLoadBestScores(bestDash, bestHunt);

    uint8_t selectedGame = 0;
    ogDrawMenuScreen(selectedGame, bestDash, bestHunt, priColor);

    uint32_t now = millis();
    OgMenuBtn actBtn = {ORCA_GAME_BTN_ACT, false, false, false, now, now};
    OgActBtn exitBtn = {ORCA_GAME_BTN_EXIT, false, false, now};
    int prevHoldW = 0;

    while (true) {
        now = millis();
        bool woke = false;
        ogKeepAwake(woke);
        if (woke) {
            ogDrawMenuScreen(selectedGame, bestDash, bestHunt, priColor);
            prevHoldW = 0;
        }
        ogClearFlags();

        if (ogActBtnEdge(exitBtn, now)) {
            break;
        }

        uint8_t ev = ogMenuBtnPoll(actBtn, now, 500);

        // 500 ms basili tutma geri bildirim cubugu (y = 148..150)
        int holdW = 0;
        if (actBtn.stable && !actBtn.longFired) {
            uint32_t held = now - actBtn.downAt;
            if (held > 40) {
                holdW = (int)((held > 500 ? 500 : held) * 304U / 500U);
            }
        }
        if (holdW != prevHoldW) {
            if (holdW < prevHoldW) {
                tft.fillRect(8 + holdW, 148, prevHoldW - holdW, 3, TFT_BLACK);
            } else if (holdW > 0) {
                tft.fillRect(8, 148, holdW, 3, priColor);
            }
            prevHoldW = holdW;
        }

        if (ev == 1) {
            // GPIO 14 kisa basis: oyun degistir (yalnizca 2 kart yenilenir)
            selectedGame = selectedGame ? 0 : 1;
            ogDrawMenuCard(0, selectedGame == 0, bestDash, priColor);
            ogDrawMenuCard(1, selectedGame == 1, bestHunt, priColor);
        } else if (ev == 2) {
            // GPIO 14 500 ms basili tutma: secili oyunu baslat
            ogWaitRelease(ORCA_GAME_BTN_ACT);
            if (selectedGame == 0) {
                ogPlaySonarDash(priColor, bestDash);
            } else {
                ogPlayEcholocationHunt(priColor, bestHunt);
            }
            now = millis();
            actBtn = {ORCA_GAME_BTN_ACT, false, false, false, now, now};
            exitBtn = {ORCA_GAME_BTN_EXIT, false, false, now};
            prevHoldW = 0;
            ogDrawMenuScreen(selectedGame, bestDash, bestHunt, priColor);
        }

        delay(5);
    }

    ogWaitRelease(ORCA_GAME_BTN_EXIT);
    ogWaitRelease(ORCA_GAME_BTN_ACT);
    if (isSleeping || isScreenOff) sleepModeOff();
    isSleeping = false;
    isScreenOff = false;
    ogClearFlags();
    returnToMenu = true;
    tft.setTextDatum(TL_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.fillScreen(TFT_BLACK);
    previousMillis = millis();
}

#endif // ORCA_GAMES_H
