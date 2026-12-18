#pragma once
#include "orca_spectrum.h"

#ifdef ORCA_CORE_AVAILABLE
#include <SPI.h>
namespace orcaSpectrum {
constexpr int bins = 65, centre = bins / 2, unset = -300;
enum class Band : uint8_t { MHz433, MHz868, MHz915, MHz315, Count };
constexpr int centresKHz[] = {433920, 868000, 915000, 315000};
static_assert(sizeof(centresKHz) / sizeof(int) == int(Band::Count), "Band table mismatch");
constexpr int frequencyKHz(Band band, int bin) {
    return centresKHz[int(band)] + (bin - centre) * 25;
}

// All RSSI levels and deltas are in half-dB units. -276..-21 maps to 0..255.
constexpr int minimum = -276;
constexpr int decode(uint8_t raw) { return (raw < 128 ? int(raw) : int(raw) - 256) - 148; }

struct Reading {
    uint8_t part = 0, version = 0, state = 0, raw = 0;
    int dbm2 = unset;
};

class Receiver {
    SPIClass *spi = nullptr;
    int cs = -1, miso = -1;
    uint8_t saved[32]{};
    Band band = Band::MHz433;
    bool configured = false;

    bool access(uint8_t header, uint8_t *data);
    bool status(uint8_t reg, uint8_t &value);
    bool idle();
    bool write(uint8_t reg, uint8_t value);
public:
    Receiver() = default;
    Receiver(const Receiver &) = delete;
    Receiver &operator=(const Receiver &) = delete;
    ~Receiver() { close(); }
    bool open(Reading &reading, Band selected = Band::MHz433);
    bool tune(int bin);
    bool sample(Reading &reading);
    void close();
};

struct Sweep {
    Reading reading;
    int16_t level[bins], peak[bins];
    int noise = unset, best = unset, bestBin = centre, cursor = centre;
    Sweep();
    void resetPeak();
    void accept(int bin, int dbm2);
};
} // namespace orcaSpectrum
#endif
