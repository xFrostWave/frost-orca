#pragma once
#include <stdint.h>

namespace frostUI {
// fav_v1 / rec_v1 are fixed-length blobs of one-byte module IDs, zero padded.
// Never serialize a pointer, a runtime position, or a compiler-dependent struct.
template <unsigned Capacity> struct ModuleList {
    uint8_t ids[Capacity]{};

    constexpr unsigned size() const {
        unsigned n = 0;
        while (n < Capacity && ids[n]) ++n;
        return n;
    }
    constexpr int find(uint8_t id) const {
        for (unsigned i = 0; i < Capacity && ids[i]; ++i)
            if (ids[i] == id) return int(i);
        return -1;
    }
    constexpr bool toggle(uint8_t id) {
        if (!id) return false;
        int pos = find(id);
        if (pos < 0) {
            const unsigned n = size();
            if (n == Capacity) return false;
            ids[n] = id;
        } else {
            for (unsigned i = pos + 1; i < Capacity; ++i) ids[i - 1] = ids[i];
            ids[Capacity - 1] = 0;
        }
        return true;
    }
    constexpr bool promote(uint8_t id) {
        if (!id || id == ids[0]) return false;
        const int pos = find(id);
        for (int i = pos < 0 ? int(Capacity) - 1 : pos; i > 0; --i) ids[i] = ids[i - 1];
        ids[0] = id;
        return true;
    }
    constexpr void restore(const uint8_t *bytes, unsigned length, uint32_t enabled) {
        *this = {};
        if (length != Capacity) return;
        unsigned n = 0;
        for (unsigned i = 0; i < length; ++i) {
            const uint8_t id = bytes[i];
            if (id && id < 32 && (enabled & (1u << id)) && find(id) < 0) ids[n++] = id;
        }
    }
};
using Favorites = ModuleList<6>;
using Recent = ModuleList<5>;
} // namespace frostUI
