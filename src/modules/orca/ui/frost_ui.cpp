#include "frost_ui.h"
#if defined(USE_TFT_ESPI)
#include <globals.h>
#include <stdio.h>
#include <string.h>

namespace frostUI {
namespace {
constexpr auto target = layoutFor(320, 170);
static_assert(target.companion.w == 120 && target.rows == 4, "Check dashboard proportions");
static_assert(target.row(target.rows - 1).bottom() == target.quickSettings.y, "Pinned row overlap");
static_assert(!layoutFor(160, 128).companion.visible() && layoutFor(96, 64).rows == 1, "Compact layout");
static_assert(Palette::orcaBody == TFT_WHITE, "Albino mask must remain white");

constexpr bool fits(int w, int h) {
    const auto d = layoutFor(w, h);
    if (d.status.bottom() > d.menu.y || d.menu.right() > w || d.menu.bottom() > h ||
        d.favorites.bottom() != d.list.y || d.list.bottom() != d.quickSettings.y ||
        d.quickSettings.bottom() > d.menu.bottom() || d.rows < 1) return false;
    if (d.companion.visible() &&
        (d.companion.right() > d.menu.x || d.energy.bottom() > d.companion.bottom() ||
         d.mascot.w < 36 || d.mascot.h < 37)) return false;
    for (int i = 0; i < d.rows; ++i) {
        if (d.row(i).h < 10 || d.row(i).bottom() > d.quickSettings.y) return false;
    }
    return true;
}
static_assert(fits(96, 64) && fits(160, 80) && fits(170, 320) && fits(224, 120) &&
              fits(240, 135) && fits(320, 170) && fits(480, 320), "Invalid dashboard zones");
} // namespace

// The sprite wrapper exposes the const char* font-1 path. Bound text before drawing
// to keep long labels inside their cell without changing the sprite viewport.
void label(tft_sprite &g, Rect r, const char *s, uint16_t color, int scale) {
    if (!s || scale < 1 || r.h < 8 * scale || r.w < 6 * scale) return;
    char text[48];
    const int limit = clampSize(r.w / (6 * scale), 1, sizeof(text) - 1);
    int n = 0;
    while (n < limit && s[n]) {
        text[n] = s[n] >= 32 && s[n] <= 126 ? s[n] : '?';
        ++n;
    }
    text[n] = 0;
    g.setTextDatum(TL_DATUM);
    g.setTextSize(scale);
    g.setTextColor(color);
    g.drawString(text, r.x, r.y + (r.h - 8 * scale) / 2, 1);
}

Dashboard screenLayout() { return layoutFor(tftWidth, tftHeight); }

Input pollInput() {
    if (check(EscPress)) return Input::Back;
    if (check(SelPress)) return Input::Select;
    if (check(PrevPress)) return Input::Previous;
    if (check(NextPress)) return Input::Next;
    return Input::None;
}

void drawPanel(tft_sprite &g, Rect box, const Palette &p) {
    if (!box.visible()) return;
    const int radius = clampSize((box.w < box.h ? box.w : box.h) / 4, 0, 6);
    g.fillRoundRect(box.x, box.y, box.w, box.h, radius, p.surface);
    g.drawRoundRect(box.x, box.y, box.w, box.h, radius, p.border);
}

void drawStatusBar(tft_sprite &g, const Dashboard &d, const Status &s, const Palette &p) {
    if (!d.status.visible()) return;
    g.fillRect(d.status.x, d.status.y, d.status.w, d.status.h, p.surface);
    g.fillRect(d.status.x, d.status.bottom() - 1, d.status.w, 1, p.border);
    label(g, d.brand, s.title, p.text, d.brand.w >= 156 && d.brand.h >= 18 ? 2 : 1);
    label(g, d.clock, s.time ? s.time : "--:--", p.secondary);
    if (d.links.visible()) {
        // Letter and underline remain legible without color in Albino.
        for (int i = 0; i < 2; ++i) {
            const bool on = i ? s.ble : s.wifi;
            const int x = d.links.x + 2 + i * 14;
            label(g, {x, d.links.y, 6, d.links.h}, i ? "B" : "W", on ? p.ok : p.muted);
            if (on) g.fillRect(x, d.links.bottom() - 3, 6, 1, p.ok);
        }
    }
    char value[5] = "--%";
    if (s.batteryPercent >= 0)
        snprintf(value, sizeof(value), "%u%%", unsigned(clampSize(s.batteryPercent, 0, 100)));
    const int pct = s.batteryPercent;
    if (s.usb) label(g, d.battery, "USB", p.accent);
    else label(g, d.battery, value, pct < 0 ? p.muted : pct <= 10 ? p.error : pct <= 20 ? p.warn : p.text);
}

void drawMeter(tft_sprite &g, Rect box, int percent, const Palette &p, bool secondary) {
    if (!box.visible()) return;
    const int fill = box.w * clampSize(percent, 0, 100) / 100;
    if (fill) g.fillRect(box.x, box.y, fill, box.h, secondary ? p.secondary : p.accent);
    if (fill < box.w) g.fillRect(box.x + fill, box.y, box.w - fill, box.h, p.background);
}

void drawRow(tft_sprite &g, Rect box, const char *name, bool selected, const Palette &p,
             const uint8_t *icon, int indent) {
    if (!box.visible()) return;
    g.fillRect(box.x, box.y, box.w, box.h, p.surface);
    if (selected && box.w >= 8 && box.h >= 8)
        g.fillRoundRect(box.x, box.y, box.w, box.h - 1, 3, p.accent);
    const uint16_t fg = selected ? p.background : p.text;
    if (icon) {
        const int scale = box.h >= 19 ? 2 : 1;
        const int y = box.y + (box.h - 8 * scale) / 2;
        for (int row = 0; row < 8; ++row)
            for (int bit = 0; bit < 8; ++bit)
                if (icon[row] & (0x80 >> bit))
                    g.fillRect(box.x + 5 + bit * scale, y + row * scale, scale, scale,
                               selected ? fg : p.accent);
        indent += 8 * scale + 6;
    }
    const Rect text{box.x + 5 + indent, box.y, box.w - 10 - indent, box.h};
    const bool large = icon && text.h >= 18 && int(strlen(name)) * 12 <= text.w;
    label(g, text, name, fg, large ? 2 : 1);
}

bool findAsset(Theme theme, const char *leaf, char *path, size_t capacity) {
    if (!path || !capacity) return false;
    path[0] = 0;
    if (theme >= Theme::Count || !leaf || !*leaf || *leaf == '.' || strpbrk(leaf, "/\\:")) return false;
    const int n = snprintf(path, capacity, "/orca/ui/%s/%s", palette(theme).name, leaf);
    if (n > 0 && size_t(n) < capacity && LittleFS.exists(path)) return true;
    path[0] = 0;
    return false;
}
} // namespace frostUI
#endif
