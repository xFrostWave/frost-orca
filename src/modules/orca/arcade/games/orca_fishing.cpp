#include "ocean_run.h"

#ifdef ORCA_COMPANION_AVAILABLE
namespace arcade {
namespace ocean {
struct FishingWorld {
    struct Fish {
        float x, speed;
        int rarity;
    };
    Fish fish[6] = {{48, 52, 1}, {270, -76, 2}, {240, -67, 2},
                    {84, 98, 3}, {61, 91, 3}, {254, -116, 4}};
    enum Mode { Choose, Cast, Reel, Report } mode = Choose;
    unsigned zone = 0, attempts = 6, target = 0, streak = 0, combo = 0;
    uint32_t age = 0;
    float tension = 0, line = 0;
    bool perfect = false;
    const char *report = "";

    int oxygenBar() const { return 0; }
    int reach(int i) const { return 25 - 2 * fish[i].rarity; }

    void finish(RunResult &r, const char *reason) {
        if (reason) {
            combo = streak = 0;
            report = reason;
        } else {
            ++r.catches;
            ++combo;
            streak = perfect ? streak + 1 : 0;
            if (perfect) ++r.perfectCatches;
            if (streak > r.longestPerfect) r.longestPerfect = streak;
            r.score += 30 * fish[target].rarity + (perfect ? 40 : 0) + (combo - 1) * 10;
            report = perfect ? "PERFECT!" : "LANDED!";
        }
        --attempts;
        age = 0;
        mode = Report;
    }

    void step(RunResult &r, const Controls &c, unsigned dt) {
        age += dt;
        for (auto &f : fish) {
            f.x += f.speed * dt * 0.001f;
            if (f.x < 32 || f.x > 288) {
                f.x = f.x < 32 ? 32 : 288;
                f.speed = -f.speed;
            }
        }
        switch (mode) {
        case Choose:
            if (c.tap == left) zone = (zone + 1) % 3;
            if (c.tap == action) {
                mode = Cast;
                age = 0;
            }
            break;
        case Cast:
            if (c.tap == action) {
                target = 2 * zone;
                const float d0 = fabsf(fish[target].x - 160), d1 = fabsf(fish[target + 1].x - 160);
                if (d1 < d0) ++target;
                const float d = fabsf(fish[target].x - 160);
                if (d > reach(target)) finish(r, "MISSED");
                else {
                    perfect = d <= 7;
                    mode = Reel;
                    age = 0;
                    tension = 18;
                    line = 0;
                }
            } else if (age >= 8000) finish(r, "TOO LATE");
            break;
        case Reel:
            if (c.direction() == action) {
                tension += (0.067f + 0.009f * fish[target].rarity) * dt;
                line += dt * 0.063f;
            } else {
                tension -= dt * 0.11f;
                line -= dt * 0.012f;
                if (tension < 0) tension = 0;
                if (line < 0) line = 0;
            }
            if (tension >= 100) finish(r, "LINE SNAPPED");
            else if (line >= 100) finish(r, nullptr);
            else if (age >= 6500) finish(r, "ESCAPED");
            break;
        case Report:
            if (age >= 950) {
                if (!attempts) r.completed = true;
                else mode = Choose;
            }
            break;
        }
    }

    void draw(tft_sprite &g, const RunResult &r, uint8_t skin, uint16_t pri) const {
        const auto ms = r.elapsedMs;
        const uint16_t gold = 0xFE00, muted = 0x74B3;
        const uint16_t colors[] = {0xFFFF, 0xFFFF, 0x07FF, 0xC47F, gold};
        const char *zones[] = {"SHALLOW", "MID", "DEEP"};
        g.fillScreen(0x0043);
        g.setTextSize(1);
        for (int i = 0; i < 3; ++i) {
            const int y = 55 + i * 24;
            g.fillRect(0, y, 320, 24, i == int(zone) ? 0x01A9 : i ? 0x0085 : 0x00E7);
            ogHLine(g, 0, y, 320, i == int(zone) ? pri : 0x0189);
            text(g, 5, y + 8, i == 0 ? "1" : i == 1 ? "2" : "3", i == int(zone) ? pri : muted);
        }
        for (unsigned i = 0; i < 18; ++i)
            g.drawCircle(18 + i * 83 % 295, 124 - (ms / 54 + 31 * i) % 66, 1 + i % 2, 0x0330);
        ogDrawAlbinoOrcaSide(g, 24, 28 + int(ms / 400 % 2), pri, ms / 100, skin, ms);
        char buf[40];
        snprintf(buf, sizeof(buf), "%s   CASTS %u   COMBO x%u", zones[zone], attempts, combo);
        text(g, 312, 26, buf, TFT_WHITE, TR_DATUM);
        const int y = 67 + zone * 24;
        if (mode == Cast || mode == Reel) {
            const int hook = mode == Reel ? y - int((y - 54) * line / 100) : y;
            g.drawLine(53, 41, 160, 48, muted);
            ogVLine(g, 160, 48, hook - 47, TFT_WHITE);
            g.drawCircle(160, hook, 3, gold);
            if (mode == Reel) ogDrawFish(g, 155, hook - 3, pri, colors[fish[target].rarity]);
            else {
                g.fillRect(153, y - 10, 15, 21, 0x032C);
                ogVLine(g, 160, y - 10, 21, gold);
                ogHLine(g, 5, 127, int(310 * (8000 - age) / 8000), pri);
            }
        }
        for (unsigned i = 0; i < 6; ++i) {
            if (mode == Reel && target == i) continue;
            const int x = int(fish[i].x), fy = 62 + (i / 2) * 24 + (i % 2) * 10;
            if (mode == Cast && i / 2 == zone)
                g.drawRect(x - reach(i), fy - 4, reach(i) * 2 + 1, 9, fabsf(fish[i].x - 160) <= reach(i) ? gold : pri);
            ogDrawFish(g, x - 5, fy - 3, pri, colors[fish[i].rarity]);
        }
        if (mode == Reel) {
            text(g, 8, 135, "TENSION", TFT_WHITE);
            g.drawRect(60, 135, 102, 8, muted);
            if (tension >= 1) g.fillRect(61, 136, int(tension), 6, tension >= 75 ? 0xF9CB : gold);
            text(g, 178, 135, "REEL", pri);
            g.drawRect(210, 135, 102, 8, muted);
            if (line >= 1) g.fillRect(211, 136, int(line), 6, pri);
        } else {
            snprintf(buf, sizeof(buf), "%s   FISH %lu   PERFECT %lu",
                     mode == Report ? report : mode == Choose ? "READY" : "HOOK AT GOLD LINE",
                     (unsigned long)r.catches, (unsigned long)r.perfectCatches);
            text(g, 160, 135, buf, mode == Report ? gold : pri, TC_DATUM);
        }
    }

    void hints(tft_sprite &g, uint16_t pri) const {
        if (mode == Reel) footer(g, "HOLD G14 REEL", "RELEASE EASE", pri);
        else if (mode == Cast) footer(g, "G14 HOOK", "AIM AT GOLD", pri);
        else if (mode == Report) footer(g, "RESULT", attempts ? "NEXT CAST" : "FINISHED", pri);
        else footer(g, "G0 DEPTH", "G14 CAST", pri);
    }
};
} // namespace ocean

RunResult playFishing(tft_sprite &g, uint16_t pri, const Session &s) {
    return ocean::play<ocean::FishingWorld>(g, pri, s, Fishing);
}
} // namespace arcade
#endif
