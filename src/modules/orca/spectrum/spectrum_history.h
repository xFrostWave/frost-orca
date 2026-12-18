#pragma once
#include "spectrum_radio.h"

#ifdef ORCA_CORE_AVAILABLE
#include <algorithm>

namespace orcaSpectrum {
// Offset half-dB levels fit exactly in one shared byte per sample.
struct Waterfall {
    static constexpr int width = 2 * bins - 1, height = 80;
    static constexpr int bytes = width * height;
    uint8_t *data;
    int head = 0, count = 0;

    void append(const Sweep &s) {
        head = (head + height - 1) % height;
        uint8_t *dst = data + head * width;
        // Only complete sweeps arrive here. Odd pixels interpolate adjacent
        // bins for display only. Peak detection always uses measured values.
        for (int i = 0; i < bins; ++i) {
            dst[2 * i] = s.level[i] - minimum;
            if (i) dst[2 * i - 1] = (s.level[i - 1] + s.level[i] - 2 * minimum) / 2;
        }
        if (count < height) ++count;
    }
    const uint8_t *row(int age) const { return data + ((head + age) % height) * width; }
};

struct History {
    static constexpr int periodMs = 100, perSecond = 1000 / periodMs, capacity = 60 * perSecond;
    uint8_t *data;
    int head = 0, count = 0, age = 0;

    void append(int dbm2) {
        data[head] = dbm2 - minimum;
        head = (head + 1) % capacity;
        if (count < capacity) ++count;
        age = 0;
    }
    int at(int offset) const { return minimum + int(data[(head + capacity - 1 - offset) % capacity]); }
    void older() {
        if (!count) return;
        if (age == count - 1) age = 0;
        else age = std::min(age + perSecond, count - 1);
    }
    struct Stats { int low, high, average; };
    Stats stats() const {
        if (!count) return {unset, unset, unset};
        int low = 0, high = unset, total = 0;
        for (int i = 0; i < count; ++i) {
            const int value = minimum + int(data[i]);
            low = std::min(value, low);
            high = std::max(value, high);
            total += value;
        }
        return {low, high, (total - count / 2) / count};
    }
};
static_assert(History::capacity <= Waterfall::bytes, "History exceeds session workspace");
} // namespace orcaSpectrum
#endif
