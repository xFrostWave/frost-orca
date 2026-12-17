#include "arcade_input.h"
#include "core/powerSave.h"

namespace arcade {
InputOwner::InputOwner() : acquired(true) {
#ifdef ORCA_COMPANION_AVAILABLE
    acquired = orcaCompanion::acquireArcade();
#endif
    if (!acquired) return;
    pinMode(ORCA_GAME_BTN_EXIT, INPUT_PULLUP);
    pinMode(ORCA_GAME_BTN_ACT, INPUT_PULLUP);
    waitNeutral();
}

InputOwner::~InputOwner() {
    if (!acquired) return;
    waitNeutral();
#ifdef ORCA_COMPANION_AVAILABLE
    orcaCompanion::releaseArcade();
#endif
}

// Require both pins released together. Never pass a long hold on to the next screen.
void waitNeutral() {
    uint32_t last = millis();
    do {
        previousMillis = millis();
        if (!digitalRead(ORCA_GAME_BTN_ACT) || !digitalRead(ORCA_GAME_BTN_EXIT)) last = millis();
        delay(5);
    } while (millis() - last < 30);
    inputLock();
    EscPress = false;
    SelPress = false;
    PrevPress = false;
    NextPress = false;
    AnyKeyPress = false;
    inputUnlock();
}

void ogClearFlags() {
#ifndef ORCA_COMPANION_AVAILABLE
    EscPress = false;
    SelPress = false;
    PrevPress = false;
    NextPress = false;
#endif
}

void ogKeepAwake(bool &woke) {
    if (isSleeping || isScreenOff) {
        sleepModeOff();
        isSleeping = false;
        isScreenOff = false;
        waitNeutral();
        woke = true;
    }
    previousMillis = millis();
}

// Keep the same debouncer across page changes. A hold consumes its release.
NavEvent Navigation::poll(uint32_t now, bool next, bool previous, bool viewer) {
    const Key key = next ? (previous ? Both : Forward) : (previous ? Reverse : Up);
    if (key == Both || (key != Up && stable != Up && key != stable)) suppressed = true;
    if (key != raw) {
        changed = now;
        raw = key;
    }
    if (now - changed < 12) return NavEvent::None;
    if (key == Up) {
        const Key released = stable;
        const bool accept = !suppressed;
        stable = Up;
        suppressed = false;
        if (!accept) return NavEvent::None;
        const uint32_t duration = changed - pressed;
        if (released == Reverse) return duration >= 800 ? NavEvent::Back : NavEvent::Previous;
        if (released == Forward) return !viewer && duration >= 500 ? NavEvent::Open : NavEvent::Next;
    } else if (!suppressed) {
        if (stable != key) {
            stable = key;
            pressed = changed;
        }
        if (key == Reverse && now - pressed >= 800) {
            suppressed = true;
            return NavEvent::Back;
        }
        if (!viewer && key == Forward && now - pressed >= 500) {
            suppressed = true;
            return NavEvent::Open;
        }
    }
    return NavEvent::None;
}

int Navigation::progress(uint32_t now, bool viewer) const {
    if (suppressed || stable != raw || now - pressed < 100) return 0;
    if (stable == Reverse) return int((now - pressed) * 304 / 800);
    if (stable == Forward && !viewer) return int((now - pressed) * 304 / 500);
    return 0;
}

// Oyun ici anlik tepki: basma kenarinda (press-edge) true doner, b.stable basili tutma durumunu tutar
bool ogActBtnEdge(OgActBtn &b, uint32_t now) {
    bool r = (digitalRead(b.pin) == LOW);
    if (r != b.raw) {
        b.raw = r;
        b.t = now;
    }
    if ((now - b.t) > 18 && r != b.stable) {
        b.stable = r;
        if (r) return true;
    }
    return false;
}

// GPIO 0 kesintisiz basili kalma suresi (ms). Birakilinca 0'a doner.
uint32_t ogExitHeld(const OgActBtn &b, bool pressEdge, uint32_t &downAt, uint32_t now) {
    if (pressEdge) downAt = now;
    if (!b.stable) return 0;
    return now - downAt;
}
} // namespace arcade
