#include "orca_echo.h"
#ifdef ORCA_ECHO_AVAILABLE
#include "ble_common.h"
#include "core/radio_mem.h"
#include "core/utils.h"
#include "orca_boot.h"
#include "orca_ble_database.h"
#include <cmath>
#include <atomic>
#include <memory>
#include <new>

namespace {
constexpr uint16_t bg = 0x0042, ice = 0xE7BF, cyan = 0x073F, grey = 0x5BD1, coral = 0xF9CB;
constexpr int capacity = 100;
constexpr uint32_t lifetime = 5000;

constexpr uint32_t staleAfter = 1500;

constexpr uint32_t retention = 15000;
struct Report {
    char mac[18];
    char name[32];
    int rssi;
    uint32_t seen;
    const char *tag;
    const char *brand;
    const char *service;
    bool complete;
    bool scanResponse, cached, hasModel;
    uint32_t modelId;
    const EchoDB::Model *product;
    EchoDB::Kind kind, hint;
    uint8_t addressType;
    uint16_t evidence;

    EchoDB::Kind category() const {
        if (kind != EchoDB::Unknown && kind != EchoDB::Input && kind != EchoDB::Audio) return kind;
        if (product) return product->kind;
        if (hint != EchoDB::Unknown) return hint;
        return kind != EchoDB::Unknown ? kind : EchoDB::serviceHint(evidence, brand);
    }

    const char *typeLabel() const {
        if (brand && !strcmp(brand, "Apple BLE")) {
            if (category() == EchoDB::Phone) return "iPhone?";
            if (category() == EchoDB::Watch) return "Watch?";
        }
        const auto type = category();
        if (type == kind || product) return EchoDB::labels[type];
        static constexpr const char *guesses[] = {
            "OTHER", "PHONE?", "WATCH?", "HEADSET?", "SPEAKER?", "PC?", "KEYBOARD?",
            "SENSOR?", "TAG?", "TABLET?", "BAND?", "WEARABLE?", "INPUT?", "AUDIO?", "FITNESS?"
        };
        static_assert(sizeof(guesses) / sizeof(*guesses) == EchoDB::KindCount);
        return guesses[type];
    }

    const char *source() const {
        if (name[0]) return cached ? "MEM" : scanResponse ? "RSP" : "ADV";
        return hasModel ? "FP" : tag || service || evidence ? "SIG" : brand ? "MFR" : "MAC";
    }

    const char *detail() const {
        if (name[0] && product) return product->name;
        return brand ? brand : tag ? tag : service ? service : "BLE";
    }

    const char *title(char (&fallback)[24]) const {
        if (name[0]) return name;
        if (product) return product->name;
        if (hasModel) {
            snprintf(fallback, sizeof(fallback), "Fast Pair %06lX", (unsigned long)modelId);
            return fallback;
        }
        const char *prefix = tag ? tag : service ? service : brand ? brand : "BLE";
        snprintf(fallback, sizeof(fallback), "%s %.2s%.2s", prefix, mac + 12, mac + 15);
        return fallback;
    }
};

// Read length-prefixed AD fields without allocating strings in the BLE task.
void decode(Report &r, const uint8_t *data, size_t size, bool response = false) {
    while (size) {
        const size_t len = *data++;
        --size;
        if (!len || len > size) break;
        const uint8_t type = data[0];
        const auto *p = data + 1;
        const size_t n = len - 1;
        if (n && p[0] && (type == 0x09 || (type == 0x08 && !r.complete))) {
            size_t i = 0;
            for (; i < n && p[i] && i < sizeof(r.name) - 1; ++i)
                r.name[i] = p[i] >= 32 && p[i] != 127 ? p[i] : '?';
            r.name[i] = 0;
            r.complete = type == 0x09;
            r.scanResponse = response;
        }
        if (type == 0x19 && n == 2) {
            auto kind = EchoDB::appearance(p[0] | (p[1] << 8));
            if (kind != EchoDB::Unknown) r.kind = kind;
        }
        if (type == 0xff && n >= 2) {
            if (auto brand = EchoDB::company(p[0] | (p[1] << 8))) r.brand = brand;
            if (n >= 29 && p[0] == 0x4c && p[1] == 0 && p[2] == 0x12 && p[3] == 0x19)
                r.tag = "Find My";
        }
        // Service data starts with one UUID. UUID lists may contain several.
        if (type == 0x16 || type == 0x02 || type == 0x03) {
            for (size_t i = 0; i + 1 < n; i += 2) {
                const uint16_t uuid = p[i] | (p[i + 1] << 8);
                r.evidence |= EchoDB::serviceEvidence(uuid);
                switch (uuid) {
                    case 0xfd62: case 0xfd63: r.service = "Fitbit"; break;
                    case 0xfee0: case 0xfee1: r.service = "Huami"; break;
                    case 0xfd72: case 0xfe61: r.service = "Logitech"; break;
                    case 0xfd70: r.service = "OPPO"; break;
                    case 0xfe1f: r.service = "Garmin"; break;
                    case 0xfe21: case 0xfdd2: r.service = "Bose"; break;
                    case 0xfd2a: case 0xfd82: r.service = "Sony"; break;
                    case 0xfd21: case 0xfd22: case 0xfd9a: r.service = "Huawei"; break;
                    case 0x180d: if (!r.service) r.service = "Heart Rate"; break;
                    case 0x1812: if (!r.service) r.service = "HID"; break;
                    case 0x181a: if (!r.service) r.service = "Environment"; break;
                }
                if (uuid == 0xfe2c) {
                    r.service = "Fast Pair";
                    // Only the exact three-byte discoverable Model ID format.
                    if (type == 0x16 && n == 5) {
                        r.hasModel = true;
                        r.modelId = (uint32_t(p[2]) << 16) | (p[3] << 8) | p[4];
                        r.product = EchoDB::model(r.modelId);
                    }
                }
                if (uuid == 0xfd5a) {
                    r.service = "SmartTag";
                    if (type == 0x16 && n > 2) r.tag = "SmartTag";
                }
                if (uuid == 0xfeed) r.tag = "Tile";
                if (type == 0x16) break;
            }
        }
        data += len;
        size -= len;
    }
}

// NimBLE appends SCAN_RSP to the advertisement. Padding ends only its own section.
void decodePayload(Report &r, const uint8_t *data, size_t size, size_t advLength) {
    if (advLength > size) advLength = size;
    decode(r, data, advLength);
    if (advLength < size) decode(r, data + advLength, size - advLength, true);
}

struct Receiver : NimBLEScanCallbacks {
#ifdef ORCA_RADIO_GUARD
    // Filter duplicates within a bounded window, not for the whole live session.
    static constexpr uint32_t windowMs = 450;
    std::atomic<bool> finished{false};
    void onScanEnd(const NimBLEScanResults &, int) override { finished.store(true); }
#endif
    QueueHandle_t queue = nullptr;
    void open() {
        if (queue) xQueueReset(queue);
        else queue = xQueueCreate(48, sizeof(Report));
    }
    void close() {
        if (queue) vQueueDelete(queue);
        queue = nullptr;
    }
    ~Receiver() { close(); }

    void onResult(const NimBLEAdvertisedDevice *device) override {
        Report r{};
        const auto *a = device->getAddress().getVal();
        snprintf(r.mac, sizeof(r.mac), "%02X:%02X:%02X:%02X:%02X:%02X", a[5], a[4], a[3], a[2], a[1], a[0]);
        r.addressType = device->getAddress().getType();
        r.seen = millis();
        r.rssi = device->getRSSI();
        if (r.rssi > 20 || r.rssi < -127) return;
        const auto &bytes = device->getPayload();
        decodePayload(r, bytes.data(), bytes.size(), device->getAdvLength());
        xQueueSend(queue, &r, 0);
    }
};

struct Device : Report {
    float smooth, level, baseline;
    uint32_t firstSeen, trendAt, age;
    int trend;
    uint32_t signatureAt;
    int previous, older;
    bool stale, hasPair;

    void sample(const Report &r, bool fresh) {
        const uint32_t dt = r.seen - seen;
        if (fresh || dt >= staleAfter) {
            smooth = previous = older = r.rssi;
            hasPair = false;
            trendAt = r.seen;
            baseline = smooth;
            trend = 0;
        } else {
            int median = r.rssi;
            if (hasPair) {
                const int low = previous < older ? previous : older;
                const int high = previous > older ? previous : older;
                if (median < low) median = low;
                if (median > high) median = high;
            }
            hasPair = true;
            smooth += (1.f - expf(-float(dt) / 400.f)) * (median - smooth);
            older = previous;
            previous = r.rssi;
        }
        if (r.seen - trendAt >= 700) {
            trend = smooth > baseline + 2 ? 1 : smooth < baseline - 2 ? -1 : 0;
            baseline = smooth;
            trendAt = r.seen;
        }
        rssi = r.rssi;
        seen = r.seen;
    }

    void ageSignal(uint32_t age) {
        this->age = age;
        stale = age >= staleAfter;
        level = (smooth + 95.f) / 55.f;
        if (level < 0) level = 0;
        if (level > 1) level = 1;
        if (age >= lifetime) level = 0;
        else if (stale) level *= float(lifetime - age) / (lifetime - staleAfter);
    }
};

struct NameEntry {
    char mac[18], name[32];
    bool complete;
    uint8_t addressType;
    bool matches(const Report &r) const {
        return addressType == r.addressType && !strcmp(mac, r.mac);
    }
};

struct Radar {
    // RAM only, discarded when leaving Echo. Do not link rotating addresses.
    NameEntry names[capacity]{};
    unsigned nextName = 0;
    int filter = -1, visible = 0;
    int rows[capacity]{};
    uint32_t sortedAt = 0;
    int challenger = -1;
    uint32_t leadingSince = 0;

    NameEntry *known(const Report &r) {
        for (auto &entry : names)
            if (entry.matches(r)) return &entry;
        return nullptr;
    }

    void remember(Device &d, const Report &r) {
        if (!r.name[0] || (!r.complete && d.complete)) return;
        const bool changed = d.complete != r.complete || strcmp(d.name, r.name);
        strcpy(d.name, r.name);
        d.complete = r.complete;
        d.scanResponse = r.scanResponse;
        d.cached = false;
        if (!changed) return;
        d.hint = EchoDB::nameHint(d.name);
        auto *entry = known(r);
        if (!entry) entry = &names[nextName++ % capacity];
        strcpy(entry->mac, r.mac);
        entry->addressType = r.addressType;
        strcpy(entry->name, r.name);
        entry->complete = r.complete;
    }

    uint8_t chibi[ORCA_GRID_H][ORCA_GRID_W]{};
    Device devices[capacity]{};
    int count = 0, strongest = -1;
    const char *alert = nullptr;
    char locked[18]{}, cursor[18]{};
    uint8_t lockType = 0, cursorType = 0;
    bool listing = false;

    // A reused slot must never inherit the previous peer's selection or timer.
    void retire(int index) {
        if (strongest == index) strongest = -1;
        if (challenger == index) challenger = -1;
        for (int i = 0; i < visible; ++i) {
            if (rows[i] != index) continue;
            --visible;
            for (; i < visible; ++i) rows[i] = rows[i + 1];
            break;
        }
        devices[index] = {};
    }

    void update(const Report &r) {
        Device *slot = nullptr;
        for (auto &d : devices) {
            if (d.addressType == r.addressType && !strcmp(d.mac, r.mac)) {
                slot = &d;
                break;
            }
            if (!slot && !d.mac[0]) slot = &d;
        }
        if (!slot) {
            for (auto &candidate : devices) {
                if (isLocked(candidate) && r.seen - candidate.seen < retention) continue;
                if (!slot || r.seen - candidate.seen > r.seen - slot->seen) slot = &candidate;
            }
            if (!slot || (r.seen - slot->seen < lifetime && !isLocked(r))) return;
        }
        Device &d = *slot;
        const bool fresh = d.addressType != r.addressType || strcmp(d.mac, r.mac) || r.seen - d.seen >= retention;
        if (fresh) {
            retire(int(slot - devices));
            strcpy(d.mac, r.mac);
            d.addressType = r.addressType;
            d.firstSeen = r.seen;
            if (auto *entry = known(r)) {
                strcpy(d.name, entry->name);
                d.complete = entry->complete;
                d.cached = true;
                d.hint = EchoDB::nameHint(d.name);
            }
        }
        if (challenger == int(slot - devices) && r.seen - d.seen >= staleAfter) challenger = -1;
        d.sample(r, fresh);
        remember(d, r);
        if (r.hasModel) {
            d.modelId = r.modelId;
            d.hasModel = true;
            d.product = r.product;
        }
        if (r.kind != EchoDB::Unknown) d.kind = r.kind;
        if (r.brand) d.brand = r.brand;
        if (r.service) d.service = r.service;
        d.evidence |= r.evidence;
        if (r.tag) {
            d.tag = r.tag;
            d.signatureAt = r.seen;
        }
    }

    bool isLocked(const Report &d) const {
        return locked[0] && lockType == d.addressType && !strcmp(locked, d.mac);
    }

    void lock(const Device &d) {
        strcpy(locked, d.mac);
        lockType = d.addressType;
    }

    bool matches(const Device &d) const { return filter < 0 || d.category() == filter; }

    const char *filterName() const { return filter < 0 ? "ALL" : EchoDB::labels[filter]; }

    // Sort the view, never the storage. Keep focus on the selected address.
    void sortRows(uint32_t now) {
        visible = 0;
        for (int i = 0; i < capacity; ++i) {
            const Device &d = devices[i];
            if (!d.mac[0] || !matches(d)) continue;
            int j = visible++;
            while (j) {
                const Device &prev = devices[rows[j - 1]];
                if (prev.stale != d.stale ? !prev.stale : prev.smooth >= d.smooth) break;
                rows[j] = rows[j - 1];
                --j;
            }
            rows[j] = i;
        }
        sortedAt = now;
    }

    void updateAuto(int best, uint32_t now) {
        if (strongest < 0 || devices[strongest].age >= lifetime || !matches(devices[strongest])) {
            strongest = best;
            challenger = -1;
            return;
        }
        if (best < 0 || best == strongest || devices[best].stale ||
            devices[best].smooth < devices[strongest].smooth + 6.f) {
            challenger = -1;
        } else if (challenger != best) {
            challenger = best;
            leadingSince = now;
        } else if (now - leadingSince >= 2000) {
            strongest = best;
            challenger = -1;
        }
    }

    void refresh(uint32_t now) {
        count = 0;
        int best = -1;
        alert = nullptr;
        float bestAlert = -55;
        for (int i = 0; i < capacity; ++i) {
            Device &d = devices[i];
            if (!d.mac[0]) continue;
            if (now - d.seen >= retention) {
                retire(i);
                continue;
            }
            d.ageSignal(now - d.seen);
            if (d.age >= lifetime) continue;
            ++count;
            if (matches(d) && (best < 0 || (devices[best].stale != d.stale ? !d.stale :
                d.smooth > devices[best].smooth))) best = i;
            if (!d.stale && d.tag && now - d.signatureAt < lifetime && d.smooth > bestAlert && d.rssi > -55) {
                bestAlert = d.smooth;
                alert = d.tag;
            }
        }
        updateAuto(best, now);
        if (now - sortedAt >= 5000 || (!visible && count && filter < 0)) sortRows(now);
    }

    int position() const {
        for (int i = 0; i < visible; ++i) {
            const auto &d = devices[rows[i]];
            if (d.addressType == cursorType && !strcmp(d.mac, cursor)) return i;
        }
        return -1;
    }

    const Device *target() const {
        if (!locked[0]) return strongest < 0 ? nullptr : &devices[strongest];
        for (const auto &d : devices)
            if (isLocked(d) && d.age < lifetime) return &d;
        return nullptr;
    }

    void focus(int pos) {
        const auto &d = devices[rows[pos]];
        strcpy(cursor, d.mac);
        cursorType = d.addressType;
    }

    bool input() {
        if (check(EscPress)) {
            if (!listing) return false;
            listing = false;
            return true;
        }
        int step = check(NextPress) ? 1 : check(PrevPress) ? -1 : 0;
        if (!listing && step < 0) {
            filter = filter == EchoDB::KindCount - 1 ? -1 : filter + 1;
            strongest = challenger = -1;
            refresh(millis());
            sortRows(millis());
            return true;
        }
        if (!listing && step > 0) {
            sortRows(millis());
            listing = true;
            cursor[0] = 0;
            if (visible) focus(0);
            return true;
        }
        if (listing) {
            int pos = position();
            const bool select = check(SelPress);
            if (!visible) return true;
            if (pos < 0) focus(0);
            else if (step) focus((pos + step + visible) % visible);
            else if (select) {
                lock(devices[rows[pos]]);
                listing = false;
            }
        } else if (check(SelPress)) {
            if (locked[0]) locked[0] = 0;
            else if (strongest >= 0) lock(devices[strongest]);
        }
        return true;
    }
};

void label(tft_sprite &g, int x, int y, uint16_t color, const char *s, int scale = 1) {
    g.setTextSize(scale);
    g.setTextColor(color);
    g.drawString(s, x, y);
}

void drawTrend(tft_sprite &g, const Device &d, int x, int y) {
    if (d.stale || !d.trend) return;
    int tip = y - d.trend * 4;
    g.drawFastVLine(x, y - 4, 9, cyan);
    g.drawLine(x, tip, x - 3, tip + d.trend * 3, cyan);
    g.drawLine(x, tip, x + 3, tip + d.trend * 3, cyan);
}

void drawRadar(tft_sprite &g, Radar &radar, float phase) {
    const Device *d = radar.target();
    const bool live = d && !d->stale;
    const float signal = live ? d->smooth : -95;
    const int pct = d ? int(d->level * 100 + 0.5f) : 0;
    const uint16_t tone = signal > -55 ? ice : signal > -85 ? cyan : grey;

    // Reuse only the screen saver's grid stamp, never its display loop.
    memset(radar.chibi, 0, sizeof(radar.chibi));
    stampChibiToGrid(radar.chibi, 0, 0, 1, true, (millis() / 120) % 144);
    constexpr uint16_t palette[] = {bg, ice, grey, cyan};
    for (int y = 0; y < 29; ++y) {
        for (int x = 0; x < 36; ++x) {
            uint8_t pixel = radar.chibi[y][x];
            if (pixel) g.fillRect(8 + x * 2, 52 + y * 2, 2, 2, palette[pixel]);
        }
    }
    for (int y : {30, 140}) {
        g.fillRect(7, y, 10, 1, cyan);
        g.fillRect(7, y == 30 ? y : y - 9, 1, 10, cyan);
    }
    for (int i = 0; i < 3; ++i) {
        int radius = 6 + (int(phase) + i * 20) % 60;
        for (int y = -radius * 3 / 4; y <= radius * 3 / 4; ++y) {
            int x = 78 + int(sqrtf(radius * radius - y * y));
            g.fillRect(x, 82 + y, 2, 1, d ? tone : grey);
        }
    }
    g.drawFastVLine(150, 32, 105, grey);
    label(g, 12, 125, cyan, radar.locked[0] ? "LOCKED" : "AUTO");
    label(g, 73, 125, d ? tone : grey,
          !d ? "WAIT" : !live ? "FADING" : signal > -55 ? "HOT" : signal > -70 ? "WARM" : signal > -85 ? "COOL" : "COLD");

    char buf[40];
    char fallback[24];
    const char *title = d ? d->title(fallback) : (radar.locked[0] ? "SIGNAL LOST" : "Scanning...");
    size_t length = strlen(title);
    if (length > 24) {
        size_t split = 23;
        while (split && (title[split] & 0xc0) == 0x80) --split;
        memcpy(buf, title, split);
        buf[split] = 0;
        label(g, 162, 30, ice, buf);
        label(g, 162, 41, ice, title + split);
    } else label(g, 162, 34, ice, title, length <= 12 ? 2 : 1);
    label(g, 162, 54, grey, d ? d->mac : radar.locked);
    if (d) {
        snprintf(buf, sizeof(buf), "%.14s %s", d->detail(), d->typeLabel());
        label(g, 162, 64, cyan, buf);
        drawTrend(g, *d, 274, 89);
    }
    if (live) snprintf(buf, sizeof(buf), "%d", d->rssi);
    else strcpy(buf, "--");
    label(g, 162, 74, ice, buf, 3);
    label(g, 244, 86, grey, "dBm");
    snprintf(buf, sizeof(buf), "%d%%", pct);
    label(g, 286, 86, cyan, buf);
    g.drawRect(162, 106, 146, 7, grey);
    if (pct) g.fillRect(164, 108, 142 * pct / 100, 3, tone);
    snprintf(buf, sizeof(buf), "BLE %d%s", radar.count, radar.count == capacity ? "+" : "");
    label(g, 162, 125, ice, buf);
}

void drawFrame(tft_sprite &g, Radar &radar, float phase, int battery) {
    g.fillScreen(bg);
    label(g, 8, 6, ice, "ORCA ECHO");
    char buf[64];
    label(g, 120, 6, cyan, radar.filterName());
    snprintf(buf, sizeof(buf), "SCAN  %3d%%", battery);
    label(g, 246, 6, cyan, buf);
    g.fillRect(0, 19, 320, 1, cyan);
    g.fillRect(0, 150, 320, 1, grey);
    if (radar.listing) {
        const int pos = radar.position();
        const int page = pos < 0 ? 0 : pos / 3 * 3;
        if (!radar.visible) label(g, 12, 63, grey, "No matches. ESC then PREV: filter");
        for (int i = page; i < radar.visible && i < page + 3; ++i) {
            const Device &d = radar.devices[radar.rows[i]];
            const int y = 22 + i % 3 * 32;
            if (i == pos) g.drawRect(5, y, 310, 31, cyan);
            char fallback[24];
            label(g, 10, y + 2, i == pos ? cyan : ice, d.title(fallback));
            if (millis() - d.firstSeen < 8000) label(g, 203, y + 2, cyan, "NEW");
            drawTrend(g, d, 243, y + 6);
            if (!d.stale) snprintf(buf, sizeof(buf), "%4d dBm", d.rssi);
            else strcpy(buf, "    --");
            label(g, 258, y + 2, ice, buf);
            snprintf(buf, sizeof(buf), "%-22.22s  %-9s  %s", d.detail(), d.typeLabel(), d.source());
            label(g, 10, y + 12, grey, buf);
            snprintf(buf, sizeof(buf), "%s    Seen %2lus ago", d.mac, (unsigned long)(d.age / 1000));
            label(g, 10, y + 22, grey, buf);
            if (radar.isLocked(d)) label(g, 278, y + 22, cyan, "LOCK");
        }
        snprintf(buf, sizeof(buf), "%d/%d   LIVE %d   RSSI", pos + 1, radar.visible, radar.count);
        label(g, 10, 125, grey, buf);
    } else drawRadar(g, radar, phase);
    if (radar.alert) {
        snprintf(buf, sizeof(buf), "! NEAR %s", radar.alert);
        g.drawRect(218, 120, 94, 17, coral);
        label(g, 222, 125, coral, buf);
    }
    label(g, 8, 157, ice, radar.listing ? "NEXT/PREV: Move    SEL: Lock    ESC: HUD" :
        radar.locked[0] ? "NEXT List  PREV Filter  SEL Unlock  ESC Exit" :
                          "NEXT List  PREV Filter  SEL Lock    ESC Exit");
    g.nativeSprite()->pushSprite(0, 0);
}

const char *runEcho(tft_sprite &g, Radar &radar, Receiver &rx, NimBLEScan &scan) {
    uint32_t last = millis(), batteryAt = last;
    int battery = getBattery();
    float phase = 0;
#ifdef ORCA_RADIO_GUARD
    uint32_t windowAt = last;
    while (true) {
#else
    while (scan.isScanning()) {
#endif
        Report report;
        for (int i = 0; i < 48 && xQueueReceive(rx.queue, &report, 0) == pdTRUE; ++i)
            radar.update(report);
        uint32_t now = millis();
        radar.refresh(now);
        if (!radar.input()) break;
#ifdef ORCA_RADIO_GUARD
        // The host flushes pending scan responses before onScanEnd. Only the
        // UI owner may restart a window; never restart from a late callback.
        if (rx.finished.exchange(false)) {
            scan.clearResults();
            if (const char *error = radioBleScanError(true)) return error;
            if (!scan.start(Receiver::windowMs)) return "Echo: scan failed";
            windowAt = now;
        } else if (now - windowAt > Receiver::windowMs + 1000 && !scan.isScanning()) {
            return "Echo: scan stopped";
        }
#endif
        if (now - batteryAt >= 10000) {
            battery = getBattery();
            batteryAt = now;
        }
        if (now - last >= 50) {
            auto d = radar.target();
            if (d) phase = fmodf(phase + (now - last) * (0.012f + d->level * 0.060f), 60.f);
            last = now;
            drawFrame(g, radar, phase, battery);
        }
        delay(10);
    }
    return nullptr;
}
} // namespace

void orcaEcho() {
    // Never take over another BLE session or disconnect the user's Wi-Fi.
#ifdef ORCA_RADIO_GUARD
    if (const char *error = radioBleScanError()) {
        frostUI::reportRadioError(error, true);
        return;
    }
    if (bleSessionBusy()) {
#else
    if (BLEConnected || NimBLEDevice::isInitialized()) {
#endif
        displayError("BLE busy - disconnect first", true);
        return;
    }
    std::unique_ptr<Radar> radar(new (std::nothrow) Radar{});
#ifdef ORCA_RADIO_GUARD
    // A late host callback must never reference a destroyed stack object.
    static Receiver rx;
#else
    Receiver rx;
#endif
    rx.open();
    tft_sprite g(&tft);
    g.setColorDepth(16);
    if (!radar || !rx.queue || !g.createSprite(320, 170)) {
        rx.close();
        displayError("Echo: low memory", true);
        return;
    }
    g.setTextDatum(TL_DATUM);
    bool started = false;
    const char *error = nullptr;
#ifdef ORCA_RADIO_GUARD
    error = radioStartIdleBle();
    if (!error) {
#else
    if (radioBleDmaReady() && NimBLEDevice::init("")) {
#endif
        auto *scan = NimBLEDevice::getScan();
        if (scan) {
            scan->clearResults();
#ifdef ORCA_RADIO_GUARD
            rx.finished.store(false);
            scan->setScanCallbacks(&rx);
            scan->setMaxResults(ORCA_BLE_SCAN_LIMIT);
            scan->setDuplicateFilter(true);
#else
            scan->setScanCallbacks(&rx, true);
            scan->setMaxResults(0);
#endif
            scan->setActiveScan(true);
            scan->setInterval(100);
            scan->setWindow(80);
#ifdef ORCA_RADIO_GUARD
            error = radioBleScanError(true);
            started = !error && scan->start(Receiver::windowMs);
#else
            started = !error && scan->start(0);
#endif
            if (started) error = runEcho(g, *radar, rx, *scan);
        }
#ifdef ORCA_RADIO_GUARD
        if (!bleEndSession(scan)) {
            // Keep the queue valid until the host acknowledges the stop.
            g.deleteSprite();
            displayError("BLE stop failed", true);
            return;
        }
#else
        if (scan) {
            scan->stop();
            scan->setScanCallbacks(nullptr);
            scan->clearResults();
            scan->setMaxResults(0xff);
        }
        NimBLEDevice::deinit(false);
#endif
    }
    rx.close();
    g.deleteSprite();
#ifdef ORCA_RADIO_GUARD
    if (error || !started) frostUI::reportRadioError(error ? error : "Echo: scan failed", true);
#else
    if (!started) displayError("Echo: scan failed", true);
#endif
}
#endif
