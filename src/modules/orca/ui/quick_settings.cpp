#include "dashboard.h"
#include "orca_notify.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include "core/radio_mem.h"
#include "core/main_menu.h"
#include "core/sd_functions.h"
#include "core/settings.h"
#include "core/wifi/wg.h"
#include "modules/ble/ble_common.h"
#include <Preferences.h>
#include <esp_bt.h>
#include <esp_timer.h>
#include <algorithm>

namespace frostUI {
namespace {
constexpr char favKey[] = "fav_v1", recKey[] = "rec_v1";
bool quickBle = false; // Only the idle host started by this panel may be handed off.
enum Action { ThemeRow, Brightness, Wifi, Ble, Stars, History, Saver, System, Notifications, Actions };
constexpr const char *titles[] = {
    "Theme", "Brightness", "Wi-Fi", "BLE", "Favorites", "Recent", "Screensaver", "System Info", "Notifications"
};
static_assert(sizeof(titles) / sizeof(*titles) == Actions);

template <unsigned N>
void readList(Preferences &prefs, const char *key, ModuleList<N> &list, uint32_t enabled) {
    uint8_t bytes[N];
    if (prefs.getBytesLength(key) == N && prefs.getBytes(key, bytes, N) == N)
        list.restore(bytes, N, enabled);
}

template <unsigned N>
bool saveList(const char *key, const ModuleList<N> &list) {
    Preferences prefs;
    if (!prefs.begin("orca_ui", false)) return false;
    const bool ok = prefs.putBytes(key, list.ids, N) == N;
    prefs.end();
    return ok;
}

int lookup(const std::vector<Option> &entries, uint8_t id, uint8_t (*identify)(const Option &)) {
    if (id) for (int i = 0; i < int(entries.size()) - 1; ++i)
        if (identify(entries[i]) == id) return i;
    return -1;
}

// Radio activation is explicit, idle only. No network selection, advertising,
// scan or client creation. Refuse to tear a stack out from under another owner.
const char *toggleWifi() {
    const auto mode = WiFi.getMode();
    if (isWebUIActive || isConnectedWireguard || xTaskGetHandle("wifiConnectTask") ||
        xTaskGetHandle("updateTimezone") || (mode & WIFI_MODE_AP) ||
        (mode != WIFI_MODE_NULL && WiFi.scanComplete() == WIFI_SCAN_RUNNING)) return "Wi-Fi busy";
    if (mode == WIFI_MODE_NULL) {
        if (const char *error = radioWifiScanError()) return error;
        if (!WiFi.mode(WIFI_STA)) return "Wi-Fi failed";
        noteWifi();
    } else {
        // Bruce wifiDisconnect() passes eraseap=true. Keep stored credentials.
        WiFi.scanDelete(); // Arduino owns completed scan results separately from the driver.
        if (!WiFi.mode(WIFI_OFF)) return "Wi-Fi failed";
        wifiConnected = false;
        wifiIP = "";
    }
    return nullptr;
}

const char *stopIdleBle() {
    if (bleSessionBusy()) return "BLE busy";
    if (!bleEndSession(nullptr)) return "BLE stop failed";
    quickBle = false;
    return nullptr;
}

const char *toggleBle() {
    if (NimBLEDevice::isInitialized()) return stopIdleBle();
    quickBle = false;
    if (const char *error = radioStartIdleBle()) return error;
    quickBle = true;
    return nullptr;
}
} // namespace

void DashboardView::prepare(std::vector<Option> &entries) {
    uint32_t enabled = 0;
    for (const auto &entry : entries) {
        const uint8_t id = moduleId(entry);
        if (id) enabled |= 1u << id;
    }
    Preferences prefs;
    if (prefs.begin("orca_ui", true)) {
        readList(prefs, favKey, favorites, enabled);
        readList(prefs, recKey, recent, enabled);
        prefs.end();
        sortModules(entries);
    }
}

void DashboardView::sortModules(std::vector<Option> &entries) {
    // Ignore the final pinned action. Move whole Options so their native
    // callbacks, hover pointers and icons always follow the highlighted row.
    auto rank = [this](const Option &item) {
        const uint8_t id = moduleId(item);
        const int slot = favorites.find(id);
        return slot >= 0 ? slot : id ? int(sizeof(favorites.ids)) + id : 255;
    };
    for (int i = 1; i < int(entries.size()) - 1; ++i) {
        const int key = rank(entries[i]);
        int j = i;
        while (j && rank(entries[j - 1]) > key) --j;
        if (j < i) std::rotate(entries.begin() + j, entries.begin() + i, entries.begin() + i + 1);
    }
}

void DashboardView::beforeLaunch(const Option &item) {
    close();
    // Echo requires exclusive ownership. Never stop an active profile or
    // a stack another module started.
    if (quickBle && item.hoverPointer == &mainMenu.bleMenu) {
        if (const char *error = stopIdleBle()) reportRadioError(error, true);
    }
    if (recent.promote(moduleId(item)) && !saveList(recKey, recent))
        log_w("Could not persist recent modules");
}

int DashboardView::pageCount(const std::vector<Option> &entries) const {
    switch (page) {
    case Page::Stars: return int(entries.size()) - 1;
    case Page::History: return recent.size();
    case Page::Info: return 7;
    case Page::Inbox: return journal.count ? journal.count + 1 : 0;
    default: return Actions;
    }
}

int DashboardView::quickSettings(std::vector<Option> &entries, orcaCompanion::MenuSession &idle) {
    previousMillis = millis();
    syncBacklight(true);
    page = Page::Quick;
    cursor = 0;
    int parent = 0, launch = -1;
    const int pinned = int(entries.size()) - 1;
    bool repaint = true;
    sampled = millis() - 2000;
    while (forceMenuOption < 0 && interpreter_state <= 0 && !isWebUIActive) {
        if (idle.showIfRequested()) break;
        paint(entries, pinned, repaint);
        repaint = false;
        vTaskDelay(pdMS_TO_TICKS(10));
        const Input key = pollInput();
        if (key == Input::None) continue;
        previousMillis = millis();
        syncBacklight();
        repaint = true;
        const char *notice = nullptr;
        char text[35];
        const int count = pageCount(entries);
        if (key == Input::Back || (key == Input::Select && (!count || page == Page::Info))) {
            if (page == Page::Quick) break;
            if (page == Page::Stars) sortModules(entries);
            page = Page::Quick;
            cursor = parent;
        } else if (key == Input::Next || key == Input::Previous) {
            if (count) cursor = (cursor + count + (key == Input::Next ? 1 : -1)) % count;
        } else if (page == Page::Inbox) {
            if (cursor == journal.count) {
                journal.clear();
                cursor = 0;
            }
        } else if (page == Page::Stars) {
            Favorites next = favorites;
            const auto id = moduleId(entries[cursor]);
            if (!id) notice = "Unavailable";
            else if (!next.toggle(id)) notice = "6 stars full";
            else if (saveList(favKey, next)) {
                favorites = next;
                snprintf(text, sizeof(text), "%s / %.20s", next.find(id) >= 0 ? "Pinned" : "Unpinned",
                         entries[cursor].label.c_str());
                notify(text);
            }
            else notice = "Save failed";
        } else if (page == Page::History) {
            launch = lookup(entries, recent.ids[cursor], moduleId);
            break;
        } else {
            parent = cursor;
            switch (cursor) {
            case ThemeRow:
                if (!cycleTheme()) notice = "Save failed";
                else {
                    snprintf(text, sizeof(text), "Theme / %s", palette().name);
                    notify(text);
                }
                break;
            case Brightness:
                setBrightness(bruceConfig.bright >= 100 ? 20 : (bruceConfig.bright / 20 + 1) * 20);
                syncBacklight();
                if (brightness < 0) notice = "PWM failed";
                else {
                    snprintf(text, sizeof(text), "Brightness / %d%%", brightness);
                    notify(text);
                }
                break;
            case Wifi:
            case Ble: {
                close();
                const char *error = cursor == Wifi ? toggleWifi() : toggleBle();
                if (error) radioNotice(error, cursor == Ble);
                else if (cursor == Wifi) notify(WiFi.getMode() == WIFI_MODE_NULL ? "Wi-Fi OFF" : "Wi-Fi ON");
                else notify(NimBLEDevice::isInitialized() ? "BLE ON" : "BLE OFF");
                if (!createCanvas()) return -1;
                sampled = millis() - 2000;
                break;
            }
            case Notifications: journal.read(); page = Page::Inbox; break;
            case Stars: page = Page::Stars; break;
            case History: page = Page::History; break;
            case Saver:
                if (idle.showIfRequested(true)) page = Page::Main;
                else notice = "Saver busy";
                break;
            case System:
                // Snapshot mount state without starting SD/SPI or mounting a filesystem.
                fsMounted = LittleFS.totalBytes() > 0;
                sdMounted = sdcardMounted && SD.cardType() != CARD_NONE;
                page = Page::Info;
                break;
            }
            if (page == Page::Main) break;
            if (page != Page::Quick) cursor = 0;
        }
        if (notice) notify(notice, strstr(notice, "failed") ? Severity::Err : Severity::Warn);
    }
    if (page == Page::Stars) sortModules(entries);
    page = Page::Main;
    sampled = millis() - 2000;
    return launch;
}

void DashboardView::drawStar(Rect box, bool active, const Palette &p) {
    constexpr uint16_t star[] = {0x010,0x038,0x038,0x1ff,0x0fe,0x07c,0x06c,0x0c6,0x082};
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 9; ++x)
            if (star[y] & (1u << x))
                canvas->fillRect(box.right() - 11 + x, box.y + (box.h - 9) / 2 + y, 1, 1,
                                 active ? p.background : p.secondary);
}

void DashboardView::drawSettings(const std::vector<Option> &entries, const Palette &p) {
    auto &g = *canvas;
    drawPanel(g, layout.menu, p);
    const bool info = page == Page::Info;
    const int count = pageCount(entries);
    const Rect head = layout.favorites, list = layout.list;
    const bool small = list.w < 120;
    if (head.visible()) {
        const char *title = info ? "SYSTEM INFO" : page == Page::Stars ? "FAVORITES" :
                            page == Page::History ? "RECENT" : "QUICK SETTINGS";
        char pos[12];
        if (page == Page::Stars)
            snprintf(pos, sizeof(pos), "%u/6", favorites.size());
        else snprintf(pos, sizeof(pos), "%u/%u", unsigned(cursor + 1), unsigned(count));
        if (small && page == Page::Quick) title = "QUICK";
        label(g, head, title, p.accent);
        if (!info && count && int(strlen(title) + strlen(pos) + 1) * 6 <= head.w)
            label(g, {head.right() - int(strlen(pos)) * 6, head.y, int(strlen(pos)) * 6, head.h}, pos, p.muted);
    }

    const int rows = info ? clampSize(list.h / 13, 1, count) : layout.rows;
    const int firstRow = clampSize(cursor - rows / 2, 0, count > rows ? count - rows : 0);
    if (!count) label(g, list, page == Page::Stars ? "No modules" : "No history", p.muted);
    for (int i = 0; i < rows && i + firstRow < count; ++i) {
        const int slot = firstRow + i;
        const bool active = slot == cursor;
        const int top = i * list.h / rows;
        Rect box{list.x, list.y + top, list.w, (i + 1) * list.h / rows - top};
        const char *name = "", *value = nullptr;
        char buf[24];
        bool star = false;
        if (page == Page::Quick) {
            name = titles[slot];
            switch (slot) {
            case Notifications:
                if (journal.unread) {
                    snprintf(buf, sizeof(buf), "Notifications (%u)", unsigned(journal.unread));
                    name = buf;
                }
                break;
            case ThemeRow: value = p.name; break;
            case Brightness:
                if (small) name = "Light";
                snprintf(buf, sizeof(buf), "%d%%", brightness);
                value = brightness >= 0 ? buf : "PWM ?";
                break;
            case Wifi: value = status.wifi ? "ON" : "OFF"; break;
            case Ble: value = status.ble ? "ON" : "OFF"; break;
            case Stars:
                if (small) name = "Stars";
                snprintf(buf, sizeof(buf), "%u/6", favorites.size());
                value = buf;
                break;
            case History:
                snprintf(buf, sizeof(buf), "%u", recent.size());
                value = buf;
                break;
            default: if (!small) value = ">"; break;
            }
        } else if (info) {
            switch (slot) {
            case 0:
                name = small ? "Heap" : "Free heap";
                snprintf(buf, sizeof(buf), "%u KiB", unsigned(ESP.getFreeHeap() / 1024));
                value = buf;
                break;
            case 1:
                name = small ? "PSRAM" : "Free PSRAM";
                snprintf(buf, sizeof(buf), "%u KiB", unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
                value = buf;
                break;
            case 2: {
                name = small ? "DMA" : "DMA free/max";
                const unsigned freeKiB = heap_caps_get_free_size(MALLOC_CAP_DMA) / 1024;
                const unsigned largestKiB = radioLargestDmaBlock() / 1024;
                snprintf(buf, sizeof(buf), small ? "%u/%uK" : "%u/%u KiB", freeKiB, largestKiB);
                value = buf;
                break;
            }
            case 3:
                name = "Power";
                snprintf(buf, sizeof(buf), "%d%%", status.batteryPercent);
                value = status.usb ? "USB" : status.batteryPercent < 0 ? "N/A" : buf;
                break;
            case 4: name = small ? "FS" : "LittleFS"; value = fsMounted ? "Mounted" : "Offline"; break;
            case 5: name = "SD"; value = sdMounted ? "Mounted" : "Offline"; break;
            case 6: {
                const unsigned sec = esp_timer_get_time() / 1000000;
                name = small ? "Up" : "Uptime";
                snprintf(buf, sizeof(buf), "%uh %02um", sec / 3600, sec / 60 % 60);
                value = buf;
                break;
            }
            }
        } else {
            const int idx = page == Page::Stars ? slot : lookup(entries, recent.ids[slot], moduleId);
            if (idx < 0) continue;
            name = entries[idx].label.c_str();
            star = favorites.find(moduleId(entries[idx])) >= 0;
        }
        const bool highlight = active && (!info || rows < count);
        if (highlight) g.fillRoundRect(box.x, box.y, box.w, box.h - 1, 3, p.accent);
        const int inset = small ? 1 : 5;
        const int tail = value ? int(strlen(value)) * 6 : star ? 12 : 0;
        label(g, {box.x + inset, box.y, box.w - 2 * inset - tail, box.h}, name,
              highlight ? p.background : info ? p.muted : p.text);
        if (value) label(g, {box.right() - inset - tail, box.y, tail, box.h}, value,
                         highlight ? p.background : p.secondary);
        if (star) drawStar(box, highlight, p);
    }
    const char *hint = small ? "SEL  ESC:Back" : info ? "SEL / ESC  Back" :
                       page == Page::Stars ? "SEL Star +/-    ESC Back" :
                       page == Page::History ? "SEL Open    ESC Back" : "SEL Change/Open    ESC Back";
    label(g, layout.quickSettings, hint, currentTheme() == Theme::Aurora ? p.secondary : p.muted);
}

void DashboardView::drawInbox(const Palette &p) {
    auto &g = *canvas;
    const int w = layout.status.w, y = layout.status.bottom() + 4;
    const int bottom = layout.menu.bottom();
    const int rows = max(1, (bottom - y - 36) / 17);
    const int count = journal.count ? journal.count + 1 : 0;
    cursor = clampSize(cursor, 0, max(0, count - 1));
    const int start = clampSize(cursor - rows / 2, 0, max(0, count - rows));
    g.fillRect(0, y, w, bottom - y, p.background);
    label(g, {8, y, w - 16, 16}, "NOTIFICATIONS", p.accent);
    if (!count) label(g, {8, y + 24, w - 16, 16}, "No notifications", p.muted);
    for (int i = start; i < count && i < start + rows; ++i) {
        const int top = y + 18 + (i - start) * 17;
        if (i == cursor) g.drawRect(4, top, w - 8, 16, p.accent);
        if (i == journal.count) {
            label(g, {10, top, w - 20, 16}, "Clear All", p.warn);
            continue;
        }
        const auto &n = journal.newest(i);
        const auto color = n.severity == Severity::Info ? p.accent :
                           n.severity == Severity::Warn ? p.warn : p.error;
        const unsigned sec = n.at / 1000;
        char stamp[14];
        snprintf(stamp, sizeof(stamp), "%02u:%02u", sec / 60, sec % 60);
        g.fillRect(8, top + 3, 1, 10, color);
        label(g, {13, top, 48, 16}, stamp, p.muted);
        label(g, {66, top, 24, 16}, n.severity == Severity::Info ? "INFO" :
              n.severity == Severity::Warn ? "WARN" : "ERR", color);
        label(g, {98, top, w - 106, 16}, n.text, p.text);
    }
    label(g, {8, bottom - 16, w - 16, 16}, "14/0 Scroll   Hold 14 Select   Hold 0 Back", p.muted);
}
} // namespace frostUI
#endif
