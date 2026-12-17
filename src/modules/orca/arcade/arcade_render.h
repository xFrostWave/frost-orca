#pragma once
#include "arcade_achievements.h"
#include "arcade_costumes.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace arcade {
void ogDrawExitBar(tft_sprite &g, uint32_t heldMs, uint16_t pri);
static inline uint16_t ogDim(uint16_t c, uint8_t s) {
    uint16_t r = ((c >> 11) & 0x1F) >> s;
    uint16_t g = ((c >> 5) & 0x3F) >> s;
    uint16_t b = (c & 0x1F) >> s;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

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


#ifdef ORCA_COMPANION_AVAILABLE
struct OgArcadeHud {
    const Session &session;
    Game game;
    const orcaCompanion::StateV1 start = orcaCompanion::state();
    orcaCompanion::ArcadeReward xp = orcaCompanion::previewArcadeXP(start, 0, false);
    BadgeNotices queue;
    uint32_t lastScore = 0, noticeAt = 0;
    bool notice = false;

    OgArcadeHud(const Session &s, Game id)
        : session(s), game(id), queue(Progress{s.stats.data, s.best, start.level, start.unlockedSkins}.earned()) {}
    void draw(tft_sprite &g, uint32_t now, const RunResult &run, uint32_t held, uint16_t pri,
              int huntLevel = 0, int energyWidth = 0);
};
#endif

bool ogGameOverModal(tft_sprite &g, const char *title, uint32_t score, uint32_t best,
                     const Outcome &result, uint16_t pri);
void drawMenu(tft_sprite &g, const Session &session, unsigned selected, uint16_t pri);
#ifdef ORCA_COMPANION_AVAILABLE
void drawViewer(tft_sprite &g, const Session &session, bool achievements, unsigned page, uint16_t pri);
#endif
} // namespace arcade
