#pragma once
#include "arcade_types.h"
#include <stddef.h>

namespace arcade {
#ifdef ORCA_COMPANION_AVAILABLE
struct StatsV1 {
    uint32_t magic = 0x4F535441;
    uint16_t version = 1, size = 128;
    uint32_t sequence = 0, completedRuns = 0;
    uint64_t activePlayMs = 0, achievementMask = 0;
    uint32_t runsPerGame[GameCount]{};
    uint32_t newGameBest[4]{};
    uint32_t lifetimeFeats[GameCount]{};
    uint32_t bestFeats[GameCount]{};
    uint32_t reserved = 0, crc32 = 0;
};
static_assert(sizeof(StatsV1) == 128 && offsetof(StatsV1, magic) == 0 &&
              offsetof(StatsV1, version) == 4 && offsetof(StatsV1, size) == 6 &&
              offsetof(StatsV1, sequence) == 8 && offsetof(StatsV1, completedRuns) == 12 &&
              offsetof(StatsV1, activePlayMs) == 16 && offsetof(StatsV1, achievementMask) == 24 &&
              offsetof(StatsV1, runsPerGame) == 32 && offsetof(StatsV1, newGameBest) == 56 &&
              offsetof(StatsV1, lifetimeFeats) == 72 && offsetof(StatsV1, bestFeats) == 96 &&
              offsetof(StatsV1, reserved) == 120 && offsetof(StatsV1, crc32) == 124,
              "orca_stats v1 layout changed");

void projectFeats(StatsV1 &stats, Game game, const RunResult &run);

struct StatsStore {
    StatsV1 data{};
    int slot = -1;
    bool readOnly = false;

    void load();
    bool checkpoint(StatsV1 next);
};
#endif

struct Session {
    Scores best{};
#ifdef ORCA_COMPANION_AVAILABLE
    StatsStore stats{};
    uint64_t unlocked() const;
#endif
    uint32_t highScore(Game game) const;
    void load();
    Outcome finish(Game game, const RunResult &result);
};

RunResult ogPlaySonarDash(tft_sprite &g, uint16_t pri, const Session &session);
RunResult ogPlayEcholocationHunt(tft_sprite &g, uint16_t pri, const Session &session);
RunResult playFishing(tft_sprite &g, uint16_t pri, const Session &session);
RunResult playDive(tft_sprite &g, uint16_t pri, const Session &session);
RunResult playIce(tft_sprite &g, uint16_t pri, const Session &session);
RunResult playDrift(tft_sprite &g, uint16_t pri, const Session &session);
} // namespace arcade
