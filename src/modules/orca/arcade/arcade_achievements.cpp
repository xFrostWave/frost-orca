#include "arcade_achievements.h"

#ifdef ORCA_COMPANION_AVAILABLE
namespace arcade {
// Bit positions are permanent, including when more games are added.
const Badge badges[badgeCount] = {
    {"First Splash", "Finish a game", 1},
    {"Arctic Regular", "Finish 25 games", 25},
    {"Ocean Veteran", "Finish 100 games", 100},
    {"Endless Tide", "Play for 60 minutes", 60},
    {"Twin Currents", "Finish Dash and Hunt", 2},
    {"First Frost", "Reach level 3", 3},
    {"Northern Glow", "Reach level 5", 5},
    {"Deep Current", "Reach level 10", 10},
    {"Frozen Legend", "Reach level 20", 20},
    {"Full Wardrobe", "Unlock all costumes", 7},
    {"Dash Rookie", "Dash score of 100", 100},
    {"Sonar Master", "Dash score of 500", 500},
    {"Feeding Frenzy", "Catch 5 in one Dash", 5},
    {"First Echo", "Hunt score of 100", 100},
    {"Echo Hunter", "Hunt score of 300", 300},
    {"Fish Whisperer", "Catch 50 across Hunt runs", 50},
    {"First Bite", "Land a fish in Fishing", 1},
    {"Tight Line", "Land a perfect catch", 1},
    {"Hat Trick", "Chain 3 perfect catches", 3},
    {"Master Angler", "Land 30 fish in Fishing", 30},
    {"Below Zero", "Dive to 100 m", 100},
    {"Ice Caves", "Dive to 250 m", 250},
    {"Midnight Zone", "Dive to 500 m", 500},
    {"Abyss Walker", "Dive to 1000 m", 1000},
    {"First Crack", "Break an ice block", 1},
    {"Chain Reaction", "Break 4 before a paddle hit", 4},
    {"Shatterstorm", "Reach an 8 block combo", 8},
    {"Ice Sculptor", "Break 150 blocks in total", 150},
    {"Open Water", "Pass a glacier", 1},
    {"Smooth Sailing", "Pass 5 without a near miss", 5},
    {"Polar Pilot", "Reach a 15 clean streak", 15},
    {"Voyager", "Pass 100 glaciers in total", 100},
};

uint64_t Progress::value(unsigned id) const {
    switch (id) {
    case 0: case 1: case 2: return stats.completedRuns;
    case 3: return stats.activePlayMs / 60000;
    case 4: return unsigned(stats.runsPerGame[Dash] != 0) + unsigned(stats.runsPerGame[Hunt] != 0);
    case 5: case 6: case 7: case 8: return level;
    case 9: return __builtin_popcount(skins & 0x7Fu);
    case 10: case 11: return scores.dash;
    case 12: return stats.bestFeats[Dash];
    case 13: case 14: return scores.hunt;
    case 15: return stats.lifetimeFeats[Hunt];
    case 16: case 19: return stats.lifetimeFeats[Fishing];
    case 17: case 18: return stats.bestFeats[Fishing];
    case 20: case 21: case 22: case 23: return stats.bestFeats[Dive];
    case 24: case 27: return stats.lifetimeFeats[Ice];
    case 25: case 26: return stats.bestFeats[Ice];
    case 28: case 31: return stats.lifetimeFeats[Drift];
    case 29: case 30: return stats.bestFeats[Drift];
    default: return 0;
    }
}

uint64_t Progress::earned() const {
    uint64_t mask = stats.achievementMask;
    for (unsigned i = 0; i < badgeCount; ++i)
        if (value(i) >= badges[i].target) mask |= 1ULL << i;
    return mask;
}

const char *BadgeNotices::update(uint32_t now, uint64_t earned, bool busy) {
    pending |= earned & ~seen & activeBadges;
    seen |= earned;
    if (busy) {
        showing = badgeCount;
        return nullptr;
    }
    if (showing < badgeCount && now - since >= 1500) showing = badgeCount;
    if (showing == badgeCount && pending) {
        showing = __builtin_ctzll(pending);
        pending &= pending - 1;
        since = now;
    }
    return showing < badgeCount ? badges[showing].name : nullptr;
}
} // namespace arcade
#endif
