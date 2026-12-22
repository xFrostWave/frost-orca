#pragma once
#include <stdint.h>

namespace frostUI {
enum class MascotMode : uint8_t {
    Beacon, Wifi, Bluetooth, Wave, Nfc, Infrared, Gears, Folders, Orca, Arcade, Spectrum, Heart, Ping
};

struct MascotPose {
    MascotMode mode;
    int tick; // 40 ms dashboard frames
    int x, y, turns;
};

// One revolution is 64 ticks. Integer half-parabolas keep the RF curve and
// the swimmer in phase without floats or a trigonometric lookup table.
constexpr int wave(int phase, int radius) {
    const int t = phase & 31;
    const int value = (radius * t * (32 - t) + 128) / 256;
    return (phase & 32) ? -value : value;
}

constexpr MascotPose poseAt(MascotMode mode, uint32_t age) {
    using M = MascotMode;
    // Only parent entries appear in the dashboard. Preview the nested
    // modules without adding rows or changing their launch callbacks.
    if (mode == M::Orca) {
        constexpr M sequence[] = {M::Arcade, M::Spectrum, M::Heart, M::Ping};
        mode = sequence[(age / 2400) % 4];
        age %= 2400;
    } else if ((mode == M::Wifi || mode == M::Bluetooth) && age % 8000 >= 6400) {
        mode = M::Ping;
        age = age % 8000 - 6400;
    }
    const int t = int(age / 40);
    MascotPose pose{mode, t, 9 + wave(t, 2), 11 + wave(t, 1), 0};
    if (mode == M::Wave) {
        pose.x += wave(t, 1);
        pose.y = 10 + wave(2 * (pose.x + 17) - 2 * t, 2);
    } else if (mode == M::Infrared || mode == M::Nfc) {
        pose.x -= 4;
    } else if (mode == M::Folders) {
        pose.x += wave(t, 2);
        pose.y += wave(2 * t, 2);
    } else if (mode == M::Arcade) {
        const int step = t % 60;
        if (step < 36) {
            pose.y = 13 - step * (36 - step) * 5 / 324;
            pose.turns = step >= 9 && step < 27 ? 1 + (step - 9) / 6 : 0;
        } else pose.y = 13;
    } else if (mode == M::Heart) {
        pose.y = 10 + wave(t * 2, 2);
    }
    return pose;
}
} // namespace frostUI
