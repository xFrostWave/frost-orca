#pragma once
#include "arcade_types.h"

namespace arcade {
struct InputOwner {
    bool acquired;
    InputOwner();
    ~InputOwner();
    InputOwner(const InputOwner &) = delete;
    InputOwner &operator=(const InputOwner &) = delete;
};
void ogClearFlags();
void ogKeepAwake(bool &woke);
void waitNeutral();

enum class NavEvent { None, Next, Previous, Open, Back };
struct Navigation {
    enum Key { Up, Forward, Reverse, Both };
    Key raw = Up, stable = Up;
    bool suppressed = false;
    uint32_t changed = 0, pressed = 0;

    NavEvent poll(uint32_t now, bool next, bool previous, bool viewer);
    int progress(uint32_t now, bool viewer) const;
};

struct OgActBtn {
    uint8_t pin;
    bool stable;
    bool raw;
    uint32_t t;
};
bool ogActBtnEdge(OgActBtn &b, uint32_t now);
uint32_t ogExitHeld(const OgActBtn &b, bool pressEdge, uint32_t &downAt, uint32_t now);
} // namespace arcade
