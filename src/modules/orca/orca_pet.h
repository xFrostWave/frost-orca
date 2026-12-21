#pragma once
#include "orca_companion.h"
#include <stddef.h>

#ifdef ORCA_COMPANION_AVAILABLE
namespace orcaCompanion {

enum class Effect : uint8_t { None, Boop, Byte, Sonar, SLEEP_BUBBLE, SLEEP_STRETCH, SLEEP_FLIP };

struct Animation {
    Effect effect = Effect::None;
    uint32_t started = 0;
    static constexpr uint32_t reactMs = 1120, sleepMs = 2000;
};

struct SleepCycle {
    Animation animation;
    uint32_t next = 0, paused = 0;
    uint32_t advance(uint32_t elapsed);
};

// XP, levels and costumes stay exclusively in the existing StateV1 records.
struct CareV1 {
    uint32_t interactions = 0;
    uint16_t version = 1;
    uint8_t mood = 50, energy = 60;
    uint32_t crc = 0;
};
static_assert(sizeof(CareV1) == 12 && offsetof(CareV1, crc) == 8, "Unexpected care layout");

struct PetSession {
    StateV1 stats;
    CareV1 care;
    Animation reaction;
    uint8_t choice = 0;
    bool costumes = false;

    PetSession();
    void tick(uint32_t ms);
    void interact(uint32_t ms);
    Feedback equip(uint8_t selected);
    bool checkpoint(uint32_t ms, bool leaving);

private:
    uint32_t lastAttempt = 0;
    bool careDirty = false, progressDirty = false, writable = true;
};

void refreshProgress(StateV1 &stats);
void drawSelector(uint32_t ms, const PetSession &pet, Mood mood, uint8_t selected, Feedback feedback);
void drawFrame(uint32_t elapsed, Mood mood, uint32_t swimTime, const Animation &animation);

} // namespace orcaCompanion
#endif
