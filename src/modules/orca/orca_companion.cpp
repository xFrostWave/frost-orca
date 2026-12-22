#include "orca_pet.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include "core/settings.h"
#include "hal/power/gauge.h"
#include <atomic>
#include <driver/gpio.h>
#include <esp32-hal-periman.h>
#include <esp_rom_crc.h>
#include <globals.h>
#include <nvs.h>

namespace orcaCompanion {
// Order defines the stored bit positions in StateV1.
const CostumeInfo skins[CostumeCount] = {
    {1, "ALBINO"}, {3, "ARCTIC"}, {5, "AURORA"}, {8, "ABYSS"},
    {10, "NEON"}, {15, "GOLDEN"}, {20, "ECLIPSE"}
};
namespace {
constexpr uint32_t magic = 0x4F524341;
constexpr uint32_t maxXP = levelStartXP(maxLevel);
constexpr char spaceName[] = "orca_pet";
constexpr const char *keys[] = {"state_a", "state_b"};
StateV1 current{magic, 1, sizeof(StateV1), 0, 0, 1, 1, 0, 0};
bool loaded = false, readOnly = false;
int activeSlot = -1;

uint32_t checksum(const StateV1 &s) {
    return esp_rom_crc32_le(0, reinterpret_cast<const uint8_t *>(&s), offsetof(StateV1, crc32));
}

void normalize(StateV1 &s) {
    if (s.totalXP > maxXP) s.totalXP = maxXP;
    s.level = 1;
    while (s.level < maxLevel && s.totalXP >= levelStartXP(s.level + 1)) ++s.level;
    // A stale or corrupt selection must not grant access, even if its bit is set.
    if (s.activeSkin >= CostumeCount || !(s.unlockedSkins & (1u << s.activeSkin)) ||
        s.level < skins[s.activeSkin].level)
        s.activeSkin = Albino;
    s.unlockedSkins = 0;
    uint16_t bit = 1;
    for (const auto &skin : skins) {
        if (s.level >= skin.level) s.unlockedSkins |= bit;
        bit <<= 1;
    }
    s.crc32 = checksum(s);
}

// Use the NVS blob API to distinguish an absent key from a read failure.
bool readSlot(nvs_handle_t handle, int slot, StateV1 &out) {
    size_t size = 0;
    esp_err_t err = nvs_get_blob(handle, keys[slot], nullptr, &size);
    if (err == ESP_ERR_NVS_NOT_FOUND) return false;
    if (err != ESP_OK || size > sizeof(out)) {
        readOnly = true; // Preserve unfamiliar formats, including larger future records.
        return false;
    }
    if (size != sizeof(out)) return false;
    if (nvs_get_blob(handle, keys[slot], &out, &size) != ESP_OK) {
        readOnly = true;
        return false;
    }
    if (out.magic != magic || out.crc32 != checksum(out)) return false;
    if (out.version > 1) readOnly = true;
    return out.version == 1 && out.size == sizeof(out);
}

enum class Owner : uint8_t { Free, Legacy, Menu, Requested, Selector, Arcade };
enum class Gesture : uint8_t { Idle, Listening, Waking, Draining, Selecting };
std::atomic<Owner> owner{Owner::Free};
std::atomic<Gesture> gesture{Gesture::Idle};

// The IDF task drains queued clicks during ownership. Sample the same two
// active-low lines for immediate wake and precise hold/release timing.
bool nextDown() { return !gpio_get_level(GPIO_NUM_14); }
bool backDown() { return !gpio_get_level(GPIO_NUM_0); }
bool down() { return nextDown() || backDown(); }

// A USB charger without a data host can look like a floating battery divider.
// Keep confidence and the low-mood lockout in RAM across saver entries.
struct Power {
    Mood mood = Mood::Neutral;
    uint32_t sampled = 0, lowStart = 0;
    int lastMv = 0;
    uint8_t stable = 0;
    bool low = false, blocked = false;

    void reset(Mood next) {
        mood = next;
        stable = 0;
        lastMv = 0;
        low = false;
    }

    void update(uint32_t now, bool usb, int mv) {
        if (now - sampled > 10000) reset(Mood::Neutral);
        sampled = now;
        if (usb || mv < 3200 || mv > 4220) {
            reset(usb ? Mood::Powered : Mood::Neutral);
            return;
        }
        if (abs(mv - lastMv) > 100) reset(Mood::Neutral);
        lastMv = mv;
        if (stable < 3) ++stable;
        if (stable < 3) return;

        // Same GPIO4 divider calibration as gauge.cpp, using this validated sample.
        const int pct = constrain((mv - 3300) / 8, 0, 100);
        if (pct >= 38) blocked = false;
        if (pct < (low ? 38 : 35)) {
            if (!low) lowStart = now;
            low = true;
            if (now - lowStart >= 20000) blocked = true;
            if (blocked) mood = Mood::Neutral;
            else mood = pct <= (mood == Mood::Sleepy ? 18 : 15) ? Mood::Sleepy : Mood::Tired;
        } else {
            low = false;
            mood = pct >= (mood == Mood::Energetic ? 72 : 75) ? Mood::Energetic : Mood::Calm;
        }
    }

    void sample(uint32_t now) {
        const bool usb = hal_gauge_is_charging();
        update(now, usb, usb ? -1 : hal_gauge_get_millivolts());
    }

    bool begin() {
        reset(Mood::Neutral);
        // Initialize ADC calibration before rendering starts.
        if (hal_gauge_get_millivolts() <= 0) return false;
        sample(millis());
        return true;
    }
};
Power power;
} // namespace

const StateV1 &state() {
    if (loaded) return current;
    loaded = true;
    nvs_handle_t handle;
    const esp_err_t err = nvs_open(spaceName, NVS_READONLY, &handle);
    if (err == ESP_OK) {
        for (int slot = 0; slot < 2; ++slot) {
            StateV1 value{};
            if (!readSlot(handle, slot, value)) continue;
            if (activeSlot < 0 || static_cast<int32_t>(value.sequence - current.sequence) > 0) {
                current = value;
                activeSlot = slot;
            }
        }
        nvs_close(handle);
    } else if (err != ESP_ERR_NVS_NOT_FOUND) readOnly = true;
    normalize(current);
    return current;
}

// Explicit foreground checkpoints only. Opening, animating and waking never save.
bool save(const StateV1 &value) {
    state();
    if (readOnly) return false;
    StateV1 next = current;
    next.totalXP = value.totalXP;
    next.unlockedSkins = value.unlockedSkins;
    next.activeSkin = value.activeSkin;
    normalize(next);
    if (memcmp(&next, &current, sizeof(next)) == 0) return true;
    ++next.sequence;
    next.crc32 = checksum(next);
    nvs_handle_t handle;
    if (nvs_open(spaceName, NVS_READWRITE, &handle) != ESP_OK) return false;
    const int slot = activeSlot == 0 ? 1 : 0;
    StateV1 check{};
    const bool ok = nvs_set_blob(handle, keys[slot], &next, sizeof(next)) == ESP_OK &&
                    nvs_commit(handle) == ESP_OK && readSlot(handle, slot, check) &&
                    memcmp(&next, &check, sizeof(next)) == 0;
    nvs_close(handle);
    if (ok) {
        current = next;
        activeSlot = slot;
    }
    return ok;
}

const char *skinNameAtLevel(uint8_t level) {
    for (const auto &skin : skins) {
        if (level == skin.level) return skin.name;
    }
    return "";
}

ArcadeReward previewArcadeXP(const StateV1 &before, uint32_t score, bool newBest) {
    ArcadeReward result{0, before.totalXP, before.level, before.level, false, false, false};
    if (!score || before.totalXP >= maxXP) return result;

    // Divide first so even UINT32_MAX leaves room for both bonuses.
    uint32_t gain = 10u + score / 2u + (newBest ? 5u : 0u);
    if (gain > 50) gain = 50;
    if (gain > maxXP - before.totalXP) gain = maxXP - before.totalXP;

    StateV1 next = before;
    next.totalXP += gain;
    normalize(next);
    result.xpGained = gain;
    result.newTotalXP = next.totalXP;
    result.newLevel = next.level;
    result.leveledUp = next.level > before.level;
    result.newSkinUnlocked = (next.unlockedSkins & ~before.unlockedSkins) != 0;
    return result;
}

ArcadeReward awardArcadeXP(uint32_t score, bool newBest) {
    StateV1 next = state();
    const ArcadeReward result = previewArcadeXP(next, score, newBest);
    if (!result.xpGained) return result;
    next.totalXP = result.newTotalXP;
    if (!save(next)) return {0, current.totalXP, current.level, current.level, false, false, true};
    return result;
}

bool claimLegacySaver() {
    Owner expected = Owner::Free;
    if (owner.compare_exchange_strong(expected, Owner::Legacy)) return true;
    if (expected == Owner::Menu) owner.compare_exchange_strong(expected, Owner::Requested);
    return false;
}

void releaseLegacySaver() { owner.store(Owner::Free); }

bool acquireArcade() {
    Owner expected = Owner::Free;
    if (!owner.compare_exchange_strong(expected, Owner::Arcade)) return false;
    inputLock();
    gesture.store(Gesture::Selecting); // Consume IDF events while Arcade polls raw pins.
    previousMillis = millis();
    inputUnlock();
    return true;
}

void releaseArcade() {
    inputLock();
    previousMillis = millis();
    gesture.store(Gesture::Draining);
    inputUnlock();
    owner.store(Owner::Free);
}

MenuSession::MenuSession(bool eligible) {
    Owner expected = Owner::Free;
    owned = eligible && tftWidth == TFT_HEIGHT && tftHeight == TFT_WIDTH && !isWebUIActive &&
            owner.compare_exchange_strong(expected, Owner::Menu);
}

void MenuSession::leave() {
    if (!owned) return;
    owned = false;
    owner.store(Owner::Free);
}

// Before the input task starts, leave the skip gesture to the normal IDF drain.
bool bootSkipRequested() {
    if (!down()) return false;
    gesture.store(Gesture::Draining);
    consumeWakeGesture(false, false);
    return true;
}

// Wait for the IDF click window as well as pin release.
bool consumeWakeGesture(bool pending, bool buttonsIdle) {
    static uint32_t lastDown = 0;
    const Gesture g = gesture.load();
    if (g == Gesture::Idle) return false;
    const bool pressed = down();
    if (g == Gesture::Listening && (pressed || pending)) gesture.store(Gesture::Waking);
    if (g != Gesture::Draining || pressed) lastDown = millis();
    else if (buttonsIdle && !pending && millis() - lastDown >= 180) gesture.store(Gesture::Idle);
    return true;
}

namespace {
enum class Action { None, Next, Equip, Back };

// Ignore the hold used to enter the menu and any two-button chord until released.
struct SelectorKeys {
    enum Key { Released, Next, Back, Both };
    Key raw = Both, stable = Both;
    uint32_t changed = 0, pressedAt = 0;
    bool blocked = true, handled = false;

    Action poll(uint32_t now, bool next, bool back) {
        const Key key = next ? (back ? Both : Next) : (back ? Back : Released);
        if (key == Both || (key != Released && stable != Released && key != stable)) blocked = true;
        if (key != raw) {
            raw = key;
            changed = now;
        }
        if (now - changed < 20) return Action::None;
        if (stable != key) {
            const Key prior = stable;
            stable = key;
            if (key == Released) {
                const bool accept = !blocked && !handled;
                blocked = handled = false;
                if (!accept) return Action::None;
                if (prior == Back) return Action::Back;
                if (prior == Next) return changed - pressedAt >= 600 ? Action::Equip : Action::Next;
            } else pressedAt = changed;
        }
        if (!blocked && !handled && key == Next && now - pressedAt >= 600) {
            handled = true;
            return Action::Equip;
        }
        return Action::None;
    }
};

} // namespace

void refreshProgress(StateV1 &stats) { normalize(stats); }

void showSelector() {
    Owner expected = Owner::Free;
    if (tftWidth != TFT_HEIGHT || tftHeight != TFT_WIDTH ||
        !owner.compare_exchange_strong(expected, Owner::Selector))
        return;
    inputLock();
    gesture.store(Gesture::Selecting);
    inputUnlock();

    PetSession pet;
    uint8_t selected = pet.stats.activeSkin;
    bool adcReady = power.begin();
    SelectorKeys keys;
    Feedback feedback = Feedback::None;
    beginSelector();
    const uint32_t start = millis();
    uint32_t lastFrame = start - 40, messageAt = 0;
    while (!isSleeping && !isScreenOff && interpreter_state <= 0 && forceMenuOption < 0) {
        const uint32_t now = millis();
        previousMillis = now;
        const auto action = keys.poll(now, nextDown(), backDown());
        pet.tick(now - start);
        if (action == Action::Back) {
            if (!pet.costumes) break;
            pet.costumes = false;
            selected = pet.stats.activeSkin;
            feedback = Feedback::None;
        } else if (action == Action::Next) {
            if (pet.costumes) selected = (selected + 1) % CostumeCount;
            else pet.choice = (pet.choice + 1) % 4;
            feedback = Feedback::None;
        } else if (action == Action::Equip) {
            if (pet.costumes) feedback = pet.equip(selected);
            else if (pet.choice == 3) {
                pet.costumes = true;
                pet.reaction.effect = Effect::None;
            } else pet.interact(now - start);
            messageAt = now;
        } else if (now - messageAt >= 1100) feedback = Feedback::None;
        if (!pet.checkpoint(now - start, false)) {
            feedback = Feedback::SaveFailed;
            messageAt = now;
        }

        if (adcReady && now - power.sampled >= 5000) {
            if (perimanGetPinBus(ANALOG_BAT_PIN, ESP32_BUS_TYPE_ADC_ONESHOT)) power.sample(now);
            else {
                adcReady = false;
                power.reset(Mood::Neutral);
            }
        }
        if (action != Action::None || now - lastFrame >= 40) {
            lastFrame = now;
            drawSelector(now - start, pet, power.mood, selected, feedback);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (!pet.checkpoint(millis() - start, true) && !isSleeping && !isScreenOff) {
        drawSelector(millis() - start, pet, power.mood, selected, Feedback::SaveFailed);
        vTaskDelay(pdMS_TO_TICKS(700));
    }
    inputLock();
    previousMillis = millis();
    gesture.store(Gesture::Draining);
    inputUnlock();
    owner.store(Owner::Free);
}

bool MenuSession::showIfRequested(bool manual) {
    if (!owned || (!manual && owner.load() != Owner::Requested)) return false;
    // Finish the menu's select hold before arming wake. Leave the configured
    // automatic dimmer untouched, including when automatic sleep is disabled.
    if (manual) {
        const uint32_t start = millis();
        while (down() && millis() - start < 2000) vTaskDelay(pdMS_TO_TICKS(10));
    }
    const uint32_t timeout = bruceConfig.dimmerSet * 1000u;
    inputLock();
    const bool ready = (manual || (timeout && millis() - previousMillis >= timeout)) && !isSleeping && !isScreenOff &&
                       !dimmer && !AnyKeyPress && !down() && !isWebUIActive && forceMenuOption < 0 &&
                       interpreter_state <= 0 && gesture.load() == Gesture::Idle;
    if (ready) gesture.store(Gesture::Listening);
    inputUnlock();
    if (!ready) {
        previousMillis = millis();
        owner.store(Owner::Menu);
        return false;
    }

    const uint8_t skin = state().activeSkin;
    const bool adcReady = power.begin();
    setBrightness(max(1, int(bruceConfig.bright) / 3), false);
    beginScene(skin);
    SleepCycle cycle;
    const uint32_t start = millis();
    uint32_t lastFrame = start - 40;
    const auto canDraw = [manual] {
        return !AnyKeyPress && forceMenuOption < 0 && interpreter_state <= 0 && !isSleeping &&
               !isScreenOff && !isWebUIActive && (manual || bruceConfig.dimmerSet);
    };
    bool buttonWake = false;
    while (canDraw()) {
        if (gesture.load() == Gesture::Waking || down()) {
            buttonWake = true;
            break;
        }
        const uint32_t now = millis();
        if (adcReady && now - power.sampled >= 5000) {
            if (perimanGetPinBus(ANALOG_BAT_PIN, ESP32_BUS_TYPE_ADC_ONESHOT)) power.sample(now);
            else break;
        }
        if (now - lastFrame >= 40) {
            lastFrame = now;
            const uint32_t elapsed = now - start;
            const uint32_t swimTime = cycle.advance(elapsed);
            drawFrame(elapsed, power.mood, swimTime, cycle.animation);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    inputLock();
    gesture.store(Gesture::Draining);
    previousMillis = millis();
    inputUnlock();
    const uint32_t wakeStart = millis();
    if (buttonWake) {
        // Let the input task drain the same gesture while the Orca dives.
        // Use elapsed time so a slow display skips frames instead of delaying wake.
        uint32_t painted = 0;
        while (canDraw()) {
            const uint32_t frame = (millis() - wakeStart) / wakeFrameMs + 1;
            if (frame > wakeFrames) break;
            if (frame != painted) {
                drawWakeFrame(frame);
                painted = frame;
            }
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
    if (!isSleeping && !isScreenOff) {
        // Give the backlight a fresh low-to-PWM transition even at 100% duty.
        // The normal brightness curve has a nonzero minimum, even at 0%.
        ledcWrite(TFT_BL, 0);
        delay(3);
        setBrightness(bruceConfig.bright, false);
    }
    owner.store(Owner::Menu);
    return true;
}
} // namespace orcaCompanion
#endif
