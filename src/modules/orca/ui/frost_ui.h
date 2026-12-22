#pragma once
#include "dashboard_layout.h"
#include "frost_theme.h"
#include <stddef.h>

class tft_sprite;

namespace frostUI {
enum class Input { None, Next, Previous, Select, Back };
// Only for a loop that owns input. The Bruce hover callback must not consume presses.
Input pollInput();

struct Status {
    const char *title;
    const char *time; // HH:MM or nullptr
    int batteryPercent; // Negative when unavailable
    bool wifi, ble;
    bool usb = false;
};

// Caller owns the sprite. Draw using the built-in 6x8 font and ASCII labels.
void drawPanel(tft_sprite &g, Rect box, const Palette &p);
void label(tft_sprite &g, Rect box, const char *text, uint16_t color, int scale = 1);
void drawStatusBar(tft_sprite &g, const Dashboard &d, const Status &status, const Palette &p);
void drawMeter(tft_sprite &g, Rect box, int percent, const Palette &p, bool secondary = false);
void drawRow(tft_sprite &g, Rect box, const char *name, bool selected, const Palette &p,
             const uint8_t *icon = nullptr, int indent = 0);

// Probe once at asset selection time, outside rendering. No mount or file ownership.
bool findAsset(Theme theme, const char *leaf, char *path, size_t capacity);
} // namespace frostUI
