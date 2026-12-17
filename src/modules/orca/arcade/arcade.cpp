#include "arcade.h"
#include "arcade_input.h"
#include "arcade_render.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#endif

namespace arcade {
namespace {
struct OgCanvas {
    tft_sprite g;
    OgCanvas() : g(&tft) {}
    bool create() {
#ifdef ORCA_COMPANION_AVAILABLE
        g.nativeSprite()->setAttribute(PSRAM_ENABLE, true);
#endif
        for (int depth = 16; depth >= 8; depth /= 2) {
#ifdef ORCA_COMPANION_AVAILABLE
            const size_t bytes = (OG_SCREEN_W * OG_SCREEN_H + 1) * (depth / 8);
            if (heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) < bytes) continue;
#endif
            g.setColorDepth(depth);
            void *pixels = g.createSprite(OG_SCREEN_W, OG_SCREEN_H);
            if (!pixels) continue;
#ifdef ORCA_COMPANION_AVAILABLE
            if (!esp_ptr_external_ram(pixels)) {
                g.deleteSprite();
                continue;
            }
#endif
            return true;
        }
        return false;
    }
    ~OgCanvas() { g.deleteSprite(); }
};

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

void play(tft_sprite &g, Session &session, Game game, uint16_t pri) {
    using Player = RunResult (*)(tft_sprite &, uint16_t, const Session &);
    struct Entry { const char *name; Player play; };
    static const Entry games[] = {
        {"SONAR DASH", ogPlaySonarDash}, {"ECHOLOCATION HUNT", ogPlayEcholocationHunt},
#ifdef ORCA_COMPANION_AVAILABLE
        {"ORCA FISHING", playFishing}, {"DEEP DIVE", playDive},
        {"ICE BREAKER", playIce}, {"POLAR DRIFT", playDrift},
#endif
    };
    do {
        g.setTextSize(1);
        g.setTextDatum(TL_DATUM);
        const RunResult run = games[game].play(g, pri, session);
        if (!run.completed) return;
        const Outcome result = session.finish(game, run);
        if (!ogGameOverModal(g, games[game].name, run.score,
                             session.highScore(game), result, pri)) return;
    } while (true);
}

void browse(tft_sprite &g, Session &session, uint16_t pri) {
#ifdef ORCA_COMPANION_AVAILABLE
    constexpr unsigned cardCount = GameCount + 2;
#else
    constexpr unsigned cardCount = 2;
#endif
    unsigned selected = 0, page = 0;
    bool viewer = false, redraw = true;
    Navigation keys;
    uint32_t painted = 0;
    int oldWidth = 0;
    for (;;) {
        if (redraw) {
#ifdef ORCA_COMPANION_AVAILABLE
            if (viewer) drawViewer(g, session, selected == GameCount + 1, page, pri);
            else
#endif
                drawMenu(g, session, selected, pri);
            oldWidth = 0;
            redraw = false;
        }
        bool woke = false;
        ogKeepAwake(woke);
        if (woke) {
            keys = {};
            redraw = true;
            continue;
        }
        ogClearFlags();
        const auto now = millis();
        const auto event = keys.poll(now, !digitalRead(ORCA_GAME_BTN_ACT), !digitalRead(ORCA_GAME_BTN_EXIT), viewer);
        if (event == NavEvent::None) {
            const int width = keys.progress(now, viewer);
            if (width != oldWidth && (!width || now - painted >= 32)) {
                ogHLine(g, 8, 149, 304, TFT_BLACK);
                ogHLine(g, 8, 149, width, pri);
                ogPush(g);
                oldWidth = width;
                painted = now;
            }
            delay(3);
            continue;
        }
        redraw = true;
        if (event == NavEvent::Back) {
            if (!viewer) return;
            viewer = false;
        } else if (event == NavEvent::Open) {
            if (selected < GameCount) {
                waitNeutral();
                play(g, session, static_cast<Game>(selected), pri);
                waitNeutral();
                keys = {};
            } else {
                viewer = true;
                page = 0;
            }
        } else {
            unsigned count = cardCount;
#ifdef ORCA_COMPANION_AVAILABLE
            if (viewer) count = selected == GameCount + 1 ? badgeCount : 3u;
#endif
            unsigned &index = viewer ? page : selected;
            index = (index + (event == NavEvent::Next ? 1 : count - 1)) % count;
        }
    }
}
} // namespace

void start(uint16_t pri) {
    InputOwner input;
    if (!input.acquired) return;
    OgCanvas canvas;
    if (!canvas.create()) ogShowNoMemory(pri);
    else {
        Session session;
        session.load();
        browse(canvas.g, session, pri);
    }
    returnToMenu = true;
    tft.setTextDatum(TL_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.fillScreen(TFT_BLACK);
    previousMillis = millis();
}
} // namespace arcade

void runOrcaGames(uint16_t priColor) { arcade::start(priColor); }
