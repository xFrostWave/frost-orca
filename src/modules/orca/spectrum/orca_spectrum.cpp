#include "spectrum_sentinel.h"
#include "spectrum_history.h"
#ifdef ORCA_CORE_AVAILABLE
#include "../arcade/arcade_input.h"
#include "core/display.h"
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <globals.h>

namespace orcaSpectrum {
namespace {
constexpr uint16_t navy = 0x0042, cyan = 0x073F, ice = 0xE7BF, grey = 0x5BD1;
constexpr uint16_t coral = 0xF9CB, grid = 0x0167;

bool allocate(TFT_eSprite &g) {
    g.setAttribute(PSRAM_ENABLE, true);
    for (int depth = 16; depth >= 8; depth /= 2) {
        const size_t bytes = (320 * 170 + 1) * (depth / 8);
        if (heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) < bytes) continue;
        g.setColorDepth(depth);
        void *pixels = g.createSprite(320, 170);
        if (pixels && esp_ptr_external_ram(pixels)) return true;
        if (pixels) g.deleteSprite();
    }
    return false;
}

void label(TFT_eSprite &g, int x, int y, uint16_t color, const char *s, int scale = 1) {
    g.setTextSize(scale);
    g.setTextColor(color);
    g.drawString(s, x, y, 1);
}

enum class Mode : uint8_t { Live, Waterfall, History, Sentinel, Count };
constexpr const char *titles[] = {"LIVE SPECTRUM", "WATERFALL", "SIGNAL HISTORY", "RF SENTINEL"};

void frequency(char *buf, size_t length, Band band, int bin) {
    const int khz = frequencyKHz(band, bin);
    snprintf(buf, length, "%d.%03d MHz", khz / 1000, khz % 1000);
}

void header(TFT_eSprite &g, const uint8_t *icon, const char *title, const char *status, uint16_t color) {
    g.fillSprite(navy);
    g.fillRect(0, 0, 320, 20, TFT_BLACK);
    g.fillRect(0, 150, 320, 20, TFT_BLACK);
    for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 12; ++x) {
            const int sx = x * 3 + 1;
            if (pgm_read_byte(icon + y * 15 + sx / 8) & (0x80 >> (sx % 8))) g.drawPixel(6 + x, 5 + y, cyan);
        }
    label(g, 24, 2, ice, title, 2);
    label(g, 237, 6, color, status);
}

void footer(TFT_eSprite &g, const char *tap14, const char *hold14, const char *tap0,
            const char *hold0, int progress) {
    if (progress > 0) g.drawFastHLine(8, 148, progress, cyan);
    label(g, 8, 151, cyan, tap14);
    label(g, 167, 151, ice, hold14);
    label(g, 8, 161, cyan, tap0);
    label(g, 167, 161, ice, hold0);
    g.pushSprite(0, 0);
}

void menu(TFT_eSprite &g, const uint8_t *icon, Mode mode, Band band, int progress) {
    char buf[20];
    frequency(buf, sizeof(buf), band, centre);
    header(g, icon, "ORCA SPECTRUM", buf, cyan);
    const char *details[] = {"65 BINS / PEAK", "80 SWEEPS", "60 s / 10 Hz", "ACTIVITY LOG"};
    for (int i = 0; i < int(Mode::Count); ++i) {
        const int y = 23 + i * 25;
        const bool selected = i == int(mode);
        const auto accent = selected ? cyan : grey;
        if (selected) g.fillRect(7, y, 306, 22, grid);
        g.drawRect(7, y, 306, 22, selected ? cyan : grid);
        for (int j = 0; j < 9; ++j) {
            const int h = 2 + (j * 7 + j * j) % 12;
            if (i == 0) g.drawFastVLine(16 + 2 * j, y + 18 - h, h, accent);
            else if (i == 1) g.drawFastHLine(16 + j % 4, y + 3 + j * 2, 10 + j % 6, accent);
            else if (i == 3) g.drawFastVLine(16 + 2 * j, y + (j == 4 ? 4 : 9), j == 4 ? 14 : 4, accent);
            else g.drawPixel(16 + 2 * j, y + 18 - h, accent);
        }
        label(g, 43, y + 7, ice, titles[i]);
        label(g, 203, y + 7, accent, details[i]);
        if (selected) label(g, 299, y + 7, cyan, ">");
    }
    for (int i = 0; i < int(Band::Count); ++i) {
        const int x = 8 + 77 * i;
        const int khz = frequencyKHz(Band(i), centre);
        snprintf(buf, sizeof(buf), "%d.%02d", khz / 1000, khz % 1000 / 10);
        label(g, x + 17, 126, i == int(band) ? cyan : grey, buf);
        g.drawFastHLine(x, 139, 72, i == int(band) ? cyan : grid);
    }
    footer(g, "G14 TAP NEXT MODE", "G14 HOLD 500ms OPEN", "G0 TAP NEXT BAND", "G0 HOLD 800ms EXIT", progress);
}

void axis(TFT_eSprite &g, Band band) {
    char buf[16];
    for (int i = 0; i < 3; ++i) {
        const int khz = frequencyKHz(band, i * centre);
        snprintf(buf, sizeof(buf), "%d.%02d%s", khz / 1000, khz % 1000 / 10, i == 2 ? " MHz" : "");
        label(g, i == 0 ? 30 : i == 1 ? 153 : 256, 122, i == 1 ? cyan : grey, buf);
    }
}

// Format half-dB values using integer arithmetic only.
struct Half {
    char text[10];
    explicit Half(int value) {
        snprintf(text, sizeof(text), "%s%d.%d", value < 0 ? "-" : "", abs(value) / 2, (abs(value) % 2) * 5);
    }
};

int plotY(int dbm2) {
    return 43 + min(72, max(0, (-60 - dbm2) * 72 / 180));
}

void graph(TFT_eSprite &g, const Sweep &s, Band band) {
    char buf[36];
    snprintf(buf, sizeof(buf), "RSSI %s", Half(s.reading.dbm2).text);
    label(g, 8, 26, ice, buf);
    snprintf(buf, sizeof(buf), "FLOOR %s", Half(s.noise).text);
    label(g, 106, 26, cyan, buf);
    if (s.best == unset) label(g, 211, 26, grey, "PEAK --");
    else {
        snprintf(buf, sizeof(buf), "PEAK %s dBm", Half(s.best).text);
        label(g, 211, 26, ice, buf);
    }
    for (int row = 0; row < 4; ++row) {
        const int y = 43 + row * 24;
        snprintf(buf, sizeof(buf), "-%d", 30 + 30 * row);
        label(g, 4, y - 3, grey, buf);
        g.drawFastHLine(32, y, 280, grid);
    }
    for (int x = 43; x <= 299; x += 32) g.drawFastVLine(x, 43, 73, grid);
    for (int i = 0; i < bins; ++i) {
        const int x = 42 + i * 4;
        if (s.level[i] != unset) {
            const int y = plotY(s.level[i]);
            g.fillRect(x, y, 3, 116 - y, cyan);
        }
        if (s.peak[i] != unset) g.drawFastHLine(x, plotY(s.peak[i]), 3, ice);
    }
    const int floorY = plotY(s.noise);
    for (int x = 32; x < 310; x += 6) g.drawFastHLine(x, floorY, 3, grey);
    g.drawFastHLine(41 + s.cursor * 4, 117, 5, ice);
    axis(g, band);
    label(g, 8, 137, grey, "PEAK AT");
    if (s.best != unset) {
        frequency(buf, sizeof(buf), band, s.bestBin);
        label(g, 60, 137, ice, buf);
    } else label(g, 60, 137, grey, "--");
    label(g, 180, 137, cyan, "65 BINS / 25 kHz STEP");
}

void diagnostics(TFT_eSprite &g, const Sweep &s, bool online, Band band, const History *h,
                 const Sentinel *sentinel, int inspect) {
    const auto &p = bruceConfigPins.CC1101_bus;
    char buf[48];
    label(g, 10, 27, cyan, "STATUS REGISTERS");
    label(g, 174, 27, cyan, "RUNTIME PINS");
    g.drawFastHLine(10, 39, 300, grid);
    g.drawFastVLine(160, 27, 71, grid);
    const char *names[] = {"PARTNUM   0x30", "VERSION   0x31", "MARCSTATE 0x35"};
    const unsigned values[] = {s.reading.part, s.reading.version, s.reading.state};
    for (int i = 0; i < 3; ++i) {
        label(g, 10, 48 + 19 * i, grey, names[i]);
        snprintf(buf, sizeof(buf), "0x%02X", values[i]);
        label(g, 117, 48 + 19 * i, ice, online ? buf : "--");
    }
    snprintf(buf, sizeof(buf), "SCK  %-3d   CS   %d", int(p.sck), int(p.cs));
    label(g, 174, 48, ice, buf);
    snprintf(buf, sizeof(buf), "MOSI %-3d   MISO %d", int(p.mosi), int(p.miso));
    label(g, 174, 67, ice, buf);
    snprintf(buf, sizeof(buf), "GDO0 %-3d   GDO2 %s", int(p.io0), p.io2 == GPIO_NUM_NC ? "NC" : "SET");
    label(g, 174, 86, ice, buf);
    g.drawFastHLine(10, 103, 300, grid);
    if (!online) {
        label(g, 57, 119, coral, "CC1101 NOT FOUND", 2);
        return;
    }
    const int bin = inspect >= 0 ? inspect : s.cursor;
    const int level = inspect >= 0 ? s.level[bin] : s.reading.dbm2;
    const unsigned raw = inspect >= 0 ? uint8_t(level + 148) : s.reading.raw;
    frequency(buf, sizeof(buf), band, bin);
    label(g, 10, 112, ice, buf);
    snprintf(buf, sizeof(buf), "RSSI 0x%02X %s dBm", raw, Half(level).text);
    label(g, 174, 112, cyan, buf);
    if (sentinel) {
        if (sentinel->floor == unset) label(g, 10, 132, grey, "LEARNING FLOOR");
        else {
            snprintf(buf, sizeof(buf), "FLOOR %s dBm", Half(sentinel->floor).text);
            label(g, 10, 132, cyan, buf);
            snprintf(buf, sizeof(buf), "TRIGGER +%s dB", Half(sentinel->threshold).text);
            label(g, 174, 132, ice, buf);
        }
        return;
    }
    if (h) {
        const auto stats = h->stats();
        snprintf(buf, sizeof(buf), "MIN %s dBm", Half(stats.low).text);
        label(g, 10, 132, cyan, buf);
        snprintf(buf, sizeof(buf), "MAX %s dBm", Half(stats.high).text);
        label(g, 174, 132, ice, buf);
        return;
    }
    snprintf(buf, sizeof(buf), "FLOOR %s dBm", Half(s.noise).text);
    label(g, 10, 132, cyan, buf);
    if (s.best == unset) label(g, 174, 132, grey, "PEAK --");
    else {
        snprintf(buf, sizeof(buf), "PEAK %s dBm", Half(s.best).text);
        label(g, 174, 132, ice, buf);
    }
}

// Re-map all rows against one displayed scale, preserving the original samples.
constexpr uint16_t palette[] = {
    0x0000, 0x0042, 0x0064, 0x00C7, 0x014B, 0x01F0, 0x02D4, 0x03FA,
    0x055C, 0x073F, 0x57DF, 0xA7FF, 0xE7BF, 0xFFFF, 0xFC12, coral
};
int shade(int encoded, int floor) {
    return min(15, max(0, (minimum + encoded - floor) / 4));
}

void waterfall(TFT_eSprite &g, const Waterfall &w, const Sweep &s, Band band) {
    char buf[40];
    snprintf(buf, sizeof(buf), "RSSI %s", Half(s.reading.dbm2).text);
    label(g, 8, 25, ice, buf);
    if (s.best != unset) {
        const int khz = frequencyKHz(band, s.bestBin);
        snprintf(buf, sizeof(buf), "PEAK %s dBm @ %d.%03d MHz", Half(s.best).text, khz / 1000, khz % 1000);
        label(g, 116, 25, ice, buf);
        const int x = 43 + s.bestBin * 4;
        g.drawFastHLine(x - 2, 35, 5, ice);
        g.drawPixel(x, 36, ice);
    } else label(g, 116, 25, grey, "PEAK --");
    g.drawRect(41, 37, 260, 82, grid);
    label(g, 8, 38, cyan, "NOW");
    label(g, 8, 109, grey, "-79");
    for (int y = 0; y < w.count; ++y) {
        const uint8_t *row = w.row(y);
        for (int x = 0; x < Waterfall::width;) {
            const int start = x, index = shade(row[x++], s.noise);
            while (x < Waterfall::width && shade(row[x], s.noise) == index) ++x;
            g.drawFastHLine(42 + start * 2, 38 + y, (x - start) * 2, palette[index]);
        }
    }
    if (!w.count) label(g, 111, 74, grey, "FIRST SWEEP ...");
    axis(g, band);
    snprintf(buf, sizeof(buf), "FLOOR %s", Half(s.noise).text);
    label(g, 8, 137, ice, buf);
    for (int i = 0; i < 16; ++i) g.fillRect(94 + i * 7, 138, 7, 6, palette[i]);
    snprintf(buf, sizeof(buf), "%s dBm", Half(s.noise + 60).text);
    label(g, 216, 137, ice, buf);
}

void history(TFT_eSprite &g, const History &h, Band band, bool frozen) {
    const auto stats = h.stats();
    char buf[48];
    snprintf(buf, sizeof(buf), "MIN %s", Half(stats.low).text);
    label(g, 10, 26, grey, buf);
    snprintf(buf, sizeof(buf), "AVG %s", Half(stats.average).text);
    label(g, 117, 26, cyan, buf);
    snprintf(buf, sizeof(buf), "MAX %s dBm", Half(stats.high).text);
    label(g, 222, 26, ice, buf);
    for (int i = 0; i <= 4; ++i) {
        const int x = 10 + i * 75;
        g.drawFastVLine(x, 43, 73, grid);
        snprintf(buf, sizeof(buf), "-%ds", 60 - i * 15);
        label(g, i == 4 ? 292 : x, 120, grey, i == 4 ? "NOW" : buf);
    }
    for (int y = 43; y <= 115; y += 24) g.drawFastHLine(10, y, 301, grid);
    // Two samples per column. Preserve short spikes instead of decimating.
    int previous = plotY(h.at(0));
    for (int age = 0; age < h.count; age += 2) {
        const int a = plotY(h.at(age));
        const int b = age + 1 < h.count ? plotY(h.at(age + 1)) : a;
        const int top = min(previous, min(a, b)), bottom = max(previous, max(a, b));
        const int x = 309 - age / 2;
        if (bottom < 115) g.drawFastVLine(x, bottom + 1, 115 - bottom, 0x0109);
        g.drawFastVLine(x, top, bottom - top + 1, cyan);
        previous = b;
    }
    const int cursor = 309 - h.age / 2;
    if (frozen) g.drawFastVLine(cursor, 41, 76, ice);
    g.fillRect(cursor - 2, plotY(h.at(h.age)) - 2, 5, 5, ice);
    frequency(buf, sizeof(buf), band, centre);
    label(g, 10, 136, cyan, buf);
    if (frozen)
        snprintf(buf, sizeof(buf), "-%d.%ds   %s dBm", h.age / 10, h.age % 10, Half(h.at(h.age)).text);
    else snprintf(buf, sizeof(buf), "LIVE   %s dBm", Half(h.at(0)).text);
    label(g, 116, 136, ice, buf);
    snprintf(buf, sizeof(buf), "%d.%ds", (h.count - 1) / 10, (h.count - 1) % 10);
    label(g, 269, 136, grey, buf);
}

void sentinelView(TFT_eSprite &g, const Sentinel &s, Band band, int level, bool frozen) {
    char buf[52];
    const bool flash = !frozen && s.alert() && ((s.elapsed - s.event(0).time) / 180) % 2 == 0;
    frequency(buf, sizeof(buf), band, centre);
    label(g, 9, 26, grey, buf);
    label(g, 113, 26, flash ? coral : cyan, s.repeating() ? "REPEATING" : s.alert() ? "RF ACTIVITY" : "MONITOR");
    snprintf(buf, sizeof(buf), "EVENTS %lu", (unsigned long)s.total);
    label(g, 208, 26, ice, buf);
    if (flash) g.drawRect(4, 39, 312, 51, coral);
    snprintf(buf, sizeof(buf), "%s dBm", Half(level).text);
    label(g, 10, 45, ice, buf, 2);
    if (s.floor == unset) {
        label(g, 167, 47, cyan, "LEARNING FLOOR");
        g.drawFastHLine(10, 77, s.fill * 299 / Sentinel::window, cyan);
    } else {
        snprintf(buf, sizeof(buf), "FLOOR %s dBm", Half(s.floor).text);
        label(g, 167, 45, grey, buf);
        snprintf(buf, sizeof(buf), "TRIGGER +%s dB", Half(s.threshold).text);
        label(g, 167, 59, cyan, buf);
        const int delta = level - s.floor;
        snprintf(buf, sizeof(buf), "DELTA %s%s dB", delta >= 0 ? "+" : "", Half(delta).text);
        label(g, 10, 65, cyan, buf);
        const int scale = max(72, s.threshold * 2);
        g.fillRect(10, 79, 300, 4, grid);
        if (delta > 0) g.fillRect(10, 79, max(1, min(300, delta * 300 / scale)), 4, flash ? coral : cyan);
        g.drawFastVLine(10 + s.threshold * 300 / scale, 76, 10, ice);
    }
    g.drawFastHLine(9, 94, 302, grid);
    if (!s.count) {
        label(g, 10, 107, grey, "SESSION LOG  /  NO SPIKES YET");
        return;
    }
    snprintf(buf, sizeof(buf), "LOG %02d/%02d    TIME       RSSI       RISE", s.selected + 1, s.count);
    label(g, 10, 99, grey, buf);
    for (int i = 0; i < 3 && s.selected + i < s.count; ++i) {
        const auto &e = s.event(s.selected + i);
        snprintf(buf, sizeof(buf), "%s SPIKE       %6lus    %s dBm   +%s dB",
                 i ? " " : ">", (unsigned long)(e.time / 1000), Half(e.level).text, Half(e.delta).text);
        label(g, 10, 112 + i * 12, i ? grey : flash ? coral : ice, buf);
    }
}

constexpr int logRows = 6;

void sentinelLog(TFT_eSprite &g, const Sentinel &s, int page, int progress) {
    char buf[48];
    snprintf(buf, sizeof(buf), "EVENTS %lu", (unsigned long)s.total);
    label(g, 10, 28, cyan, buf);
    g.drawFastHLine(10, 42, 300, grid);
    if (!s.count) {
        label(g, 82, 68, ice, "NO EVENTS YET", 2);
        label(g, 100, 96, grey, "SESSION LOG IS EMPTY");
    } else {
        snprintf(buf, sizeof(buf), "PAGE %d/%d", page + 1, (s.count + logRows - 1) / logRows);
        label(g, 254, 28, grey, buf);
        label(g, 10, 49, grey, "TIME");
        label(g, 109, 49, grey, "RSSI");
        label(g, 219, 49, grey, "RISE");
        for (int i = 0; i < logRows && page * logRows + i < s.count; ++i) {
            const auto &e = s.event(page * logRows + i);
            const int y = 63 + i * 14;
            snprintf(buf, sizeof(buf), "%lus", (unsigned long)(e.time / 1000));
            label(g, 10, y, ice, buf);
            snprintf(buf, sizeof(buf), "%s dBm", Half(e.level).text);
            label(g, 109, y, ice, buf);
            snprintf(buf, sizeof(buf), "+%s dB", Half(e.delta).text);
            label(g, 219, y, cyan, buf);
        }
    }
    footer(g, "G14 TAP BACK", s.count > logRows ? "G14 HOLD 500ms NEXT PAGE" : "",
           "G0 TAP BACK", "G0 HOLD 800ms MODES", progress);
}

void run(TFT_eSprite &g, const uint8_t *icon, Mode mode, Band band, uint8_t *workspace) {
    Receiver radio;
    Sweep sweep;
    History h{workspace};
    Waterfall w{workspace};
    Sentinel sentinel;
    const bool monitor = mode == Mode::Sentinel;
    const bool single = mode == Mode::History;
    const bool sweepMode = !monitor && !single;
    bool online = radio.open(sweep.reading, band);
    if (online) {
        sweep.accept(centre, sweep.reading.dbm2);
        if (single) h.append(sweep.reading.dbm2);
        if (monitor) sentinel.update(sweep.reading.dbm2, 0);
    } else radio.close();

    arcade::Navigation keys;
    bool frozen = false, diag = false, redraw = true;
    int logPage = -1; // Overlay only. Keep the underlying live/frozen state.
    uint32_t frame = millis(), tuned = frame, last = frame, active = 0;
    int shown = 0, bin = 0, completed = 0, inspect = -1;
    while (true) {
        bool woke = false;
        arcade::ogKeepAwake(woke);
        if (woke) {
            keys = {};
            redraw = true;
        }
        const uint32_t now = millis();
        if (!frozen) active += now - last;
        last = now;
        const auto event = keys.poll(now, !digitalRead(14), !digitalRead(0), false);
        if (event == arcade::NavEvent::Back) break;
        if (logPage >= 0) {
            if (event == arcade::NavEvent::Next || event == arcade::NavEvent::Previous)
                logPage = -1;
            else if (event == arcade::NavEvent::Open)
                logPage = (logPage + 1) * logRows < sentinel.count ? logPage + 1 : 0;
        } else if (event == arcade::NavEvent::Open) {
            diag = !diag;
            inspect = -1;
        } else if (online && event == arcade::NavEvent::Next) {
            frozen = !frozen;
            inspect = -1;
            h.age = 0;
            sentinel.selected = 0;
            sentinel.above = sentinel.below = 0;
            tuned = now;
        } else if (online && event == arcade::NavEvent::Previous) {
            if (monitor) {
                logPage = 0;
            } else if (single) {
                frozen = true;
                diag = false;
                h.older();
            } else if (diag && frozen) {
                // Inspect stored readings without retuning or contaminating peak hold.
                if (inspect < 0) inspect = sweep.cursor;
                do {
                    inspect = (inspect + 1) % bins;
                } while (sweep.level[inspect] == unset);
            } else sweep.resetPeak();
        }
        if (event != arcade::NavEvent::None) redraw = true;

        const uint32_t period = frozen ? 250u : single ? History::periodMs :
                                monitor ? Sentinel::periodMs : 0u;
        if (online && now - tuned >= period) {
            Reading current = sweep.reading;
            // Acquire a complete, settled sample before yielding to the display.
            if (sweepMode && !frozen) online = radio.tune(bin);
            if (online) online = radio.sample(current);
            if (online && !frozen) {
                sweep.reading = current;
                if (single) {
                    // A missed slot breaks continuity. Never plot two distant
                    // readings as adjacent ticks or backfill with invented data.
                    if (now - tuned >= 2 * period) h.count = h.head = 0;
                    h.append(current.dbm2);
                    redraw = true;
                } else if (monitor) {
                    if (now - tuned >= 2 * period) sentinel.above = sentinel.below = 0;
                    sentinel.update(current.dbm2, active);
                    redraw = true;
                } else {
                    sweep.accept(bin, current.dbm2);
                    // 17 and 65 are coprime. Scatter time-correlated interference
                    // and rotate the first bin without changing displayed order.
                    bin = (bin + 17) % bins;
                    if (++completed == bins) {
                        if (mode == Mode::Waterfall) {
                            w.append(sweep);
                            redraw = true;
                        }
                        completed = 0;
                        bin = (bin + 1) % bins;
                    }
                }
            }
            if (!sweepMode && !frozen && now - tuned < 2 * period) tuned += period;
            else tuned = millis();
            if (!online) {
                logPage = -1;
                radio.close();
                redraw = true;
            }
        }
        const int width = keys.progress(now, false);
        const bool streaming = online && !frozen && (mode == Mode::Live || (diag && sweepMode));
        if (redraw || (now - frame >= 33 && (streaming || width != shown))) {
            header(g, icon, logPage >= 0 ? "RF EVENT LOG" : diag ? "CC1101 DIAG" : titles[int(mode)],
                   !online ? "[ OFFLINE ]" : frozen ? "[ FROZEN ]" : "[ RX LIVE ]",
                   !online ? coral : frozen ? ice : cyan);
            if (logPage >= 0) {
                sentinelLog(g, sentinel, logPage, width);
            } else {
                if (diag) diagnostics(g, sweep, online, band, single ? &h : nullptr,
                                      monitor ? &sentinel : nullptr, inspect);
                else if (!online) {
                    g.drawRect(21, 42, 278, 81, grey);
                    label(g, 64, 54, coral, "CC1101 NOT FOUND", 2);
                    label(g, 46, 84, ice, "Check SPI wiring and RF module setting");
                    label(g, 82, 102, cyan, "Reopen the mode to retry");
                } else if (monitor) sentinelView(g, sentinel, band, sweep.reading.dbm2, frozen);
                else if (single) history(g, h, band, frozen);
                else if (mode == Mode::Waterfall) waterfall(g, w, sweep, band);
                else graph(g, sweep, band);
                footer(g, !online ? "" : frozen ? "G14 TAP RESUME" : "G14 TAP FREEZE",
                       diag ? "G14 HOLD 500ms MAIN" : "G14 HOLD 500ms DIAG",
                       !online ? "" : monitor ? "G0 TAP LOG" :
                       sweepMode && diag && frozen ? "G0 TAP NEXT BIN" : !single ? "G0 TAP RESET PEAK" :
                       h.age == h.count - 1 ? "G0 TAP LATEST" : "G0 TAP OLDER 1s",
                       "G0 HOLD 800ms MODES", width);
            }
            shown = width;
            frame = now;
            redraw = false;
        }
        delay(1);
    }
}

void selectMode(TFT_eSprite &g, const uint8_t *icon, uint8_t *workspace) {
    arcade::Navigation keys;
    Mode mode = Mode::Live;
    Band band = Band::MHz433;
    int shown = -1;
    uint32_t frame = 0;
    while (true) {
        bool woke = false;
        arcade::ogKeepAwake(woke);
        if (woke) {
            keys = {};
            shown = -1;
        }
        const uint32_t now = millis();
        const auto event = keys.poll(now, !digitalRead(14), !digitalRead(0), false);
        if (event == arcade::NavEvent::Back) return;
        if (event == arcade::NavEvent::Next) mode = Mode((int(mode) + 1) % int(Mode::Count));
        if (event == arcade::NavEvent::Previous) band = Band((int(band) + 1) % int(Band::Count));
        if (event == arcade::NavEvent::Open) {
            arcade::waitNeutral();
            run(g, icon, mode, band, workspace);
            arcade::waitNeutral();
            keys = {};
            shown = -1;
            continue;
        }
        const int width = keys.progress(now, false);
        if (shown < 0 || event != arcade::NavEvent::None || (width != shown && now - frame >= 33)) {
            menu(g, icon, mode, band, width);
            shown = width;
            frame = now;
        }
        delay(5);
    }
}
} // namespace

void show(const uint8_t (&icon)[29 * 5]) {
    arcade::InputOwner owner;
    if (!owner.acquired) return;
    tft_sprite canvas(&tft);
    auto &g = *canvas.nativeSprite();
    // Reserve once before selecting sprite depth. The modes never run concurrently.
    auto *workspace = static_cast<uint8_t *>(heap_caps_malloc(Waterfall::bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (workspace && allocate(g)) {
        g.setTextDatum(TL_DATUM);
        selectMode(g, icon, workspace);
        g.deleteSprite();
    } else displayError("Spectrum: low memory", true);
    heap_caps_free(workspace);
    returnToMenu = true;
}
} // namespace orcaSpectrum
#endif
