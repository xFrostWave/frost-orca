#pragma once
#include "spectrum_radio.h"

#ifdef ORCA_CORE_AVAILABLE
#include <algorithm>

namespace orcaSpectrum {
// Fixed-channel, receive-only. All times use active monitoring milliseconds.
// Events report signal excursions only. The receiver cannot identify a source.
struct Sentinel {
    static constexpr int periodMs = 50, window = 51, capacity = 16;
    struct Event {
        uint32_t time;
        int16_t level, delta;
    };
    Event log[capacity]{};
    uint8_t samples[window]{};
    uint32_t total = 0, elapsed = 0;
    int head = 0, count = 0, selected = 0;
    int fill = 0, next = 0, above = 0, below = 0;
    int floor = unset, threshold = 24, first = unset;
    bool latched = false;

    const Event &event(int age) const { return log[(head + capacity - 1 - age) % capacity]; }
    bool alert() const { return count && elapsed - event(0).time < 1200; }
    bool repeating() const { return count >= 3 && elapsed - event(2).time <= 10000; }

    static int median(const uint8_t *hist) {
        int rank = window / 2 + 1;
        for (int i = 0; i < 256; ++i)
            if ((rank -= hist[i]) <= 0) return i;
        return 0;
    }

    void update(int level, uint32_t now) {
        elapsed = now;
        if (fill == window) {
            // Estimate before inserting the new reading. An isolated peak cannot
            // pull up its own reference. Persistent background steps can settle.
            uint8_t hist[256]{};
            for (auto v : samples) ++hist[v];
            const int mid = median(hist);
            floor = minimum + mid;
            for (auto &v : hist) v = 0;
            for (auto v : samples) ++hist[abs(int(v) - mid)];
            threshold = std::max(24, 6 * median(hist));
            const int delta = level - floor;
            if (latched) {
                below = delta < threshold / 2 ? below + 1 : 0;
                if (below >= 3) latched = false;
            } else if (delta >= threshold && (!count || now - event(0).time >= 750)) {
                if (above == 0) first = level;
                if (++above == 2) {
                    const int peak = std::max(level, first);
                    log[head] = {now, int16_t(peak), int16_t(peak - floor)};
                    head = (head + 1) % capacity;
                    if (count < capacity) ++count;
                    if (total < UINT32_MAX) ++total;
                    latched = true;
                    above = below = 0;
                }
            } else above = 0;
        }
        samples[next] = level - minimum;
        next = (next + 1) % window;
        if (fill < window) ++fill;
    }
};
} // namespace orcaSpectrum
#endif
