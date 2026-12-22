#include "orca_pet.h"
#include <globals.h>
#include "orca_boot.h"

// Single definition even for targets which only use the legacy saver.
namespace orcaGrid {
uint8_t curGrid[ORCA_GRID_H][ORCA_GRID_W];
uint8_t prevGrid[ORCA_GRID_H][ORCA_GRID_W];
}

#ifdef ORCA_COMPANION_AVAILABLE
#include "orca_companion_assets.h"
#include "ui/frost_theme.h"
#include "ui/mascot_effects.h"

namespace orcaCompanion {
namespace {
using orcaGrid::curGrid;
using orcaGrid::prevGrid;

enum class Motion { Swim, Leap, Rest };
struct Scene {
    Motion motion = Motion::Swim;
    uint32_t since = 0;
    int x = 35, y = 10;
    bool right = true;
    uint8_t laps = 0;
    int hudOffset = -1;
    Mood hudMood = Mood::Neutral;
    uint8_t skin = Albino;
};
Scene scene;

void pixel(int x, int y, uint8_t color) { setGridCell(curGrid, x, y, color); }

// Flush only changed same-colour runs inside the active viewport. No sprite
// allocation or separate preview buffers, even when changing costumes.
void present(int width, int height, int left, int top) {
    for (int y = 0; y < height; ++y) {
        int x = 0;
        while (x < width) {
            const uint8_t c = curGrid[y][x];
            if (prevGrid[y][x] == c) {
                ++x;
                continue;
            }
            const int first = x;
            do {
                prevGrid[y][x++] = c;
            } while (x < width && curGrid[y][x] == c && prevGrid[y][x] != c);
            tft.fillRect(left + first * 3, top + y * 3, (x - first) * 3, 3, ink[c]);
        }
    }
}

void star(int x, int y, int r, uint8_t c) {
    for (int d = -r; d <= r; ++d) {
        pixel(x + d, y, c);
        pixel(x, y + d, c);
    }
    pixel(x, y, 1);
}

void ring(int x, int y, int radius, uint8_t c) {
    int a = radius, b = 0, error = 1 - radius;
    while (a >= b) {
        for (int s : {-1, 1}) for (int v : {-1, 1}) {
            pixel(x + s * a, y + v * b, c);
            pixel(x + s * b, y + v * a, c);
        }
        ++b;
        if (error < 0) error += 2 * b + 1;
        else {
            --a;
            error += 2 * (b - a) + 1;
        }
    }
}

void particles(uint32_t ms, int width, int height) {
    const int count = scene.skin == Arctic ? 25 : 12;
    for (int i = 0; i < count; ++i) {
        int y = (ms / (90 + i * 13) + i * 17) % (height - 2) + 1;
        const int x = 3 + i * 37 % (width - 6) + swell[(ms / 260 + i) % 16];
        if (scene.skin != Arctic) y = height - 1 - y;
        const bool bright = (ms / 200 + i) % 5 == 0;
        switch (scene.skin) {
        case Arctic:
            if (i % 4 == 0) {
                star(x, y, 2, 3);
                for (int dx : {-1, 1}) for (int dy : {-1, 1}) pixel(x + dx, y + dy, 2);
            } else pixel(x, y, bright ? 1 : 5);
            break;
        case Abyss:
            if (i % 3 == 0) ring(x, y, 1 + i % 2, 5);
            else pixel(x, y, 14);
            break;
        case Neon:
            pixel(x, y, i % 2 ? 11 : 3);
            pixel(x + 1, y, bright ? 1 : 12);
            break;
        case Golden:
            star(x, y, bright ? 2 : 1, bright ? 9 : 8);
            break;
        case Eclipse:
        case Aurora:
            if (bright) star(x, y, 1, 6);
            else pixel(x, y, i % 3 ? 7 : 1);
            break;
        default: stampSnowflakeToGrid(curGrid, x, y, i % 4 == 0 ? 1 : 0, i % 3 ? 13 : 3);
        }
    }
    const int dir = scene.right ? 1 : -1;
    const int tail = scene.x + (scene.right ? 3 : 32);
    if (scene.skin == Abyss) {
        const int nose = scene.x + (scene.right ? 33 : 2);
        ring(nose, scene.y + 15, 4 + (ms / 95) % 14, 13);
    }
    if (scene.skin == Aurora || scene.skin == Neon) {
        for (int i = 0; i < 7; ++i) {
            const int step = (ms / 80 + i * 5) % 34;
            const int x = tail - dir * step;
            const int y = scene.y + 17 + 2 * swell[(step + i) % 16];
            const uint8_t c = i % 2 ? 3 : scene.skin == Aurora ? 6 : 11;
            if (scene.skin == Aurora) star(x, y, i % 2, c);
            else for (int d = 0; d < 3; ++d) pixel(x + d, y, c);
        }
    }
}

// Use the same per-column transform as the body, including in the wake dive.
void accent(int col, int row, uint8_t color, int pitch, int drop) {
    const int dx = scene.right ? 35 - col : col;
    pixel(scene.x + dx, scene.y + row + drop + pitch * (17 - dx) / 72, color);
}

template <size_t H, size_t W>
void accessory(const char (&art)[H][W], int x, int y, int pitch, int drop) {
    for (int row = 0; row < int(H); ++row) {
        for (int col = 0; col < int(W) - 1; ++col) {
            const char c = art[row][col];
            if (c != '.') accent(x + col, y + row, c <= '9' ? c - '0' : c - 'A' + 10, pitch, drop);
        }
    }
}

void decorate(uint32_t ms, int pitch, int drop, bool resting) {
    switch (scene.skin) {
    case Arctic: accessory(beanie, 1, -1, pitch, drop); break;
    case Golden:
        accessory(crown, 2, 0, pitch, drop);
        accent(4 + (ms / 120) % 11, 7, 1, pitch, drop);
        break;
    case Abyss:
        accessory(goggles, 3, 11, pitch, drop);
        if (resting) for (int i = 7; i <= 10; ++i) accent(i, 15, 4, pitch, drop);
        break;
    case Neon:
        accessory(visor, 2, 12, pitch, drop);
        accent(5 + (ms / 90) % 10, 15, 1, pitch, drop);
        break;
    case Eclipse: {
        const int top = -7 + swell[(ms / 150) % 16] / 2;
        accessory(halo, 5, top, pitch, drop);
        const int phase = (ms / 80) % 16;
        accent(15 + 5 * swell[phase], top + 2 + swell[(phase + 4) % 16], 1, pitch, drop);
        break;
    }
    default: break;
    }
}

uint32_t glyphFor(char c) {
    static constexpr uint32_t digits[] = {
        0x75557, 0x26227, 0x71747, 0x71717, 0x55711, 0x74717, 0x74757, 0x71122, 0x75757, 0x75717
    };
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c == '/') return 0x11244;
    if (c == '(') return 0x24442;
    if (c == ')') return 0x21112;
    if (c == '!') return 0x22202;
    return 0;
}

void caption(int x, const char *text, uint16_t color, int y = 7, int scale = 2) {
    for (; *text; ++text, x += 4 * scale) {
        uint32_t glyph = glyphFor(*text);
        for (int row = 4; row >= 0; --row, glyph >>= 4) {
            for (int col = 0; col < 3; ++col) {
                if (glyph & (4 >> col)) tft.fillRect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

void hud(uint32_t ms, Mood mood) {
    const int offset = (ms / 8000 % 5) * 4;
    if (scene.hudOffset == offset && scene.hudMood == mood) return;
    scene.hudMood = mood;
    scene.hudOffset = offset;
    const char *name = moodName(mood);
    tft.fillRect(0, 6, tftWidth, 12, frost[0]);
    caption(12 + offset, "FROST // ORCA", frost[3]);
    const int x = tftWidth - 12 - offset - int(strlen(name)) * 8;
    caption(x, name, frost[1]);
    tft.fillRect(x - 12, 10, 4, 4, frost[3]);
}

void change(Motion motion, uint32_t ms) {
    scene.motion = motion;
    scene.since = ms;
}

// A half traverse ends at the centre or a turn. Decisions happen only at
// those points, so a power sample never teleports the animal mid-flight.
int animate(uint32_t ms, Mood mood) {
    const uint32_t age = ms - scene.since;
    const bool playful = mood == Mood::Energetic;
    const bool tired = mood == Mood::Sleepy || mood == Mood::Tired;
    if (scene.motion == Motion::Rest) {
        scene.y = 10 + swell[age / 230 % 16] / 2;
        if (age >= (tired ? 13000u : playful ? 4800u : 8000u)) change(Motion::Swim, ms);
    } else if (scene.motion == Motion::Leap) {
        // Parabolic breach with pitch following the vertical velocity.
        const int t = min(40, int(age / 40));
        scene.x = scene.right ? 3 + 64 * t / 40 : 67 - 64 * t / 40;
        const int apex = scene.skin == Eclipse ? 9 : scene.skin == Arctic ? 3 : 1;
        scene.y = apex + (t - 20) * (t - 20) * (12 - apex) / 400;
        if (t < 10 || t >= 30) {
            const int shore = (t < 10) == scene.right ? 21 : 85;
            const int step = t < 10 ? t : t - 30;
            for (int side : {-1, 1}) {
                pixel(shore + side * (5 + step), 39, 3);
                pixel(shore + side * (6 + step), 39, 3);
                pixel(shore + side * (2 + step), 38 - step * (10 - step) / 3, 1);
            }
        }
        if (t == 40) {
            scene.right = !scene.right;
            change(Motion::Swim, ms);
            return 0;
        }
        return (scene.right ? 1 : -1) * (20 - t);
    } else {
        // Accumulate distance from the last rendered step, rather than scaling
        // all elapsed time by a newly sampled speed.
        const uint32_t pace = playful ? 48 : tired ? 116 : 72;
        const int steps = min(3, int(age / pace));
        scene.since += steps * pace;
        scene.y = 10 + swell[ms / 110 % 16];
        for (int i = 0; i < steps; ++i) {
            scene.x += scene.right ? 1 : -1;
            if (scene.x == 35 && (tired || scene.laps >= (playful ? 4 : 2))) {
                scene.laps = 0;
                change(Motion::Rest, ms);
                break;
            }
            if (scene.x == 3 || scene.x == 67) {
                scene.right = !scene.right;
                ++scene.laps;
                if (!tired && (playful || scene.laps == 1)) change(Motion::Leap, ms);
                break;
            }
        }
    }
    return 0;
}

void whale(uint32_t ms, int pitch, int drop = 0, bool quiet = false) {
    const bool resting = !drop && scene.motion == Motion::Rest;
    const int x = scene.x, y = scene.y;
    const uint8_t frame = resting ? 46 : (ms / 85) % 144;
    stampChibiToGrid(curGrid, x, y, 1, scene.right, frame);
    if (resting && !quiet) {
        const int eye = x + (scene.right ? 26 : 7);
        const int rise = (ms / 240) % 10;
        for (int i = 0; i < 2; ++i) {
            const int h = (rise + 5 * i) % 10;
            const int zx = eye + (scene.right ? 1 : -1) * (10 + h / 3);
            const int zy = y + 6 - h;
            for (int j = 0; j < 3; ++j) {
                pixel(zx + j, zy, 3);
                pixel(zx + j, zy + 2, 3);
            }
            pixel(zx + 1, zy + 1, 3);
        }
    } else if (pitch || drop) {
        // Shift one column at a time in-place. No extra pose or sprite buffer.
        for (int col = 0; col < 36; ++col) {
            const int dy = drop + pitch * (17 - col) / 72;
            if (!dy) continue;
            for (int i = 0; i < 29; ++i) {
                const int row = y + (dy > 0 ? 28 - i : i);
                pixel(x + col, row + dy, curGrid[row][x + col]);
                pixel(x + col, row, 0);
            }
        }
    }
    if (scene.skin == Aurora) {
        // Trace just outside the body, without touching any white mask cells.
        for (int col = 0; col < 36; ++col) {
            int first = -1, last = 0;
            for (int row = 0; row < 29; ++row) {
                const bool wave = col >= 26 && row >= 12 && row <= 19 && frame % 12 >= 6;
                const int sample = row - (wave ? 1 : 0);
                const uint8_t bits = pgm_read_byte(&orca_chibi_body[sample * 5 + (col >> 3)]);
                if (!(bits & (0x80 >> (col & 7)))) continue;
                if (first < 0) first = row;
                last = row;
            }
            if (first < 0) continue;
            const uint8_t hue = (ms / 130 + col) % 16 < 8 ? 3 : 6;
            accent(col, first - 1, hue, pitch, drop);
            accent(col, last + 1, hue == 3 ? 7 : 5, pitch, drop);
        }
    }
    decorate(ms, pitch, drop, resting);
}

// Quarter turns in the existing grid keep the mask, eye and accessories together.
// The 40-cell square includes the raised Eclipse halo. No second sprite.
void quarterTurn(int left, int top) {
    for (int y = 0; y < 20; ++y) for (int x = y; x < 39 - y; ++x) {
        auto &a = curGrid[top + y][left + x];
        auto &b = curGrid[top + x][left + 39 - y];
        auto &c = curGrid[top + 39 - y][left + 39 - x];
        auto &d = curGrid[top + 39 - x][left + y];
        const uint8_t tmp = d;
        d = c;
        c = b;
        b = a;
        a = tmp;
    }
}

void sleepPose(uint32_t ms, const Animation &anim) {
    const auto saved = scene;
    const int t = (ms - anim.started) / 40; // 0..49 at 25 Hz
    const int ease = min(8, min(t, 49 - t));
    const int dir = scene.right ? 1 : -1;
    // Ease away from the viewport edge to reserve space for bubbles and spins.
    const int safe = constrain(scene.x, 12, ORCA_GRID_W - 48);
    scene.x += (safe - scene.x) * ease / 8;
    scene.y += (11 - scene.y) * ease / 8;
    scene.motion = Motion::Rest;
    const int nose = scene.x + (scene.right ? 35 : 0);
    const int arc = max(0, 256 - (t - 25) * (t - 25));
    if (anim.effect == Effect::SLEEP_FLIP) {
        scene.y -= arc * (scene.skin == Eclipse ? 2 : 5) / 256;
    }
    whale(ms, 0, 0, true);
    if (anim.effect == Effect::SLEEP_BUBBLE) {
        for (int i = 0; i < 3; ++i) {
            const int age = t - 7 - i * 7;
            if (age < 0 || age > 26) continue;
            const int x = nose + dir * (5 + swell[(age + 4 * i) % 16]);
            const int y = scene.y + 17 - min(age, 23);
            if (age < 23) ring(x, y, 1 + (age + i * 2) / 10, i == 1 ? 1 : 3);
            else for (int sign : {-1, 1}) {
                pixel(x + sign * (age - 20), y, 3);
                pixel(x, y + sign * (age - 20), 1);
            }
        }
    } else if (anim.effect == Effect::SLEEP_STRETCH) {
        // Extend the tail away from the head, pulling the fin tip down.
        const int reach = arc * 4 / 256;
        for (int col = 35 + reach; col >= 20 && reach; --col) {
            const int src = max(20, col - reach);
            const int x = nose - dir * col;
            for (int y = 31; y >= 0; --y) {
                const int sy = y - (src >= 26 ? reach / 2 : 0);
                pixel(x, scene.y + y, sy < 0 ? 0 : curGrid[scene.y + sy][nose - dir * src]);
            }
        }
        if (reach) ring(nose - dir * 4, scene.y + 18, reach > 2 ? 2 : 1, 4);
    } else if (arc) {
        const int turns = constrain((t - 12) / 6, 0, 4) % 4;
        for (int i = 0; i < turns; ++i) quarterTurn(scene.x - 2, scene.y - (scene.skin == Eclipse ? 9 : 6));
        for (int i = 0; i < 3; ++i)
            pixel(nose - dir * (39 + i * 2), scene.y + 18 + swell[(i * 5 + t) % 16], i == 1 ? 1 : 3);
    }
    scene = saved;
}
} // namespace

template <size_t H, size_t W>
static CostumeArt wearable(const char (&art)[H][W], uint8_t trail) {
    return {ink, reinterpret_cast<const char *>(&art), W - 1, H, trail};
}

CostumeArt costumeArt(uint8_t skin) {
    switch (skin) {
    case Arctic: return wearable(beanie, 14);
    case Aurora: return {ink, nullptr, 0, 0, 6};
    case Abyss: return wearable(goggles, 5);
    case Neon: return wearable(visor, 11);
    case Golden: return wearable(crown, 8);
    case Eclipse: return wearable(halo, 7);
    default: return {ink, nullptr, 0, 0, 3};
    }
}

const char *moodName(Mood mood) {
    static constexpr const char *names[] = {"DRIFT", "POWERED", "PLAYFUL", "CALM", "TIRED", "SLEEPY"};
    return names[static_cast<unsigned>(mood)];
}

void beginScene(uint8_t skin) {
    scene = Scene{};
    scene.skin = skin < CostumeCount ? skin : Albino;
    memset(prevGrid, 0, sizeof(prevGrid));
    tft.fillScreen(TFT_BLACK);
}

void drawFrame(uint32_t elapsed, Mood mood, uint32_t swimTime, const Animation &animation) {
    hud(elapsed, mood);
    memset(curGrid, 0, sizeof(curGrid));
    if (animation.effect == Effect::None) {
        const int pitch = animate(swimTime, mood);
        particles(elapsed, ORCA_GRID_W, ORCA_GRID_H);
        whale(elapsed, pitch);
    } else {
        particles(elapsed, ORCA_GRID_W, ORCA_GRID_H);
        sleepPose(elapsed, animation);
    }
    present(ORCA_GRID_W, ORCA_GRID_H, 1, 26);
}

// Dashboard and saver run on the same foreground task. Borrow the current
// indexed grid only, leaving the differential history and scene state intact.
void drawDashboardMascot(tft_sprite &g, int x, int y, int w, int h, uint32_t ms, uint8_t skin,
                         const frostUI::MascotPose &pose) {
    constexpr int cols = frostUI::mascotCols, rows = frostUI::mascotRows;
    static_assert(ink[1] == frostUI::Palette::orcaBody, "Keep the Albino mask white");
    static_assert(sizeof(ink) / sizeof(*ink) == frostUI::Primary, "Effect indices overlap costume inks");
    const Scene saved = scene;
    scene.skin = skin;
    scene.right = true;
    scene.motion = Motion::Swim;
    scene.x = pose.x;
    scene.y = pose.y;
    memset(curGrid, 0, sizeof(curGrid));
    whale(ms, 0);
    for (int i = 0; i < pose.turns; ++i) quarterTurn(scene.x - 2, scene.y - 8);
    scene = saved;
    frostUI::MascotEffects effects(curGrid);
    effects.draw(pose);
    const auto &p = frostUI::palette();
    const bool mono = frostUI::currentTheme() == frostUI::Theme::Albino;
    const uint16_t colors[] = {mono ? p.secondary : p.accent, mono ? p.muted : p.secondary,
                               mono ? p.border : p.muted};

    // Integer cell boundaries give crisp nearest-neighbour scaling even at
    // non-integral magnification. Merge adjacent cells of the same ink.
    const int width = min(w, h * cols / rows);
    const int height = width * rows / cols;
    x += (w - width) / 2;
    y += (h - height) / 2;
    for (int row = 0; row < rows; ++row) {
        const int top = row * height / rows;
        for (int col = 0; col < cols;) {
            const int start = col;
            const uint8_t c = curGrid[row][col++];
            while (col < cols && curGrid[row][col] == c) ++col;
            if (!c) continue;
            const int left = start * width / cols;
            const uint16_t color = c < frostUI::Primary ? ink[c] : colors[c - frostUI::Primary];
            g.fillRect(x + left, y + top, col * width / cols - left, (row + 1) * height / rows - top, color);
        }
    }
}

static void drawPreview(uint32_t ms, uint8_t skin, const Animation &reaction) {
    scene.skin = skin;
    scene.motion = Motion::Swim;
    scene.right = true;
    scene.x = 9 + swell[(ms / 190) % 16];
    scene.y = 9 + swell[(ms / 120) % 16] / 2;
    memset(curGrid, 0, sizeof(curGrid));
    particles(ms, 54, 40);
    const auto fx = reaction.effect;
    const int t = fx == Effect::None ? 0 : int((ms - reaction.started) / 40);
    const int peak = fx == Effect::Byte ? 17 : 12;
    const int lift = max(0, 100 - (t - peak) * (t - peak));
    if (fx != Effect::None) {
        const int jump = fx == Effect::Sonar ? 7 : 5;
        scene.y -= lift * (skin == Eclipse ? 1 : jump) / 100;
        scene.x += lift * 2 / 100;
    }
    const int nose = scene.x + 35;
    if (fx == Effect::Sonar) {
        for (int i = 0; i < 3; ++i) {
            const int r = 2 * (t - 5 * i);
            if (r > 0) ring(nose, scene.y + 17, r, i == 1 ? 2 : 3);
        }
    }
    whale(ms, 0);
    if (fx == Effect::Boop) {
        const int y = 18 - t / 2;
        const int x = nose + swell[t % 16];
        for (int sign : {-1, 1}) {
            pixel(x + sign, y, 1);
            pixel(x + 2 * sign, y + 1, 3);
            pixel(x + sign, y + 2, 3);
        }
        pixel(x, y + 1, 3);
        pixel(x, y + 3, 3);
        star(x - 6, y - 2, 1, 3);
    } else if (fx == Effect::Byte) {
        if (t < 17) {
            const int x = nose + 4 - t / 3;
            const int y = 2 + (scene.y + 16) * t / 16;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -2; dx <= 2; ++dx) pixel(x + dx, y + dy, dy || dx ? 3 : 1);
        } else if (t < 24) star(nose + 2, scene.y + 18, 2, 3);
    }
    present(54, 40, 4, 23);
}

namespace {
struct Panel {
    uint32_t xp = UINT32_MAX;
    uint8_t choice = 255, happiness = 255, energy = 255;
    bool costumes = false;
    uint8_t selected = CostumeCount;
    Mood mood = Mood::Neutral;
    Feedback feedback = Feedback::None;
};
Panel panel;

// Keep formatting entirely on the stack, including on the first preview.
int drawNumber(int x, int y, uint16_t value, uint16_t color, int scale = 2) {
    char digits[6] = {};
    char *p = digits + 5;
    do {
        *--p = '0' + value % 10;
        value /= 10;
    } while (value);
    caption(x, p, color, y, scale);
    return x + (digits + 5 - p) * 4 * scale;
}

void drawStats(const StateV1 &stats) {
    const bool maxed = stats.level == maxLevel;
    const uint32_t base = levelStartXP(stats.level);
    const uint32_t progress = maxed ? stats.totalXP : stats.totalXP - base;
    const uint32_t target = maxed ? base : levelStartXP(stats.level + 1) - base;
    caption(178, "LVL", frost[1], 95, 3);
    drawNumber(226, 95, stats.level, frost[1], 3);
    if (maxed) caption(288, "MAX", frost[3], 100);
    int x = drawNumber(178, 117, progress, frost[1]);
    caption(x + 8, "/", frost[2], 117);
    x = drawNumber(x + 24, 117, target, frost[1]);
    caption(x + 8, "XP", frost[3], 117);
    const int filled = progress * 134 / target;
    tft.fillRect(178, 134, 134, 5, ink[4]);
    if (filled) tft.fillRect(178, 134, filled, 5, frost[3]);
}

void drawStatus(const StateV1 &stats, uint8_t selected, Feedback feedback) {
    tft.fillRect(178, 71, 134, 10, frost[0]);
    if (feedback == Feedback::None && !(stats.unlockedSkins & (1u << selected))) {
        caption(178, "LOCKED (LVL", frost[2], 71);
        const int x = drawNumber(274, 71, skins[selected].level, frost[2]);
        caption(x, ")", frost[2], 71);
        return;
    }
    const char *label = selected == stats.activeSkin ? "ACTIVE" : "UNLOCKED";
    uint16_t color = frost[3];
    switch (feedback) {
    case Feedback::Equipped: label = "EQUIPPED!"; break;
    case Feedback::AlreadyActive: label = "ALREADY ACTIVE"; break;
    case Feedback::Locked: label = "STILL LOCKED!"; color = frost[1]; break;
    case Feedback::SaveFailed: label = "SAVE FAILED"; color = 0xF9CB; break;
    default: break;
    }
    caption(178, label, color, 71);
}
} // namespace

void beginSelector() {
    beginScene();
    panel = Panel{};
    caption(8, "ORCA", frost[1], 5);
    caption(48, "COMPANION", frost[3], 5);
    tft.fillRect(0, 19, tftWidth, 1, ink[4]);
    for (int x : {2, 167}) for (int y : {21, 144}) {
        tft.fillRect(x == 2 ? x : x - 10, y, 11, 1, frost[3]);
        tft.fillRect(x, y == 21 ? y : y - 10, 1, 11, frost[3]);
    }
    tft.fillRect(178, 87, 134, 1, ink[4]);
    tft.fillRect(0, tftHeight - 21, tftWidth, 1, ink[4]);
}

void drawSelector(uint32_t ms, const PetSession &pet, Mood mood, uint8_t selected, Feedback feedback) {
    const auto &stats = pet.stats;
    const bool first = panel.selected == CostumeCount;
    const bool changed = first || panel.costumes != pet.costumes;
    if (changed) {
        const int y = tftHeight - 15;
        tft.fillRect(178, 23, tftWidth - 178, 62, frost[0]);
        tft.fillRect(0, y, tftWidth, 10, frost[0]);
        caption(8, "G14", frost[3], y);
        caption(40, pet.costumes ? "NEXT / HOLD EQUIP" : "NEXT / HOLD USE", frost[1], y);
        caption(tftWidth - 62, "G0", frost[3], y);
        caption(tftWidth - 38, pet.costumes ? "BACK" : "EXIT", frost[1], y);
    }
    if (panel.xp != stats.totalXP) {
        tft.fillRect(178, 94, tftWidth - 178, 46, frost[0]);
        drawStats(stats);
        panel.xp = stats.totalXP;
    }
    if (first || panel.mood != mood) {
        const char *name = moodName(mood);
        const int x = 314 - int(strlen(name)) * 8;
        tft.fillRect(234, 5, 80, 10, frost[0]);
        tft.fillRect(x - 11, 8, 4, 4, frost[3]);
        caption(x, name, frost[1], 5);
    }
    if (!pet.costumes) {
        const int x = tftWidth - 142;
        if (changed || panel.choice != pet.choice || panel.feedback != feedback) {
            static constexpr const char *actions[] = {"BOOP", "BYTE", "SONAR", "SKINS"};
            for (int i = 0; i < 4; ++i)
                tft.fillRect(x + 35 * i, 26, 29, 3, i == pet.choice ? frost[3] : ink[4]);
            tft.fillRect(x, 34, 134, 15, frost[0]);
            if (feedback == Feedback::SaveFailed) caption(x, "SAVE FAILED", 0xF9CB, 34);
            else caption(x, actions[pet.choice], frost[1], 34, 3);
        }
        if (changed || panel.happiness != pet.care.mood || panel.energy != pet.care.energy) {
            for (int i = 0; i < 2; ++i) {
                const int y = 55 + 16 * i;
                const int w = (i ? pet.care.energy : pet.care.mood) * 78 / 100;
                caption(x, i ? "ENERGY" : "MOOD", frost[1], y);
                if (w) tft.fillRect(x + 56, y + 2, w, 6, i ? frost[3] : ink[2]);
                if (w < 78) tft.fillRect(x + 56 + w, y + 2, 78 - w, 6, ink[4]);
            }
        }
    } else if (changed || selected != panel.selected) {
        for (int i = 0; i < CostumeCount; ++i) {
            const uint16_t color = stats.unlockedSkins & (1u << i) ? frost[2] : ink[4];
            tft.fillRect(178 + i * 20, 28, 14, 4, i == selected ? frost[3] : color);
        }
        tft.fillRect(178, 42, 134, 20, frost[0]);
        caption(178, skins[selected].name, stats.unlockedSkins & (1u << selected) ? frost[1] : frost[2], 42, 4);
    }
    if (pet.costumes && (changed || selected != panel.selected || panel.feedback != feedback))
        drawStatus(stats, selected, feedback);
    panel.choice = pet.choice;
    panel.costumes = pet.costumes;
    panel.happiness = pet.care.mood;
    panel.energy = pet.care.energy;
    panel.selected = selected;
    panel.mood = mood;
    panel.feedback = feedback;
    drawPreview(ms, selected, pet.reaction);
}

void drawWakeFrame(uint32_t step) {
    // Start at the last visible pose, including when waking mid-jump.
    // Keep the source rows on-grid and let pixel() clip the descending image.
    const int t = int(step);
    const int distance = ORCA_GRID_H + 8 - scene.y;
    constexpr int scale = wakeFrames * wakeFrames;
    const int drop = (distance * t * t + scale / 2) / scale;
    const int tilt = min(32, 8 * t);
    memset(curGrid, 0, sizeof(curGrid));
    whale(step * 85, scene.right ? -tilt : tilt, drop);
    const int tail = scene.x + (scene.right ? 6 : 29);
    for (int i = 0; i < 4; ++i) {
        const int x = tail + i * 3 - 4;
        const int y = scene.y + 14 + i * 3 - t * 2;
        stampSnowflakeToGrid(curGrid, x, y, i == 2 ? 0 : 2, i % 2 ? 1 : 3);
    }
    present(ORCA_GRID_W, ORCA_GRID_H, 1, 26);
}
} // namespace orcaCompanion
#endif
