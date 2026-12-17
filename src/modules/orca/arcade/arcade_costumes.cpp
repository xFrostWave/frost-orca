#include "arcade_costumes.h"
#include <math.h>

namespace arcade {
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


#ifdef ORCA_COMPANION_AVAILABLE
namespace {
using namespace orcaCompanion;

// Sample the original art at game scale. The source rows face left.
void ornament(tft_sprite &g, const CostumeArt &art, int cx, int cy, int w, int h, float cs, float sn) {
    if (!art.rows) return;
    for (int j = 0; j < h; ++j) {
        const int row = (2 * j + 1) * art.height / (2 * h);
        for (int i = 0; i < w; ++i) {
            const int col = art.width - 1 - (2 * i + 1) * art.width / (2 * w);
            const char c = art.rows[row * (art.width + 1) + col];
            if (c == '.') continue;
            const int u = i - w / 2, v = j - h / 2;
            g.drawPixel(cx + lroundf(cs * u - sn * v), cy + lroundf(sn * u + cs * v),
                        art.palette[c <= '9' ? c - '0' : c - 'A' + 10]);
        }
    }
}

// A time-based wake needs no per-particle storage or calls to the gameplay RNG.
void trail(tft_sprite &g, uint8_t skin, const CostumeArt &art, int x, int y, float cs, float sn, uint32_t ms) {
    for (int i = 0; i < 3; ++i) {
        const int t = (ms / 70 + i * 5) % 15;
        const int offset = (i - 1) * 3 - t / 5;
        const int px = x - int(cs * t + sn * offset);
        const int py = y - int(sn * t - cs * offset);
        const uint16_t color = art.palette[art.trail];
        if (skin == Albino || skin == Abyss) {
            g.drawCircle(px, py, skin == Abyss ? 2 : 1, color);
        } else if (skin == Neon) {
            g.fillRect(px, py, 3, 1, i == 1 ? art.palette[3] : color);
        } else {
            const auto tint = skin == Aurora && (t & 4) ? art.palette[3] : color;
            if (t < 10 || skin == Arctic) {
                g.fillRect(px - 1, py, 3, 1, tint);
                g.fillRect(px, py - 1, 1, 3, tint);
            }
            g.drawPixel(px, py, TFT_WHITE);
        }
    }
}
} // namespace
#endif

void ogDrawAlbinoOrcaSide(tft_sprite &g, int x, int y, uint16_t pri, uint8_t anim, uint8_t skin, uint32_t ms) {
#ifdef ORCA_COMPANION_AVAILABLE
    const auto art = costumeArt(skin);
    trail(g, skin, art, x, y + 14, 1, 0, ms);
    if (skin == Aurora) {
        for (int dx = 0; dx < OG_ORCA_W; ++dx) {
            int top = 0;
            while (top < OG_ORCA_H && !ogOrcaPix(dx, top)) ++top;
            if (top < OG_ORCA_H)
                g.drawPixel(x + dx, y + top - 1, art.palette[((dx + ms / 90) & 8) ? 3 : 6]);
        }
    }
#endif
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
#ifdef ORCA_COMPANION_AVAILABLE
    const bool eyes = skin == Neon || skin == Abyss;
    const bool halo = skin == Eclipse;
    const int offset = halo ? -1 - int((ms / 300) & 1) : eyes ? 12 : 4;
    ornament(g, art, x + 22, y + offset, halo ? 15 : 12, halo ? 4 : eyes ? 6 : 8, 1, 0);
#endif
}

void ogDrawArenaOrca(tft_sprite &g, int cx, int cy, float ang, uint16_t pri, uint8_t skin, uint32_t ms) {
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

#ifdef ORCA_COMPANION_AVAILABLE
    const auto art = costumeArt(skin);
    trail(g, skin, art, tx, ty, cs, sn, ms);
    if (skin == Aurora) g.drawCircle(cx, cy, 6, art.palette[(ms / 220) % 2 ? 3 : 6]);
#endif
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
#ifdef ORCA_COMPANION_AVAILABLE
    // Keep headwear upright at this scale. Only lenses turn across the nose.
    if (skin == Abyss || skin == Neon) {
        ornament(g, art, cx + lroundf(cs * 4), cy + lroundf(sn * 4), 7, 4, -sn, cs);
    } else if (art.rows) {
        const bool orbit = skin == Eclipse;
        const int top = cy - (orbit ? 10 + int((ms / 300) & 1) : 8);
        ornament(g, art, cx + lroundf(cs * 2), top, orbit ? 13 : 11, orbit ? 4 : 7, 1, 0);
    }
#endif
}
} // namespace arcade
