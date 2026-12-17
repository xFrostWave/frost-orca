#include "ocean_run.h"

#ifdef ORCA_COMPANION_AVAILABLE
namespace arcade {
namespace ocean {
struct IceWorld {
    static constexpr int columns = 12, rows = 6, paddleY = 123, half = 28;
    static constexpr float maxSpeed = 234;
    uint8_t ice[rows][columns]{};
    static_assert(sizeof(ice) == 72, "Ice field must stay byte-packed");
    float paddle = 160, velocity = 0, x = 160, y = paddleY - 3, dx = 0.5f, dy = -0.8660254f;
    unsigned lives = 3, combo = 0, countdown = 1500;

    IceWorld() {
        for (int j = 0; j < rows; ++j)
            for (int i = 0; i < columns; ++i)
                ice[j][i] = (esp_random() % 10 < unsigned(5 - j / 2)) ? 2 : 1;
    }
    int oxygenBar() const { return 0; }
    void hints(tft_sprite &g, uint16_t pri) const { footer(g, "G0 LEFT", "G14 RIGHT", pri); }

    void strike(RunResult &r, float oldX, float oldY) {
        if (y > 95) return;
        // Sweep the radius-two ball against the expanded cell at each microstep.
        const int col = int(x - 9) / 25, row = int(y - 32) / 10;
        for (int j = row > 0 ? row - 1 : 0; j <= row && j < rows; ++j) {
            for (int i = col > 0 ? col - 1 : 0; i <= col && i < columns; ++i) {
                if (!ice[j][i]) continue;
                const int l = 9 + i * 25, t = 32 + j * 10;
                if (x < l || x > l + 25 || y < t || y > t + 10) continue;
                if (oldY < t || oldY > t + 10) {
                    dy = -dy;
                    y = oldY;
                } else if (oldX < l || oldX > l + 25) {
                    dx = -dx;
                    x = oldX;
                } else continue;
                if (!--ice[j][i]) {
                    ++combo;
                    if (combo > r.longestCombo) r.longestCombo = combo;
                    r.score += 10 + 5 * combo;
                    if (++r.blocksDestroyed == rows * columns) r.completed = true;
                }
                return;
            }
        }
    }

    void step(RunResult &r, const Controls &c, unsigned dt) {
        const float target = c.direction() == left ? -210 : c.direction() == action ? 210 : 0;
        const float speed = r.blocksDestroyed >= 55 ? maxSpeed : 124 + 2 * r.blocksDestroyed;
        // 234 px/s * 64 ms < 15 px. At most 16 substeps, each shorter than 1 px.
        const unsigned n = dt / 4 + (dt % 4 != 0);
        if (!n) return;
        const float seconds = dt * 0.001f / n;
        for (unsigned k = 0; k < n; ++k) {
            velocity += (target - velocity) * 16 * seconds;
            paddle += velocity * seconds;
            if (paddle < 34 || paddle > 286) {
                paddle = paddle < 34 ? 34 : 286;
                velocity = 0;
            }
            if (countdown) {
                x = paddle;
                y = paddleY - 3;
                continue;
            }
            const float oldX = x, oldY = y;
            x += dx * speed * seconds;
            y += dy * speed * seconds;
            if (x < 5 || x > 314) {
                x = x < 5 ? 5 : 314;
                dx = -dx;
            }
            if (y < 32) {
                y = 32;
                dy = fabsf(dy);
            }
            strike(r, oldX, oldY);
            if (r.completed) return;
            if (dy > 0 && oldY < paddleY - 2 && y >= paddleY - 2 && fabsf(x - paddle) <= half + 2) {
                dx = (x - paddle) * 0.028f;
                if (fabsf(dx) < 0.14f) dx = dx < 0 ? -0.14f : 0.14f;
                dy = -sqrtf(1 - dx * dx);
                y = paddleY - 3;
                combo = 0;
            }
            if (y >= 148) {
                combo = 0;
                if (!--lives) r.completed = true;
                else {
                    countdown = 1300;
                    dx = lives == 2 ? -0.5f : 0.5f;
                    dy = -0.8660254f;
                    x = paddle;
                    y = paddleY - 3;
                }
                return;
            }
        }
        countdown = countdown > dt ? countdown - dt : 0;
    }

    void draw(tft_sprite &g, const RunResult &r, uint8_t skin, uint16_t pri) const {
        g.fillScreen(0x0043);
        g.setTextSize(1);
        char label[36];
        snprintf(label, sizeof(label), "LIVES %u", lives);
        text(g, 7, 21, label, lives == 1 ? 0xF9CB : TFT_WHITE);
        snprintf(label, sizeof(label), "%lu / 72", (unsigned long)r.blocksDestroyed);
        text(g, 160, 21, label, pri, TC_DATUM);
        snprintf(label, sizeof(label), "COMBO x%u", combo);
        text(g, 313, 21, label, 0xFE00, TR_DATUM);
        const uint16_t tint[] = {0x565F, 0x24DC, 0x1C38, 0x1395, 0x12D1, 0x0A4D};
        for (int j = 0; j < rows; ++j) {
            for (int i = 0; i < columns; ++i) {
                if (!ice[j][i]) continue;
                const int bx = 11 + i * 25, by = 34 + j * 10;
                g.fillRect(bx, by, 22, 7, tint[j]);
                ogHLine(g, bx, by, 22, pri);
                if (ice[j][i] == 2) {
                    g.drawRect(bx, by, 22, 7, TFT_WHITE);
                    g.drawLine(bx + 8, by + 5, bx + 12, by + 1, TFT_WHITE);
                }
            }
        }
        if (countdown) {
            snprintf(label, sizeof(label), "LAUNCH %u", (countdown + 499) / 500);
            text(g, 160, 100, label, TFT_WHITE, TC_DATUM);
        }
        const int centre = int(paddle);
        ogHLine(g, centre - half, paddleY, 2 * half + 1, pri);
        ogHLine(g, centre - half + 4, paddleY + 1, 2 * half - 7, TFT_WHITE);
        ogDrawAlbinoOrcaSide(g, centre - 15, 126, pri, r.elapsedMs / 100, skin, r.elapsedMs);
        g.fillCircle(int(x), int(y), 2, 0xFE00);
        g.drawPixel(int(x), int(y) - 1, TFT_WHITE);
    }
};
} // namespace ocean

RunResult playIce(tft_sprite &g, uint16_t pri, const Session &s) {
    return ocean::play<ocean::IceWorld>(g, pri, s, Ice);
}
} // namespace arcade
#endif
