#pragma once
#include "mascot.h"
#include <stddef.h>

namespace frostUI {
// Temporary indices above the Companion's 16 inks live only in curGrid.
// Nothing here owns storage, touches the TFT, or runs in the screensaver.
constexpr int mascotCols = 54, mascotRows = 46;
enum EffectInk : uint8_t { Primary = 16, Secondary, Muted };

template <size_t H, size_t W>
class MascotEffects {
    static_assert(H >= mascotRows && W >= mascotCols, "Dashboard exceeds the shared grid");
    uint8_t (&grid)[H][W];

    constexpr bool solid(int x, int y) const {
        const int c = grid[y][x];
        return c && c < Primary;
    }

    // Leave one cell of negative space around all body and costume inks.
    constexpr void dot(int x, int y, uint8_t color) {
        if (x < 0 || x >= mascotCols || y < 0 || y >= mascotRows) return;
        if (solid(x, y) || (x && solid(x - 1, y)) || (x + 1 < mascotCols && solid(x + 1, y)) ||
            (y && solid(x, y - 1)) || (y + 1 < mascotRows && solid(x, y + 1))) return;
        grid[y][x] = color;
    }

    constexpr void spark(int x, int y, int r) {
        for (int d = -r; d <= r; ++d) {
            dot(x + d, y, Secondary);
            dot(x, y + d, Primary);
        }
    }

    constexpr void circle(int x, int y, int r, uint8_t color, bool upper = false) {
        int a = r, b = 0, error = 1 - r;
        while (a >= b) {
            for (int s = -1; s <= 1; s += 2) {
                dot(x + s * b, y - a, color);
                if (upper) continue;
                dot(x + s * b, y + a, color);
                dot(x + s * a, y + b, color);
                dot(x + s * a, y - b, color);
            }
            ++b;
            if (error < 0) error += 2 * b + 1;
            else {
                --a;
                error += 2 * (b - a) + 1;
            }
        }
    }

    constexpr void gear(int x, int y, int r, int angle) {
        circle(x, y, r, Primary);
        circle(x, y, 1, Secondary);
        for (int i = 0; i < 6; ++i) {
            const int phase = angle + i * 64 / 6;
            for (int k = r; k <= r + 2; ++k)
                dot(x + wave(phase, k), y + wave(phase + 16, k), Primary);
        }
    }

    constexpr void folder(int x, int y) {
        for (int i = 0; i < 10; ++i) {
            dot(x + i, y, Secondary);
            dot(x + i, y + 6, Primary);
            if (i < 4) dot(x + i, y - 1, Secondary);
        }
        for (int i = 1; i < 6; ++i) {
            dot(x, y + i, Primary);
            dot(x + 9, y + i, Primary);
        }
    }

public:
    constexpr explicit MascotEffects(uint8_t (&cells)[H][W]) : grid(cells) {}

    constexpr void draw(const MascotPose &pose) {
        using M = MascotMode;
        const int t = pose.tick;
        const int nose = pose.x + 35, y = pose.y + 16;
        switch (pose.mode) {
        case M::Wifi:
            for (int i = 0; i < 3; ++i) {
                const int r = 3 + (t / 2 + i * 5) % 15;
                circle(14, 18, r, r < 8 ? Primary : r < 13 ? Secondary : Muted, true);
            }
            spark(14, 18, 1);
            break;
        case M::Bluetooth:
        case M::Beacon: {
            const bool ble = pose.mode == M::Bluetooth;
            const int count = ble ? 6 : 3;
            for (int i = 0; i < count; ++i) {
                const int a = t + 64 * i / count;
                const int px = 26 + wave(a, 24), py = 23 + wave(a + 16, 19);
                spark(px, py, ((t + 7 * i) % 20 < 7) ? 1 : 0);
                dot(26 + wave(a - 2, 24), 23 + wave(a + 14, 19), Muted);
                if (ble && (t + i * 6) % 32 < 8) circle(px, py, 2, Secondary);
            }
            break;
        }
        case M::Wave:
            for (int x = 0; x < mascotCols; ++x) {
                const int phase = 2 * x - 2 * t;
                dot(x, 40 + wave(phase, 4), Primary);
                dot(x, 40 + wave(phase + 14, 2), Muted);
            }
            break;
        case M::Nfc:
            for (int i = 0; i < 3; ++i) {
                const int r = 2 + (t / 2 + i * 6) % 18;
                circle(nose + 2, y, r, r < 8 ? Primary : r < 14 ? Secondary : Muted);
            }
            break;
        case M::Infrared:
            for (int d = 2; d <= 18; ++d) {
                const int phase = (d + 8 - t % 8) % 8;
                if (phase > 2) continue;
                for (int ray = -1; ray <= 1; ++ray)
                    dot(nose + d, y + ray * (1 + d / 3), ray ? Secondary : Primary);
            }
            break;
        case M::Gears:
            gear(10, 10, 5, t / 2);
            gear(46, 37, 4, -t / 2);
            break;
        case M::Folders:
            folder(3 + wave(t, 2), 8 + wave(t + 16, 3));
            folder(41 - wave(t, 2), 35 - wave(t + 16, 3));
            break;
        case M::Arcade:
            for (int i = 0; i < 4; ++i)
                spark(5 + i * 14, 39 + wave(t * 2 + i * 17, 4), (t / 4 + i) % 3);
            break;
        case M::Spectrum:
            for (int i = 0; i < 17; ++i) {
                const int height = 7 + wave(t * 2 + i * 7, 4) + wave(t + i * 13, 2);
                for (int j = 0; j < height; ++j)
                    dot(3 + i * 3, 43 - j, j == height - 1 ? Secondary : j < 3 ? Muted : Primary);
            }
            break;
        case M::Heart: {
            const int top = 14 - t % 28 / 3;
            for (int s = -1; s <= 1; s += 2) {
                dot(44 + s, top, Primary);
                dot(44 + 2 * s, top, Primary);
                dot(44 + 3 * s, top + 1, Primary);
                for (int i = 0; i < 4; ++i) dot(44 + s * (3 - i), top + 2 + i, Secondary);
            }
            dot(44, top + 1, Primary);
            spark(8, 13, 1 + t / 6 % 2);
            break;
        }
        case M::Ping:
            circle(nose - 3, y, 3 + t % 40, t % 40 < 20 ? Primary : Secondary);
            break;
        case M::Orca: break; // Resolved to a nested preview by poseAt().
        }
    }
};
} // namespace frostUI
