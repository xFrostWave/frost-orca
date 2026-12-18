#include "OrcaMenu.h"
#include "core/utils.h"
#include "modules/orca/orca_companion.h"
#include "modules/orca/orca_core.h"
#include "modules/orca/spectrum/orca_spectrum.h"
#include "orca_games.h"

namespace {

// 36x29 1-bit Albino Orca silueti (saga bakan yuzey siçrayisi: sirt yuzgeci + on yuzgec + V-kuyruk)
static const uint8_t kOrcaTabBody[29 * 5] PROGMEM = {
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

} // namespace

void OrcaMenu::optionsMenu(void) {
#ifdef ORCA_CORE_AVAILABLE
    options.clear();
    options.push_back({"Orca Arcade", []() { runOrcaGames(0x05FF); }});
    options.push_back({"Orca Core", []() { orcaCore(kOrcaTabBody); }});
#ifdef ORCA_COMPANION_AVAILABLE
    const int companionIndex = options.size();
    // loopOptions returns the cursor index even when a remote command chose
    // a different action. Reopen only if the selector actually ran.
    static bool reopen;
    options.push_back({"Companion", []() {
                           orcaCompanion::showSelector();
                           reopen = true;
                       }});
#endif
    const int spectrumIndex = options.size();
    static bool reopenSpectrum;
    options.push_back({"Orca Spectrum", []() {
                           orcaSpectrum::show(kOrcaTabBody);
                           reopenSpectrum = true;
                       }});
    addOptionToMainMenu();
    int index = 0;
    do {
#ifdef ORCA_COMPANION_AVAILABLE
        reopen = false;
#endif
        reopenSpectrum = false;
        loopOptions(options, MENU_TYPE_SUBMENU, "ORCA", index, false);
        if (reopenSpectrum) index = spectrumIndex;
#ifdef ORCA_COMPANION_AVAILABLE
        else if (reopen) index = companionIndex;
#endif
        else break;
    } while (interpreter_state <= 0 && !isSleeping && !isScreenOff);
#else
    runOrcaGames(0x05FF);
#endif
    returnToMenu = true;
}

void OrcaMenu::drawIcon(float scale) {
    clearIconArea();

    const int srcW = 36;
    const int srcH = 29;

    // Bruce ana menu referans boyutu ICON_SCALE_REFERENCE = 80px (scale=1.0 -> ~66px yatay genislik)
    int dstW = (int)(scale * 60.0f + 0.5f);
    int dstH = (int)(scale * 48.0f + 0.5f);
    if (dstW < 14) dstW = 14;
    if (dstH < 11) dstH = 11;

    // Sag on tarafa yayilan ekolokasyon yaylari (toplam ikon genisligini dengeli sekilde ortalar)
    int shiftX = (int)(scale * 5.0f + 0.5f);
    int startX = iconCenterX - dstW / 2 - shiftX;
    int startY = iconCenterY - dstH / 2;

    for (int dy = 0; dy < dstH; dy++) {
        int sy = (dy * srcH) / dstH;
        int dx = 0;
        while (dx < dstW) {
            int sx = (dx * srcW) / dstW;
            bool on = (pgm_read_byte(&kOrcaTabBody[sy * 5 + (sx >> 3)]) & (0x80 >> (sx & 7))) != 0;
            if (!on) {
                dx++;
                continue;
            }
            int runStart = dx;
            dx++;
            while (dx < dstW) {
                int nsx = (dx * srcW) / dstW;
                bool non = (pgm_read_byte(&kOrcaTabBody[sy * 5 + (nsx >> 3)]) & (0x80 >> (nsx & 7))) != 0;
                if (!non) break;
                dx++;
            }
            tft.fillRect(startX + runStart, startY + dy, dx - runStart, 1, bruceConfig.priColor);
        }
    }

    // Kontrast goz boslugu + piksel goz isiltisi (Carousel ve Grid gorunumlerinde temiz secilir)
    int eyeX = startX + (26 * dstW) / srcW;
    int eyeY = startY + (14 * dstH) / srcH;
    int eyeW = max(2, (3 * dstW) / srcW);
    int eyeH = max(2, (3 * dstH) / srcH);
    tft.fillRect(eyeX, eyeY, eyeW, eyeH, bruceConfig.bgColor);
    if (eyeW >= 3 && eyeH >= 3) {
        tft.fillRect(eyeX + eyeW - 1, eyeY, 1, 1, bruceConfig.priColor);
    }

    // Burun onunde iki kademeli sonar/ekolokasyon halkasi (TFT_eSPI drawArc: 0=alt, 90=sol, 180=ust, 270=sag)
    int noseX = startX + dstW + max(1, (int)(scale * 2.0f));
    int noseY = startY + (15 * dstH) / srcH;
    int arcThick = max(1, (int)(scale * 2.5f + 0.5f));
    int r1 = max(4, (int)(scale * 8.0f + 0.5f));
    int r2 = max(7, (int)(scale * 15.0f + 0.5f));

    tft.drawArc(noseX, noseY, r1 + arcThick, r1, 225, 315, bruceConfig.priColor, bruceConfig.bgColor);
    tft.drawArc(noseX, noseY, r2 + arcThick, r2, 225, 315, bruceConfig.priColor, bruceConfig.bgColor);
}
