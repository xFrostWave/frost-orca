#include "dashboard.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include "orca_boot.h"

namespace frostUI {
void DashboardView::boot() {
    constexpr uint16_t obsidian = 0x0041; // #06080B
    constexpr uint32_t duration = 1480;
    const int w = tftWidth, h = tftHeight;
    if (orcaCompanion::bootSkipRequested() || w < 220 || h < 145 || !createCanvas()) return;
    auto &g = *canvas;
    const auto &p = palette();
    const int cx = w / 2, track = w - 64;
    const uint32_t start = millis();
    uint32_t previous = start - 33;
    while (!orcaCompanion::bootSkipRequested()) {
        const uint32_t now = millis(), elapsed = now - start;
        if (elapsed >= duration) break;
        if (now - previous < 33) {
            delay(3);
            continue;
        }
        previous = now;
        g.fillScreen(obsidian);
        for (int side : {-1, 1}) for (int edge : {-1, 1}) {
            const int x = side < 0 ? 9 : w - 10, y = edge < 0 ? 9 : h - 10;
            g.fillRect(x - (side > 0 ? 9 : 0), y, 10, 1, p.border);
            g.fillRect(x, y - (edge > 0 ? 9 : 0), 1, 10, p.border);
        }
        label(g, {cx - 78, 14, 156, 20}, "FROST // ORCA", p.text, 2);
        label(g, {cx - 6, 14, 24, 20}, "//", p.accent, 2);
        auto &grid = orcaGrid::curGrid;
        memset(grid, 0, sizeof(grid));
        stampChibiToGrid(grid, 0, 0, 1, true, uint8_t(elapsed / 37 + 18));
        const int rise = int(elapsed < 300 ? 300 - elapsed : 0);
        const int top = (h - 70) / 2 + rise * rise / 10000;
        for (int y = 0; y < 29; ++y) for (int x = 0; x < 36; ++x) {
            if (grid[y][x]) g.fillRect(cx - 36 + 2*x, top + 2*y, 2, 2,
                grid[y][x] == 1 ? Palette::orcaBody : p.accent == TFT_WHITE ? p.muted : p.accent);
        }
        const int progress = min(1320u, unsigned(elapsed));
        g.fillRect(32, h - 42, track, 2, p.border);
        g.fillRect(32, h - 42, 1 + (track - 1) * progress / 1320, 2, p.accent);
        constexpr const char *steps[] = {"NVS", "DISPLAY", "RADIO", "READY"};
        for (int i = 0; i < 4; ++i) {
            const int x = 32 + i * (track - 42) / 3;
            const auto color = progress >= i * 440 ? p.accent : p.muted;
            g.fillRect(x, h - 35, 1, 4, color);
            label(g, {x, h - 28, 42, 10}, steps[i], color);
        }
        g.nativeSprite()->pushSprite(0, 0);
    }
    close();
    previousMillis = millis();
}
} // namespace frostUI
#endif
