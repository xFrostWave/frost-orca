#include "arcade_stats.h"
#include "arcade_achievements.h"
#include <Preferences.h>
#ifdef ORCA_COMPANION_AVAILABLE
#include <esp_rom_crc.h>
#include <nvs.h>
#endif

namespace arcade {
namespace {
constexpr const char *scoreSpace = "orca_games";
constexpr const char *dashKey = "best_dash", *huntKey = "best_hunt";

#ifdef ORCA_COMPANION_AVAILABLE
bool readScore(nvs_handle_t h, const char *key, uint32_t &score) {
    const auto err = nvs_get_u32(h, key, &score);
    return err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND;
}
#endif

Scores ogLoadBestScores() {
    Scores scores;
#ifdef ORCA_COMPANION_AVAILABLE
    nvs_handle_t h;
    const auto err = nvs_open(scoreSpace, NVS_READONLY, &h);
    if (err == ESP_OK) {
        const bool a = readScore(h, dashKey, scores.dash);
        const bool b = readScore(h, huntKey, scores.hunt);
        scores.readable = a && b;
        nvs_close(h);
    } else scores.readable = err == ESP_ERR_NVS_NOT_FOUND;
#else
    Preferences prefs;
    if (prefs.begin(scoreSpace, true)) {
        scores.dash = prefs.getUInt(dashKey, 0);
        scores.hunt = prefs.getUInt(huntKey, 0);
        prefs.end();
    }
#endif
    return scores;
}

bool ogSaveBestScore(const char *key, uint32_t value) {
    Preferences prefs;
    if (!prefs.begin(scoreSpace, false)) return false;
    const bool ok = prefs.putUInt(key, value) == sizeof(value);
    prefs.end();
    return ok;
}

#ifdef ORCA_COMPANION_AVAILABLE
constexpr const char *statsSpace = "orca_stats";
constexpr const char *slots[2] = {"state_a", "state_b"};

uint32_t checksum(const StatsV1 &s) {
    return esp_rom_crc32_le(0, reinterpret_cast<const uint8_t *>(&s), offsetof(StatsV1, crc32));
}

bool readSlot(nvs_handle_t h, int slot, StatsV1 &s, bool &readOnly) {
    size_t size = 0;
    const auto err = nvs_get_blob(h, slots[slot], nullptr, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) return false;
    if (err != ESP_OK || size > sizeof(s)) {
        readOnly = true;
        return false;
    }
    if (size != sizeof(s)) return false;
    if (nvs_get_blob(h, slots[slot], &s, &size) != ESP_OK) {
        readOnly = true;
        return false;
    }
    if (s.magic != StatsV1{}.magic) return false;
    if (s.version > 1) readOnly = true;
    return s.version == 1 && s.size == sizeof(s) && s.crc32 == checksum(s);
}
#endif
} // namespace

#ifdef ORCA_COMPANION_AVAILABLE
void StatsStore::load() {
    *this = StatsStore{};
    nvs_handle_t h;
    const auto err = nvs_open(statsSpace, NVS_READONLY, &h);
    if (err != ESP_OK) {
        readOnly = err != ESP_ERR_NVS_NOT_FOUND;
        return;
    }
    for (int i = 0; i < 2; ++i) {
        StatsV1 candidate;
        if (readSlot(h, i, candidate, readOnly) &&
            (slot < 0 || int32_t(candidate.sequence - data.sequence) > 0)) {
            slot = i;
            data = candidate;
        }
    }
    nvs_close(h);
}

bool StatsStore::checkpoint(StatsV1 next) {
    if (readOnly) return false;
    const int dest = slot == 0 ? 1 : 0;
    next.sequence = data.sequence + 1;
    next.crc32 = checksum(next);
    nvs_handle_t h;
    if (nvs_open(statsSpace, NVS_READWRITE, &h) != ESP_OK) return false;
    StatsV1 check;
    const bool ok = nvs_set_blob(h, slots[dest], &next, sizeof(next)) == ESP_OK &&
                    nvs_commit(h) == ESP_OK && readSlot(h, dest, check, readOnly) &&
                    memcmp(&next, &check, sizeof(next)) == 0;
    nvs_close(h);
    if (ok) {
        slot = dest;
        data = next;
    } else readOnly = true; // Ambiguous commit. Reload on next Arcade entry.
    return ok;
}

uint64_t Session::unlocked() const {
    const auto &pet = orcaCompanion::state();
    return Progress{stats.data, best, pet.level, pet.unlockedSkins}.earned();
}

static void addCount(uint32_t &counter, uint32_t amount) {
    counter += amount > UINT32_MAX - counter ? UINT32_MAX - counter : amount;
}

void projectFeats(StatsV1 &s, Game game, const RunResult &r) {
    if (UINT64_MAX - s.activePlayMs < r.elapsedMs) s.activePlayMs = UINT64_MAX;
    else s.activePlayMs += r.elapsedMs;
    uint32_t total = r.catches, peak = r.catches;
    switch (game) {
    case Fishing: peak = r.longestPerfect; break;
    case Dive: total = peak = r.score; break;
    case Ice: total = r.blocksDestroyed; peak = r.longestCombo; break;
    case Drift: total = r.glaciersPassed; peak = r.longestClean; break;
    default: break;
    }
    addCount(s.lifetimeFeats[game], total);
    if (peak > s.bestFeats[game]) s.bestFeats[game] = peak;
    if (game >= Fishing && r.score > s.newGameBest[game - Fishing])
        s.newGameBest[game - Fishing] = r.score;
}
#endif

uint32_t Session::highScore(Game game) const {
#ifdef ORCA_COMPANION_AVAILABLE
    if (game >= Fishing) return stats.data.newGameBest[game - Fishing];
#endif
    return game == Dash ? best.dash : best.hunt;
}

void Session::load() {
    best = ogLoadBestScores();
#ifdef ORCA_COMPANION_AVAILABLE
    stats.load();
    orcaCompanion::state(); // Prime read-only cache before the first run.
#endif
}

// Sole Arcade checkpoint. Abandon, menu, viewer and replay input never save.
Outcome Session::finish(Game game, const RunResult &r) {
    Outcome result;
    if (!r.completed || game >= GameCount) return result;
#ifdef ORCA_COMPANION_AVAILABLE
    const uint64_t known = unlocked();
#endif
    if (game >= Fishing) {
        result.newBest = r.score > highScore(game);
    } else {
        uint32_t &high = game == Dash ? best.dash : best.hunt;
        if (!best.readable) result.saveFailed = true;
        else if (r.score > high) {
            if (ogSaveBestScore(game == Dash ? dashKey : huntKey, r.score)) {
                high = r.score;
                result.newBest = true;
            } else result.saveFailed = true;
        }
    }
#ifdef ORCA_COMPANION_AVAILABLE
    result.xp = orcaCompanion::awardArcadeXP(r.xpScore(game), result.newBest);
    result.saveFailed |= result.xp.saveFailed;
    StatsV1 next = stats.data;
    addCount(next.completedRuns, 1);
    addCount(next.runsPerGame[game], 1);
    projectFeats(next, game, r);
    const auto &pet = orcaCompanion::state();
    next.achievementMask = Progress{next, best, pet.level, pet.unlockedSkins}.earned();
    if (stats.checkpoint(next)) result.badges = next.achievementMask & ~known;
    else {
        if (game >= Fishing) result.newBest = false;
        result.saveFailed = true;
    }
#endif
    return result;
}
} // namespace arcade
