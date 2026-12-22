#include "dashboard.h"
#include "orca_notify.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include "../orca_pet.h"
#include "core/display.h"
#include "core/main_menu.h"
#include "core/settings.h"
#include "hal/bright/bright.h"
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <new>

namespace frostUI {
namespace {
// Eight MSB-first rows per icon. Match the stable Bruce entry names rather
// than menu indices, which move when a user hides modules.
struct Icon {
    const char *name;
    uint8_t bits[8];
};
constexpr Icon icons[] = {
    {"WiFi",           {0x00,0x7e,0x81,0x3c,0x42,0x18,0x00,0x18}},
    {"ORCA",           {0x08,0x0c,0x1e,0xbf,0x7d,0x3f,0x16,0x00}},
    {"BLE",            {0x10,0x58,0x34,0x18,0x18,0x34,0x58,0x10}},
    {"RF",             {0x00,0x24,0x42,0x99,0x99,0x42,0x24,0x00}},
    {"NRF24",          {0x24,0x7e,0x42,0xdb,0xdb,0x42,0x7e,0x24}},
    {"LoRa",           {0x42,0xa5,0x99,0x18,0x18,0x24,0x24,0x42}},
    {"FM",             {0x06,0x18,0x7e,0x81,0xbd,0x81,0xb5,0x7e}},
    {"IR",             {0x0e,0x01,0x0d,0x00,0x30,0x68,0xd0,0x60}},
    {"Ethernet",       {0x7e,0x42,0x7e,0x18,0xff,0x42,0xe7,0xa5}},
    {"GPS",            {0x3c,0x42,0x99,0x99,0x42,0x24,0x18,0x18}},
    {"RFID",           {0x00,0x7e,0x81,0xff,0x81,0xb1,0x7e,0x00}},
    {"Files",          {0x00,0x70,0x8e,0x81,0xff,0x81,0x81,0x7e}},
    {"JS Interpreter", {0x00,0x08,0x2a,0x49,0x91,0x52,0x14,0x00}},
    {"Clock",          {0x3c,0x42,0x91,0x91,0x8d,0x81,0x42,0x3c}},
    {"Others",         {0x00,0x66,0x66,0x00,0x00,0x66,0x66,0x00}},
    {"Wire Tools",     {0x24,0x24,0x7e,0x42,0x3c,0x18,0x18,0x0f}},
    {"Config",         {0x18,0x7e,0x66,0xc3,0xc3,0x66,0x7e,0x18}},
};
constexpr uint8_t generic[] = {0,0x7e,0x42,0x5a,0x5a,0x42,0x7e,0};

const uint8_t *iconFor(const char *name) {
    for (const auto &icon : icons)
        if (!strcmp(name, icon.name)) return icon.bits;
    return generic;
}

// Bruce passes the actual MenuItemInterface through Option::hoverPointer.
// The pinned Quick Settings action is the only row without a module.
MascotMode modeFor(const Option &entry, bool pinned) {
    using M = MascotMode;
    const auto *item = static_cast<const MenuItemInterface *>(entry.hoverPointer);
    if (pinned || item == &mainMenu.configMenu) return M::Gears;
    if (item == &mainMenu.wifiMenu) return M::Wifi;
    if (item == &mainMenu.orcaMenu) return M::Orca;
    if (item == &mainMenu.bleMenu) return M::Bluetooth;
    if (item == &mainMenu.rfMenu) return M::Wave;
    if (item == &mainMenu.nrf24Menu) return M::Spectrum;
    if (item == &mainMenu.irMenu) return M::Infrared;
    if (item == &mainMenu.rfidMenu) return M::Nfc;
    if (item == &mainMenu.fileMenu) return M::Folders;
    if (item == &mainMenu.gpsMenu) return M::Ping;
#ifndef LITE_VERSION
    if (item == &mainMenu.loraMenu) return M::Wave;
    if (item == &mainMenu.fmMenu) return M::Spectrum;
    if (item == &mainMenu.wireToolsMenu) return M::Gears;
#endif
    return M::Beacon;
}
} // namespace

void DashboardView::ReleaseSprite::operator()(tft_sprite *sprite) const {
    sprite->~tft_sprite(); // TFT_eSprite destructor calls deleteSprite().
    heap_caps_free(sprite);
}

bool DashboardView::createCanvas() {
    // The wrapper itself would otherwise use the internal small-object heap.
    constexpr uint32_t caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
    void *storage = heap_caps_malloc(sizeof(tft_sprite), caps);
    if (!storage) return false;
    canvas.reset(new (storage) tft_sprite(&tft));
    canvas->nativeSprite()->setAttribute(PSRAM_ENABLE, true);
    for (int depth : {16, 8}) {
        const size_t bytes = (size_t(tftWidth) * tftHeight + 1) * (depth / 8);
        if (heap_caps_get_largest_free_block(caps) < bytes) continue;
        canvas->setColorDepth(depth);
        void *pixels = canvas->createSprite(tftWidth, tftHeight);
        if (!pixels) continue;
        if (!esp_ptr_external_ram(pixels)) {
            canvas->deleteSprite();
            continue;
        }
        return true;
    }
    close();
    return false;
}

void DashboardView::syncBacklight(bool force) {
    if (isSleeping || isScreenOff || dimmer) return;
    const int target = bruceConfig.bright;
    // LEDC uses 256 for continuous high with an 8-bit timer.
    const auto matches = [target]() {
        const uint32_t duty = ledcRead(TFT_BL);
        return duty == hal_bright_curve(target) || (target == 100 && duty == 256);
    };
    if (force || currentScreenBrightness != target || !matches()) setBrightness(target, false);
    brightness = matches() ? currentScreenBrightness : -1;
}

bool DashboardView::open() {
    layout = screenLayout();
    if (!layout.rows || tft.getLogging() || isWebUIActive || isSleeping) return false;
    previousMillis = millis();
    if (dimmer || isScreenOff) wakeUpScreen();
    syncBacklight(true);
    if (!createCanvas()) return false;
    loadTheme();
    const orcaCompanion::PetSession pet;
    skin = pet.stats.activeSkin;
    level = pet.stats.level;
    mood = pet.care.mood;
    energy = pet.care.energy;
    return true;
}

uint8_t DashboardView::moduleId(const Option &item) {
    // Stable v1 IDs use the original, unfiltered Phase 2 icon catalog (append only).
    constexpr unsigned count = sizeof(icons) / sizeof(icons[0]);
    static_assert(count < 32, "Expand the enabled module mask");
    if (item.enabled && item.hoverPointer) {
        for (unsigned i = 0; i < count; ++i)
            if (!strcmp(item.label.c_str(), icons[i].name)) return i + 1;
    }
    return 0;
}

void DashboardView::sampleStatus() {
    status.wifi = WiFi.getMode() != WIFI_MODE_NULL;
    if (status.wifi) noteWifi();
    status.ble = NimBLEDevice::isInitialized();
    status.usb = hal_gauge_is_charging();
    const int mv = status.usb ? -1 : hal_gauge_get_millivolts();
    status.batteryPercent = mv >= 2800 && mv <= 4220 ? hal_gauge_get_percent() : -1;
    batteryNotice(status.batteryPercent, status.usb);
    status.time = nullptr;
    if (clock_set) {
        const auto now = rtc.getTimeStruct();
        const int hr = now.tm_hour, mm = now.tm_min;
        if (hr < 0 || hr > 23 || mm < 0 || mm > 59) return;
        const bool full = bruceConfig.clock24hr;
        const int hour = full ? hr : (hr + 11) % 12 + 1;
        clock[0] = '0' + hour / 10;
        clock[1] = '0' + hour % 10;
        clock[2] = ':';
        clock[3] = '0' + mm / 10;
        clock[4] = '0' + mm % 10;
        clock[5] = full ? 0 : hr < 12 ? 'a' : 'p';
        status.time = clock;
    }
}

void DashboardView::drawCompanion(const Palette &p) {
    auto &g = *canvas;
    drawPanel(g, layout.companion, p);
    const Rect badge = layout.level;
    char rank[8];
    snprintf(rank, sizeof(rank), "LVL %u", unsigned(level));
    g.fillRoundRect(badge.x, badge.y, 42, badge.h, 3, p.accent);
    label(g, {badge.x + 3, badge.y, 36, badge.h}, rank, p.background);
    const char *costume = orcaCompanion::skins[skin].name;
    const int width = int(strlen(costume)) * 6;
    if (width + 44 <= badge.w)
        label(g, {badge.right() - width, badge.y, width, badge.h}, costume, p.muted);
    for (int i = 0; i < 2; ++i) {
        const Rect row = i ? layout.energy : layout.mood;
        label(g, row, i ? "ENERGY" : "MOOD", p.text);
        drawMeter(g, {row.x + 42, row.y + 2, row.w - 42, 6}, i ? energy : mood, p, !i);
    }
}

void DashboardView::drawMenu(const std::vector<Option> &entries, uint32_t now, const Palette &p) {
    auto &g = *canvas;
    const int count = int(entries.size()) - 1; // Quick Settings stays outside the scroll window.
    const Rect list = layout.list, heading = layout.favorites;
    drawPanel(g, layout.menu, p);
    if (heading.visible()) {
        label(g, heading, "MODULES", p.accent);
        char position[12] = "QUICK";
        if (selected != count) snprintf(position, sizeof(position), "%02u/%02u",
                                        unsigned(selected + 1) % 100, unsigned(count) % 100);
        label(g, {heading.right() - 30, heading.y, 30, heading.h}, position, p.muted);
    }

    // Ease a single row across the viewport. Wraps and remote jumps snap
    // directly to the destination, never scrolling through unrelated items.
    const int remaining = 140 - int(min(uint32_t(140), now - movedAt));
    const int offset = slide * remaining * remaining / (140 * 140);
    g.nativeSprite()->setViewport(list.x, list.y, list.w, list.h, false);
    for (int i = -1; i <= layout.rows; ++i) {
        const int item = first + i;
        if (item < 0 || item >= count) continue;
        Rect box = layout.row(clampSize(i, 0, layout.rows - 1));
        if (i < 0) box.y -= box.h;
        if (i == layout.rows) box.y += box.h;
        box.y += offset;
        if (box.bottom() <= list.y || box.y >= list.bottom()) continue;
        const char *name = entries[item].label.c_str();
        const bool active = item == selected;
        const bool pinned = favorites.find(moduleId(entries[item])) >= 0;
        Rect row = box;
        if (pinned) row.w -= 12;
        drawRow(g, row, name, active, p, iconFor(name), active ? 4 * (140 - remaining) / 140 : 0);
        if (pinned) drawStar(box, false, p);
    }
    g.nativeSprite()->resetViewport();
    char quick[32];
    snprintf(quick, sizeof(quick), "QUICK SETTINGS / %s", p.name);
    drawRow(g, layout.quickSettings, quick, selected == count, p);
}

void DashboardView::paint(const std::vector<Option> &entries, int index, bool redraw) {
    if (!canvas || isSleeping || isScreenOff) return;
    const uint32_t now = millis();
    const bool initial = selected < 0;
    const bool changed = index != selected;
    if (!redraw && !changed && now - lastFrame < 40) return;
    const uint32_t previousFrame = lastFrame;
    lastFrame = now;
    if (changed) {
        previousMillis = now;
        const int prior = first;
        if (index < int(entries.size()) - 1) {
            if (index < first) first = index;
            if (index >= first + layout.rows) first = index - layout.rows + 1;
        }
        slide = !initial && abs(first - prior) == 1 ? (first - prior) * layout.list.h / layout.rows : 0;
        movedAt = initial ? now - 140 : now;
        if (layout.mascot.visible()) {
            mode = modeFor(entries[index], index == int(entries.size()) - 1);
            mascotSince = now;
        }
        selected = index;
    }

    auto &g = *canvas;
    const auto &p = palette();
    const bool full = initial || redraw || changed;
    const bool refresh = initial || now - sampled >= 2000;
    const bool moving = previousFrame - movedAt < 140;
    if (refresh) {
        // Compare PWM periodically without extending the inactivity deadline.
        syncBacklight();
        sampleStatus();
        sampled = now;
    }
    if (page == Page::Inbox) journal.read();
    const bool banner = journal.visible(now);
    const bool statusDirty = full || refresh || banner != toastShown;
    toastShown = banner;
    if (full) g.fillScreen(p.background);
    if (statusDirty) {
        drawStatusBar(g, layout, status, p);
        const Rect bar = layout.status;
        if (banner) {
            const auto &msg = journal.newest();
            const auto color = msg.severity == Severity::Info ? p.accent :
                               msg.severity == Severity::Warn ? p.warn : p.error;
            g.fillRect(0, 0, bar.w, bar.h - 1, p.surface);
            g.fillRect(4, 3, 1, bar.h - 6, color);
            label(g, {10, 0, bar.w - 14, bar.h}, msg.text, p.text);
        } else if (journal.unread && layout.brand.w >= 170) {
            g.fillRect(layout.brand.right() - 10, bar.h / 2 - 2, 4, 4, p.accent);
        }
    }
    if (page == Page::Inbox) {
        if (statusDirty) {
            drawInbox(p);
            g.nativeSprite()->pushSprite(0, 0);
        }
        return;
    }
    if (page != Page::Main) {
        if (full || refresh) drawSettings(entries, p);
    } else if (full || moving) drawMenu(entries, now, p);
    const Rect r = layout.mascot;
    if (r.visible()) {
        if (full) drawCompanion(p);
        g.nativeSprite()->setViewport(r.x, r.y, r.w, r.h, false);
        g.fillRect(r.x, r.y, r.w, r.h, p.surface);
        const auto pose = poseAt(mode, now - mascotSince);
        orcaCompanion::drawDashboardMascot(g, r.x, r.y, r.w, r.h, now, skin, pose);
        g.nativeSprite()->resetViewport();
    }
    // An opaque push also replaces black pixels. Idle frames transfer just
    // the mascot rectangle, leaving the menu and its labels untouched.
    if (statusDirty || moving) g.nativeSprite()->pushSprite(0, 0);
    else if (r.visible()) g.nativeSprite()->pushSprite(r.x, r.y, r.x, r.y, r.w, r.h);
}
} // namespace frostUI
#endif
