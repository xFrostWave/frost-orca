#include "frost_theme.h"
#if defined(USE_TFT_ESPI)
#include <Preferences.h>

namespace frostUI {
namespace {
constexpr uint16_t rgb(uint32_t c) {
    return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F);
}
constexpr uint16_t ok = rgb(0x53F2BA), warn = rgb(0xFFCE66), error = rgb(0xFF627F);
constexpr Palette themes[] = {
    {"Arctic", rgb(0x040B14), rgb(0x0C1B29), rgb(0x477B94), rgb(0xE6F7FF), rgb(0x9ABACA),
     rgb(0x00E5FF), rgb(0x91CFFF), ok, warn, error},
    {"Aurora", rgb(0x080710), rgb(0x100D1B), rgb(0x77689E), rgb(0xF7F2FF), rgb(0xC3B6DE),
     rgb(0xA855F7), rgb(0x43F2DC), ok, warn, error},
    {"Crimson", rgb(0x10060C), rgb(0x210E19), rgb(0xA15C74), rgb(0xFFF4F6), rgb(0xDEB3C3),
     rgb(0xFF3B5C), rgb(0xFFA5B4), ok, warn, rgb(0xFF826D)},
    {"Toxic", rgb(0x040D08), rgb(0x0A1E13), rgb(0x4B845D), rgb(0xECFFF0), rgb(0xA0C5AD),
     rgb(0x39FF14), rgb(0xB2FF79), ok, warn, error},
    {"Albino", rgb(0x000000), rgb(0x101010), rgb(0x707070), rgb(0xFFFFFF), rgb(0xB8B8B8),
     rgb(0xFFFFFF), rgb(0xD8D8D8), rgb(0xFFFFFF), rgb(0xC8C8C8), rgb(0xA0A0A0)},
    {"Ember", rgb(0x100904), rgb(0x201509), rgb(0x946B45), rgb(0xFFF7E8), rgb(0xD7BFA8),
     rgb(0xFF8C00), rgb(0xFFCF74), ok, warn, error},
};
constexpr uint8_t count = static_cast<uint8_t>(Theme::Count);
static_assert(sizeof(themes) / sizeof(*themes) == count, "Missing Frost palette");
constexpr char storage[] = "orca_ui", key[] = "theme";
Theme active = Theme::Arctic;
bool loaded = false;
} // namespace

const Palette &palette(Theme id) {
    return themes[static_cast<uint8_t>(id < Theme::Count ? id : Theme::Arctic)];
}

Theme currentTheme() { return active; }

Theme loadTheme() {
    if (loaded) return active;
    Preferences prefs;
    if (prefs.begin(storage, true)) {
        const uint8_t index = prefs.getUChar(key, 0);
        prefs.end();
        if (index < count) active = static_cast<Theme>(index);
    }
    loaded = true;
    return active;
}

bool setTheme(Theme id) {
    if (id >= Theme::Count) return false;
    if (loadTheme() == id) return true;
    Preferences prefs;
    if (!prefs.begin(storage, false)) return false;
    const bool saved = prefs.putUChar(key, static_cast<uint8_t>(id)) == 1;
    prefs.end();
    if (saved) active = id;
    return saved;
}

bool cycleTheme() {
    return setTheme(static_cast<Theme>((static_cast<uint8_t>(loadTheme()) + 1) % count));
}
} // namespace frostUI
#endif
