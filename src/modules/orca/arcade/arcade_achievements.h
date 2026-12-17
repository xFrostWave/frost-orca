#pragma once
#include "arcade_stats.h"

#ifdef ORCA_COMPANION_AVAILABLE
namespace arcade {
constexpr unsigned badgeCount = 32;
constexpr uint64_t activeBadges = (1ULL << badgeCount) - 1;

struct Badge {
    const char *name;
    const char *goal;
    uint32_t target;
};
extern const Badge badges[badgeCount];

struct Progress {
    const StatsV1 &stats;
    Scores scores;
    uint8_t level;
    uint16_t skins;
    uint64_t value(unsigned id) const;
    uint64_t earned() const;
};

// One bit per pending notice, with no duplicates or heap-backed queue.
struct BadgeNotices {
    uint64_t seen, pending = 0;
    uint32_t since = 0;
    unsigned showing = badgeCount;

    explicit BadgeNotices(uint64_t known) : seen(known) {}
    const char *update(uint32_t now, uint64_t earned, bool busy);
};
} // namespace arcade
#endif
