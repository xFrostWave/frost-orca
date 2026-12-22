#pragma once

namespace frostUI {
// Half-open pixel bounds. Zero-size zones are intentionally hidden.
struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    constexpr int right() const { return x + w; }
    constexpr int bottom() const { return y + h; }
    constexpr bool visible() const { return w > 0 && h > 0; }
};

struct Dashboard {
    Rect status, brand, clock, links, battery;
    Rect companion, level, mascot, mood, energy;
    Rect menu, favorites, list, quickSettings;
    int rows = 0;

    // Indices are relative to the visible window. Split any remainder across rows.
    constexpr Rect row(int index) const {
        if (index < 0 || index >= rows) return {};
        const int offset = index * list.h / rows;
        return {list.x, list.y + offset, list.w, (index + 1) * list.h / rows - offset};
    }
};

constexpr int clampSize(int n, int lo, int hi) { return n < lo ? lo : n > hi ? hi : n; }

// Below the minimum even a single menu row and the pinned action cannot fit.
constexpr Dashboard layoutFor(int width, int height) {
    Dashboard d{};
    if (width < 96 || height < 64) return d;
    const int bar = clampSize(height / 8, 14, 26);
    d.status = {0, 0, width, bar};
    d.battery = {width - 36, 0, 32, bar};
    int end = d.battery.x;
    if (width >= 176) {
        d.links = {end - 32, 0, 32, bar};
        end = d.links.x;
    }
    if (width >= 144) {
        d.clock = {end - 40, 0, 40, bar};
        end = d.clock.x;
    }
    d.brand = {4, 0, end - 4, bar};

    const int gap = clampSize(width / 80, 2, 6);
    const int y = bar + gap, h = height - y - gap;
    int left = gap;
    if (width >= 224 && height >= 120) {
        const int w = (width - 3 * gap) * 39 / 100;
        d.companion = {gap, y, w, h};
        const int x = gap + 5, inner = w - 10;
        d.level = {x, y + 4, inner, 12};
        d.mascot = {x, d.level.bottom(), inner, h - 44};
        d.mood = {x, d.mascot.bottom() + 2, inner, 10};
        d.energy = {x, d.mood.bottom() + 2, inner, 10};
        left = d.companion.right() + gap;
    }
    d.menu = {left, y, width - gap - left, h};
    const int x = left + 4, w = d.menu.w - 8;
    const int rowHeight = clampSize(height / 8, 14, 26);
    const int header = h >= 3 * rowHeight + 8 ? rowHeight - 2 : 0;
    d.favorites = {x, y + 4, w, header};
    d.quickSettings = {x, d.menu.bottom() - 4 - rowHeight, w, rowHeight};
    d.list = {x, d.favorites.bottom(), w, d.quickSettings.y - d.favorites.bottom()};
    d.rows = clampSize(d.list.h / rowHeight, 1, 12);
    return d;
}

Dashboard screenLayout();
} // namespace frostUI
