#pragma once
#include "../orca_companion.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include "frost_ui.h"
#include "mascot.h"
#include "module_list.h"
#include <globals.h>
#include <memory>

namespace frostUI {
// One main-menu invocation owns the canvas. Nested Bruce menus never borrow it.
class DashboardView {
public:
    void boot();
    bool open();
    void close() { canvas.reset(); }
    bool ready() const { return bool(canvas); }
    void paint(const std::vector<Option> &entries, int index, bool redraw);
    void prepare(std::vector<Option> &entries);
    void beforeLaunch(const Option &item);
    // Return a real Bruce option index for a Recent launch, or -1 for Back.
    int quickSettings(std::vector<Option> &entries, orcaCompanion::MenuSession &idle);

private:
    struct ReleaseSprite {
        void operator()(tft_sprite *sprite) const;
    };
    std::unique_ptr<tft_sprite, ReleaseSprite> canvas;
    bool createCanvas();
    void syncBacklight(bool force = false);
    int brightness = -1;
    Dashboard layout{};
    uint8_t skin = 0, level = 1, mood = 0, energy = 0;
    int first = 0, selected = -1, slide = 0;
    uint32_t movedAt = 0, lastFrame = 0, sampled = 0;
    uint32_t mascotSince = 0;
    MascotMode mode = MascotMode::Beacon;
    char clock[7] = {};
    Status status{"FROST // ORCA", nullptr, -1, false, false, false};
    Favorites favorites;
    Recent recent;
    enum class Page { Main, Quick, Stars, History, Info, Inbox };
    Page page = Page::Main;
    int cursor = 0;
    bool fsMounted = false, sdMounted = false;
    bool toastShown = false;
    void drawInbox(const Palette &p);

    static uint8_t moduleId(const Option &item);
    void sortModules(std::vector<Option> &entries);
    int pageCount(const std::vector<Option> &entries) const;
    void drawSettings(const std::vector<Option> &entries, const Palette &p);
    void drawStar(Rect box, bool active, const Palette &p);

    void sampleStatus();
    void drawCompanion(const Palette &p);
    void drawMenu(const std::vector<Option> &entries, uint32_t now, const Palette &p);
};
} // namespace frostUI
#endif
