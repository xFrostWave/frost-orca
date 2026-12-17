#include "ocean_run.h"

#ifdef ORCA_COMPANION_AVAILABLE
namespace arcade {
namespace ocean {
struct DiveWorld {
    struct Row {
        float y;
        int centre, halfGap;
        bool moving, oxygen;
        float phase;
    };
    Row rows[3]{};
    float x = 160, vx = 0, depth = 0, oxygen = 100;
    int previous = 160;
    unsigned count = 0;
    static constexpr int swimmerY = 68;

    void spawn(Row &row, float y) {
        const int next = previous + int(esp_random() % 145) - 72;
        previous = next < 61 ? 61 : next > 259 ? 259 : next;
        const int gap = depth >= 1000 ? 30 : 54 - int(depth * 0.024f);
        ++count;
        row = {y, previous, gap, count % 3 == 0, count % 2 == 0, float(esp_random() % 628) / 100};
    }

    DiveWorld() {
        for (unsigned i = 0; i < 3; ++i) spawn(rows[i], 151 + 91 * i);
    }

    int jelly(const Row &row) const {
        return row.centre + int(48 * sinf(row.phase));
    }

    int oxygenBar() const { return oxygen > 0 ? 1 + int(39 * oxygen / 100) : 0; }

    void step(RunResult &r, const Controls &c, unsigned dt) {
        const float seconds = dt * 0.001f;
        const float difficulty = depth >= 1000 ? 1.0f : depth * 0.001f;
        const float target = c.direction() == left ? -145 : c.direction() == action ? 145 : 0;
        vx += (target - vx) * seconds * 12;
        x += vx * seconds;
        if (x < 20 || x > 300) {
            x = x < 20 ? 20 : 300;
            vx = 0;
        }
        const float travel = seconds * (48 + difficulty * 36);
        depth += travel * 0.34f;
        r.score = uint32_t(depth);
        oxygen -= seconds * (4.8f + difficulty * 2.4f);
        for (auto &row : rows) {
            row.y -= travel;
            if (row.y < 10) spawn(row, row.y + 273);
            row.phase += seconds * (1.7f + difficulty);
            const float dy = row.y - swimmerY;
            // Collision geometry is independent of skin, fins and particles.
            if (fabsf(dy) <= 12) {
                if (row.moving ? fabsf(x - jelly(row)) <= 13 : fabsf(x - row.centre) + 5 >= row.halfGap)
                    r.completed = true;
            }
            if (row.oxygen && fabsf(dy - 31) <= 11 && fabsf(x - row.centre) <= 13) {
                row.oxygen = false;
                oxygen += 23;
                if (oxygen > 100) oxygen = 100;
            }
        }
        if (oxygen <= 0 || r.score >= 999999) r.completed = true;
    }

    void draw(tft_sprite &g, const RunResult &r, uint8_t skin, uint16_t pri) const {
        struct Layer {
            const char *name;
            uint16_t back, stone, rim, spark;
        };
        static const Layer layers[] = {
            {"ARCTIC SURFACE", 0x016B, 0x0330, 0xAEFF, 0x05BF},
            {"ICE CAVERNS", 0x108A, 0x3296, 0xBEBF, 0x747F},
            {"DARK OCEAN", 0x0003, 0x1109, 0x657B, 0x32B1},
            {"BIOLUMINESCENT ABYSS", 0x1004, 0x280B, 0xC37F, 0x07D7},
        };
        const unsigned layer = r.score < 250 ? 0 : r.score < 500 ? 1 : r.score < 1000 ? 2 : 3;
        const Layer &p = layers[layer];
        g.fillScreen(p.back);
        g.setTextSize(1);
        for (int i = 0; i < 36; ++i) {
            const int bx = 5 + (i * 79) % 308;
            const int by = 145 - int((r.elapsedMs / (18 + i % 10) + i * 23) % 120);
            if (i % 6 == 0) g.drawCircle(bx, by, 2, p.spark);
            else g.drawPixel(bx, by, p.spark);
        }
        for (int i = 0; i < 17; ++i) {
            const int y = 19 + i * 8;
            const int w = 3 + ((i + int(depth / 3)) * 13 % 9);
            g.fillRect(0, y, w, 8, p.stone);
            g.fillRect(320 - w, y, w, 8, p.stone);
        }
        for (const auto &row : rows) {
            const int y = int(row.y);
            if (row.oxygen && y >= 58 && y <= 188) {
                g.fillCircle(row.centre, y - 31, 8, 0x036D);
                g.drawCircle(row.centre, y - 31, 8, 0x07FB);
                text(g, row.centre, y - 34, "O2", TFT_WHITE, TC_DATUM);
            }
            if (y < 26 || y > 159) continue;
            if (row.moving) {
                const int j = jelly(row);
                g.fillCircle(j, y, 8, 0xB12D);
                g.drawCircle(j, y, 8, 0xF9CB);
                for (int i = -5; i <= 5; i += 5)
                    g.drawLine(j + i, y + 3, j + i + int(3 * sinf(row.phase)), y + 10, 0xFA6D);
                g.fillRect(j - 4, y - 2, 3, 2, TFT_WHITE);
                g.fillRect(j + 2, y - 2, 3, 2, TFT_WHITE);
            } else {
                const int a = row.centre - row.halfGap, b = row.centre + row.halfGap;
                g.fillRect(0, y - 6, a, 13, p.stone);
                g.fillRect(b, y - 6, 320 - b, 13, p.stone);
                ogHLine(g, 0, y - 6, a, p.rim);
                ogHLine(g, b, y - 6, 320 - b, p.rim);
                for (int i = 0; i < 320; i += 15) {
                    if (i + 14 < a || (i > b && i <= 305))
                        g.fillTriangle(i, y - 5, i + 14, y - 5, i + 6, y + i % 7, p.rim);
                }
                ogVLine(g, a, y - 6, 13, 0xF9CB);
                ogVLine(g, b, y - 6, 13, 0xF9CB);
            }
        }
        ogDrawArenaOrca(g, int(x), swimmerY, 1.5708f - vx * 0.003f, pri, skin, r.elapsedMs);
        g.fillRect(0, 18, 320, 14, TFT_BLACK);
        text(g, 6, 21, p.name, p.rim);
    }

    void hints(tft_sprite &g, uint16_t pri) const {
        footer(g, "G0 LEFT", "G14 RIGHT", pri);
    }
};
} // namespace ocean

RunResult playDive(tft_sprite &g, uint16_t pri, const Session &s) {
    return ocean::play<ocean::DiveWorld>(g, pri, s, Dive);
}
} // namespace arcade
#endif
