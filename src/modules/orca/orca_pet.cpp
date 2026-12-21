#include "orca_pet.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include <Preferences.h>
#include <esp_random.h>
#include <esp_rom_crc.h>

namespace orcaCompanion {
namespace {
constexpr char careKey[] = "care_v1";
uint32_t checksum(const CareV1 &care) {
    return esp_rom_crc32_le(0, reinterpret_cast<const uint8_t *>(&care), offsetof(CareV1, crc));
}

uint8_t adjust(int value) { return value < 0 ? 0 : value > 100 ? 100 : value; }
} // namespace

PetSession::PetSession() : stats(state()) {
    Preferences prefs;
    if (!prefs.begin("orca_pet", true)) return; // First visit may have no namespace.
    if (prefs.isKey(careKey)) {
        CareV1 saved;
        writable = prefs.getBytesLength(careKey) == sizeof(saved) &&
                   prefs.getBytes(careKey, &saved, sizeof(saved)) == sizeof(saved);
        if (writable && saved.crc == checksum(saved)) {
            writable = saved.version == 1;
            if (writable && saved.mood <= 100 && saved.energy <= 100) care = saved;
        }
    }
    prefs.end();
}

void PetSession::tick(uint32_t ms) {
    if (ms - reaction.started >= Animation::reactMs) reaction.effect = Effect::None;
}

void PetSession::interact(uint32_t ms) {
    // SelectorKeys emits a single activation per hold, even on fast repeats.
    unsigned gain = 0;
    if (choice == 0) {
        reaction = {Effect::Boop, ms};
        care.mood = adjust(care.mood + 15);
    } else if (choice == 1) {
        reaction = {Effect::Byte, ms};
        care.energy = adjust(care.energy + 20);
        gain = 2;
    } else {
        reaction = {Effect::Sonar, ms};
        care.energy = adjust(care.energy - 8);
        // A round of play spends a little attention as well as energy.
        care.mood = adjust(care.mood - 3);
        gain = 1;
    }
    if (care.interactions != UINT32_MAX) ++care.interactions;
    careDirty = true;
    if (gain && stats.level < maxLevel) {
        stats.totalXP += gain;
        refreshProgress(stats);
        progressDirty = true;
    }
}

Feedback PetSession::equip(uint8_t selected) {
    if (selected >= CostumeCount || !(stats.unlockedSkins & (1u << selected))) return Feedback::Locked;
    if (selected == stats.activeSkin) return Feedback::AlreadyActive;
    stats.activeSkin = selected;
    progressDirty = true;
    return Feedback::Equipped;
}

bool PetSession::checkpoint(uint32_t ms, bool leaving) {
    if (!careDirty && !progressDirty) return true;
    if (!leaving && ms - lastAttempt < 45000) return true;
    lastAttempt = ms;
    if (progressDirty) {
        if (!save(stats)) return false;
        stats = state();
        progressDirty = false;
    }
    if (careDirty && writable) {
        Preferences prefs;
        if (!prefs.begin("orca_pet", false)) return false;
        care.crc = checksum(care);
        careDirty = prefs.putBytes(careKey, &care, sizeof(care)) != sizeof(care);
        prefs.end();
    }
    return !careDirty;
}

// Suspend the normal swim clock during each interlude, including mid-leap.
uint32_t SleepCycle::advance(uint32_t elapsed) {
    if (!next) next = 8000 + esp_random() % 10001;
    const uint32_t age = elapsed - animation.started;
    if (animation.effect != Effect::None) {
        if (age < Animation::sleepMs) return animation.started - paused;
        paused += age;
        animation.effect = Effect::None;
    }
    if (age >= next) {
        constexpr Effect choices[] = {Effect::SLEEP_BUBBLE, Effect::SLEEP_STRETCH, Effect::SLEEP_FLIP};
        animation = {choices[esp_random() % 3], elapsed};
        next = 8000 + esp_random() % 10001;
    }
    return elapsed - paused;
}

} // namespace orcaCompanion
#endif
