#pragma once
#include <stdint.h>

namespace frostUI {
// Append only: these values are the persisted theme IDs.
enum class Theme : uint8_t { Arctic, Aurora, Crimson, Toxic, Albino, Ember, Count };

struct Palette {
    const char *name;
    uint16_t background, surface, border, text, muted, accent, secondary, ok, warn, error;
    static constexpr uint16_t orcaBody = 0xFFFF; // Never derive the body mask from an accent.
};

// Load once on dashboard entry, after NVS setup. Getters never perform I/O.
Theme loadTheme();
Theme currentTheme();
const Palette &palette(Theme id);
inline const Palette &palette() { return palette(currentTheme()); }
// Explicit user actions only. A failed write leaves the active theme unchanged.
bool setTheme(Theme id);
bool cycleTheme();

// Bruce saves the entire configuration even when only brightness changes.
// Keep the user's native colors separate from the display-only Frost overlay.
struct BruceColors {
    uint16_t primary, secondary, background;
};
BruceColors colorsForStorage(BruceColors live);
void rememberBruceColors(BruceColors chosen);
} // namespace frostUI
