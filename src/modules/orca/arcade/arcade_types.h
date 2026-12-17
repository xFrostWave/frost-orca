#pragma once
#include "../orca_companion.h"
#include <Arduino.h>
#include <globals.h>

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

namespace arcade {
// Stable storage indices. Menu order must never determine these values.
enum Game : uint8_t { Dash = 0, Hunt = 1, Fishing = 2, Dive = 3, Ice = 4, Drift = 5, GameCount = 6 };

struct RunResult {
    bool completed = false;
    uint32_t score = 0;
    uint32_t catches = 0;
    uint32_t elapsedMs = 0;
    uint32_t perfectCatches = 0, longestPerfect = 0;

    uint32_t blocksDestroyed = 0, longestCombo = 0;
    uint32_t glaciersPassed = 0, longestClean = 0;

    uint32_t xpScore(Game game) const {
        if (game == Fishing) return catches * 6 + perfectCatches * 3;
        if (game == Dive) return score / 15; // Score is depth in whole metres.
        if (game == Ice) return blocksDestroyed * 2;
        if (game == Drift) return glaciersPassed > UINT32_MAX / 2 ? UINT32_MAX : glaciersPassed * 2;
        return score;
    }
};

struct Scores {
    uint32_t dash = 0, hunt = 0;
    bool readable = true;
};

struct Outcome {
    bool newBest = false, saveFailed = false;
#ifdef ORCA_COMPANION_AVAILABLE
    orcaCompanion::ArcadeReward xp{};
    uint64_t badges = 0;
#endif
};
} // namespace arcade
