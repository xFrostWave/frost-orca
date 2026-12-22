#pragma once
#include "../orca_companion.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include "frost_ui.h"
#include "mascot.h"
#include <globals.h>
#include <memory>

namespace frostUI {
// One main-menu invocation owns the canvas. Nested Bruce menus never borrow it.
class DashboardView {
public:
    bool open();
    void close() { canvas.reset(); }
    void paint(const std::vector<Option> &entries, int index, bool redraw);
    void changeTheme();

private:
    std::unique_ptr<tft_sprite> canvas;
    Dashboard layout{};
    uint8_t skin = 0, level = 1, mood = 0, energy = 0;
    int first = 0, selected = -1, slide = 0;
    uint32_t movedAt = 0, lastFrame = 0, sampled = 0;
    uint32_t mascotSince = 0;
    MascotMode mode = MascotMode::Beacon;
    char clock[7] = {};
    Status status{"FROST // ORCA", nullptr, -1, false, false, false};
    bool saveError = false;

    void sampleStatus();
    void drawCompanion(const Palette &p);
    void drawMenu(const std::vector<Option> &entries, uint32_t now, const Palette &p);
};
} // namespace frostUI
#endif
