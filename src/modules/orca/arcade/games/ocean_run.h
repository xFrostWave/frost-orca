#pragma once
#include "../arcade_input.h"
#include "../arcade_render.h"

#ifdef ORCA_COMPANION_AVAILABLE
namespace arcade {
namespace ocean {
constexpr unsigned left = 1, action = 2, both = 3;
constexpr uint32_t frameMs = 32;

struct Controls {
    unsigned raw = 0, held = 0, tap = 0, candidate = 0;
    uint32_t changed = 0, since = 0, first = 0;
    bool chord = false;

    // Discrete actions commit only after release and the classification window.
    // Once the two pins overlap, suppress both until a full release.
    bool poll(unsigned pins, uint32_t now) {
        if (raw != pins) {
            raw = pins;
            changed = now;
        }
        if (pins == both || (pins && candidate && pins != candidate && now - first <= 60)) {
            chord = true;
            tap = candidate = 0;
        }
        if (now - changed >= 10 && held != raw) {
            held = raw;
            since = changed;
            if (!held) {
                if (chord || since - first >= 500) candidate = 0;
                chord = false;
            } else if (!chord) {
                if (candidate && held != candidate) {
                    candidate = 0;
                    chord = true;
                } else {
                    candidate = held;
                    first = since;
                }
            }
        }
        if (!pins && now - changed >= 10) chord = false;
        if (!held && !pins && !chord && candidate && now - first >= 60) {
            tap = candidate;
            candidate = 0;
        }
        return pins == both && held == both && now - since >= 350;
    }
    unsigned direction() const { return chord ? 0 : held; }
};

inline unsigned pins() {
    return (digitalRead(ORCA_GAME_BTN_EXIT) == LOW ? left : 0u) |
           (digitalRead(ORCA_GAME_BTN_ACT) == LOW ? action : 0u);
}

inline void text(tft_sprite &g, int x, int y, const char *s, uint16_t color, uint8_t align = TL_DATUM) {
    g.setTextDatum(align);
    g.setTextColor(color);
    g.drawString(s, x, y);
    g.setTextDatum(TL_DATUM);
}

// 16 characters per side. The centre label occupies x=115..204.
inline void footer(tft_sprite &g, const char *l, const char *r, uint16_t pri) {
    g.fillRect(0, 151, 320, 19, TFT_BLACK);
    g.setTextSize(1);
    text(g, 6, 157, l, TFT_WHITE);
    text(g, 160, 157, "BOTH:PAUSE/EXIT", 0x5BD1, TC_DATUM);
    text(g, 314, 157, r, pri, TR_DATUM);
}

inline void pausePanel(tft_sprite &g, uint16_t pri, uint32_t held) {
    g.fillRect(40, 41, 240, 87, TFT_BLACK);
    g.drawRect(40, 41, 240, 87, pri);
    g.setTextSize(2);
    text(g, 160, 50, "PAUSED", TFT_WHITE, TC_DATUM);
    g.setTextSize(1);
    text(g, 160, 75, "G14 RESUME | HOLD G0 2s EXIT", pri, TC_DATUM);
    text(g, 160, 94, "EXIT DISCARDS RUN", TFT_WHITE, TC_DATUM);
    g.drawRect(65, 111, 190, 6, ogDim(pri, 1));
    if (held >= 500) g.fillRect(66, 112, 1 + 187 * (held - 500) / 1500, 4, 0xF9CB);
    ogPush(g);
}

inline bool pause(tft_sprite &g, uint16_t pri) {
    pausePanel(g, pri, 0);
    waitNeutral();
    Controls c;
    uint32_t drawn = 0;
    for (;;) {
        previousMillis = millis();
        const uint32_t now = millis();
        c.poll(pins(), now);
        if (c.tap == action) {
            waitNeutral();
            return true;
        }
        c.tap = 0;
        const uint32_t held = c.direction() == left && c.raw == left ? now - c.since : 0;
        if (held >= 2000) {
            waitNeutral();
            return false;
        }
        if ((held >= 500 && held - drawn >= frameMs) || (drawn && held < 500)) {
            drawn = held >= 500 ? held : 0;
            pausePanel(g, pri, drawn);
        }
        delay(3);
    }
}

template<class World>
RunResult play(tft_sprite &g, uint16_t pri, const Session &session, Game game) {
    static_assert(sizeof(World) <= 512, "Ocean game workspace too large");
    World world;
    RunResult run;
    Controls input;
    OgArcadeHud hud(session, game);
    uint32_t last = millis(), frame = last;
    for (;;) {
        bool woke = false;
        ogKeepAwake(woke);
        const uint32_t now = millis();
        if (woke || input.poll(pins(), now)) {
            if (!woke && !pause(g, pri)) return {};
            input = {};
            last = frame = millis();
            continue;
        }
        if (now - frame < frameMs) {
            delay(1);
            continue;
        }
        frame = now;
        const uint32_t dt = now - last;
        last = now;
        run.elapsedMs += dt;
        world.step(run, input, dt > 64 ? 64 : dt);
        input.tap = 0;
        world.draw(g, run, hud.start.activeSkin, pri);
        world.hints(g, pri);
        hud.draw(g, run.elapsedMs, run, 0, pri, 0, world.oxygenBar());
        ogPush(g);
        if (run.completed) return run;
    }
}
} // namespace ocean
} // namespace arcade
#endif
