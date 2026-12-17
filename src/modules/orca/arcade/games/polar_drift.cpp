#include "ocean_run.h"

#ifdef ORCA_COMPANION_AVAILABLE
namespace arcade {
namespace ocean {
struct DriftWorld {
    static constexpr int playerY = 118, spacing = 96, maxShift = 48, radius = 6;
    static constexpr float topSpeed = 104;
    struct Gate {
        float y, phase;
        int anchor, gap;
        bool crystal, close, passed;
    };
    Gate gates[3]{};
    int last = 160;
    float x = 160, vx = 0;
    unsigned streak = 0, crystals = 0, flash = 0;
    bool near = false;

    void spawn(Gate &gate, float y, unsigned cleared) {
        // Even at top speed the free interval is (96 - 32) / 104 = 615 ms.
        // Adjacent anchors differ by <=48 px. The narrowest lane always
        // contains anchor +/-14 px after subtracting sway and player radius.
        const int centre = last + int(esp_random() % (2 * maxShift + 1)) - maxShift;
        last = centre < 62 ? 62 : centre > 258 ? 258 : centre;
        const int halfWidth = cleared >= 40 ? 28 : 48 - int(cleared / 2);
        gate = {y, float(esp_random() % 628) / 100, last, halfWidth, esp_random() % 3 != 0, false, false};
    }
    DriftWorld() {
        for (int i = 0; i < 3; ++i) spawn(gates[i], 29 - i * spacing, 0);
    }
    int oxygenBar() const { return 0; }
    void hints(tft_sprite &g, uint16_t pri) const { footer(g, "G0 LEFT", "G14 RIGHT", pri); }
    int centre(const Gate &gate) const { return gate.anchor + int(8 * sinf(gate.phase)); }

    static void points(RunResult &r, unsigned amount) {
        r.score += amount > UINT32_MAX - r.score ? UINT32_MAX - r.score : amount;
    }

    void step(RunResult &r, const Controls &c, unsigned dt) {
        const float target = c.direction() == left ? -170 : c.direction() == action ? 170 : 0;
        const float speed = r.glaciersPassed >= 50 ? topSpeed : 54 + r.glaciersPassed;
        flash = flash > dt ? flash - dt : 0;
        // Integrate in <=8 ms slices to check the entire glacier crossing.
        while (dt) {
            const unsigned slice = dt < 8 ? dt : 8;
            dt -= slice;
            const float seconds = slice * 0.001f;
            vx += (target - vx) * seconds * 8;
            x += vx * seconds;
            if (x < 20 || x > 299) {
                x = x < 20 ? 20 : 299;
                vx = 0;
            }
            for (auto &gate : gates) {
                gate.y += speed * seconds;
                gate.phase += seconds * 1.9f;
                if (gate.y >= 164) spawn(gate, gate.y - 3 * spacing, r.glaciersPassed);
                const float dy = gate.y - playerY;
                if (gate.passed || dy < -16) continue;
                const float offset = fabsf(x - centre(gate));
                if (dy <= 16) {
                    const float room = gate.gap - radius - offset;
                    if (room <= 0) {
                        r.completed = true;
                        return;
                    }
                    if (room < 7) gate.close = true;
                    if (gate.crystal && fabsf(dy) < 9 && offset < 10) {
                        gate.crystal = false;
                        if (crystals < UINT32_MAX) ++crystals;
                        points(r, 15);
                    }
                } else {
                    gate.passed = true;
                    if (r.glaciersPassed < UINT32_MAX) ++r.glaciersPassed;
                    near = gate.close;
                    flash = 550;
                    if (near) streak = 0;
                    else if (streak < UINT32_MAX) ++streak;
                    if (streak > r.longestClean) r.longestClean = streak;
                    points(r, 20 + (near ? 25 : streak > 10 ? 10 : streak));
                }
            }
        }
    }

    static void shelf(tft_sprite &g, int l, int w, int y, uint16_t pri) {
        const int top = y - 10, bottom = y + 10;
        g.fillRect(l, top, w, 21, 0x1271);
        for (int i = l; i + 14 < l + w; i += 15) {
            const int ridge = i + 6 + (i % 7);
            g.fillTriangle(i, top, i + 14, top, ridge, y + 8, 0x44DC);
            g.drawLine(i, top, ridge, y + 8, 0x3417);
        }
        ogHLine(g, l, top, w, TFT_WHITE);
        ogHLine(g, l, bottom, w, pri);
        ogVLine(g, l == 0 ? w - 1 : l, top, 21, TFT_WHITE);
    }

    void draw(tft_sprite &g, const RunResult &r, uint8_t skin, uint16_t pri) const {
        g.fillScreen(0x0045);
        g.setTextSize(1);
        for (unsigned i = 0; i < 38; ++i) {
            const int px = 5 + (i * 89) % 309;
            const int py = 33 + (i * 31 + r.elapsedMs / (9 + i % 7)) % 111;
            ogVLine(g, px, py, 2 + i % 5, 0x01EE);
        }
        for (const auto &gate : gates) {
            const int y = int(gate.y);
            if (y < 11 || y > 159) continue;
            const int a = centre(gate);
            shelf(g, 0, a - gate.gap + 1, y, pri);
            shelf(g, a + gate.gap, 320 - (a + gate.gap), y, pri);
            if (gate.crystal) {
                g.fillTriangle(a - 5, y, a + 5, y, a, y - 7, TFT_WHITE);
                g.fillTriangle(a - 5, y, a + 5, y, a, y + 7, 0xFE00);
                g.drawLine(a, y - 6, a + 4, y, pri);
            }
        }
        ogDrawArenaOrca(g, int(x), playerY, -1.5708f + vx * 0.0035f, pri, skin, r.elapsedMs);
        g.fillRect(0, 18, 320, 14, TFT_BLACK);
        char buf[32];
        snprintf(buf, sizeof(buf), "GATES %lu", (unsigned long)r.glaciersPassed);
        text(g, 6, 21, buf, TFT_WHITE);
        if (flash && near) text(g, 160, 21, "NEAR MISS +25", 0xFE00, TC_DATUM);
        else {
            snprintf(buf, sizeof(buf), "CLEAN x%u", streak);
            text(g, 160, 21, buf, pri, TC_DATUM);
        }
        snprintf(buf, sizeof(buf), "GEMS %u", crystals);
        text(g, 314, 21, buf, 0xFE00, TR_DATUM);
    }
};
} // namespace ocean

RunResult playDrift(tft_sprite &g, uint16_t pri, const Session &s) {
    return ocean::play<ocean::DriftWorld>(g, pri, s, Drift);
}
} // namespace arcade
#endif
