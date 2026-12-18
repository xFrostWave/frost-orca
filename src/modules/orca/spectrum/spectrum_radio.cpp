#include "spectrum_radio.h"
#ifdef ORCA_CORE_AVAILABLE
#include "core/bus_HAL.h"
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include <driver/gpio.h>
#include <globals.h>

namespace orcaSpectrum {
namespace {
// 26 MHz reference, continuous asynchronous RX, no sync latch, no RX timeout,
// no automatic TX transition. Calibrate each IDLE -> RX transition.
// Also save the synthesizer registers changed by tuning / auto-calibration.
struct Setting { uint8_t reg, value; };
constexpr Setting profile[] = {
    {CC1101_IOCFG0, 0x2E}, {CC1101_PKTCTRL0, 0x30}, {CC1101_CHANNR, 0},
    {CC1101_FSCTRL1, 0x06}, {CC1101_FSCTRL0, 0}, {CC1101_MDMCFG4, 0xC8},
    {CC1101_MDMCFG3, 0x93}, {CC1101_MDMCFG2, 0}, {CC1101_MCSM2, 0x07},
    {CC1101_MCSM1, 0}, {CC1101_MCSM0, 0x18}, {CC1101_AGCCTRL2, 0x43},
    {CC1101_AGCCTRL1, 0x40}, {CC1101_AGCCTRL0, 0x91}, {CC1101_FREND1, 0x56},
    {CC1101_TEST0, 0x09}, {CC1101_FSCAL2, 0x2A},
    {CC1101_FREQ2, 0}, {CC1101_FREQ1, 0}, {CC1101_FREQ0, 0},
    {CC1101_FSCAL3, 0}, {CC1101_FSCAL1, 0}, {CC1101_FSCAL0, 0},
};
constexpr unsigned count = sizeof(profile) / sizeof(profile[0]);
constexpr uint8_t idleState = 1, rxState = 13;

// The standard non-touch T-Display shares these data lines with SD.
// Reject conflicting overrides before touching any pin, including IR and Grove.
bool compatible() {
    const auto &r = bruceConfigPins.CC1101_bus;
    const auto &sd = bruceConfigPins.SDCARD_bus;
    const auto &i2c = bruceConfigPins.i2c_bus;
    if (bruceConfigPins.rfModule != CC1101_SPI_MODULE || r.sck != 12 || r.miso != 13 ||
        r.mosi != 11 || r.cs != 2 || r.io0 != 21 || r.io2 != GPIO_NUM_NC) return false;
    if (sd.mosi == r.mosi && (sd.sck != r.sck || sd.miso != r.miso)) return false;
    for (int pin : {int(r.cs), int(r.sck), int(r.mosi), int(r.miso), int(r.io0)}) {
        if (pin == bruceConfigPins.irRx || pin == bruceConfigPins.irTx || pin == i2c.sda ||
            pin == i2c.scl || pin == sd.cs || pin == bruceConfigPins.PN532_bus.cs) return false;
    }
    return true;
}
} // namespace

// One short transaction per register. Never end the shared bus or change
// SmartRC's singleton, saved RF settings or last TX/RX mode.
bool Receiver::access(uint8_t header, uint8_t *data) {
    spi->beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
    digitalWrite(cs, LOW);
    const uint32_t start = micros();
    while (gpio_get_level(static_cast<gpio_num_t>(miso)) && micros() - start < 1000) {}
    bool ready = !gpio_get_level(static_cast<gpio_num_t>(miso));
    if (ready) {
        ready = !(spi->transfer(header) & 0x80);
        if (ready && data) *data = spi->transfer(*data);
    }
    digitalWrite(cs, HIGH);
    spi->endTransaction();
    return ready;
}

bool Receiver::status(uint8_t reg, uint8_t &value) {
    value = 0;
    return access(reg | 0xC0, &value);
}
bool Receiver::write(uint8_t reg, uint8_t value) { return access(reg, &value); }

bool Receiver::idle() {
    if (!access(CC1101_SIDLE, nullptr)) return false;
    const uint32_t start = micros();
    do {
        uint8_t state;
        if (!status(CC1101_MARCSTATE, state)) return false;
        if ((state & 31) == idleState) return true;
    } while (micros() - start < 1500);
    return false;
}

bool Receiver::open(Reading &r, Band selected) {
    static_assert(count <= sizeof(saved), "CC1101 backup size");
    if (spi || selected >= Band::Count || !compatible()) return false;
    band = selected;
    const auto &p = bruceConfigPins.CC1101_bus;
    SPIClass *bus = acquireSPIBus(p.sck, p.miso, p.mosi);
    if (!bus || (!bus->bus() && !bus->begin(p.sck, p.miso, p.mosi, -1))) return false;
    cs = p.cs;
    miso = p.miso;
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
    spi = bus;
    // PARTNUM is legitimately zero. A floating bus cannot pass just by
    // returning FF for VERSION, as with getCC1101() alone.
    for (int i = 0; i < 3; ++i) {
        uint8_t version;
        if (!status(CC1101_PARTNUM, r.part) || r.part != 0 || !status(CC1101_VERSION, version) ||
            version == 0 || version == 0xFF || (i && version != r.version)) return false;
        r.version = version;
    }
    if (!idle()) return false;
    for (unsigned i = 0; i < count; ++i) {
        saved[i] = 0;
        if (!access(profile[i].reg | 0x80, &saved[i])) return false;
    }
    configured = true;
    pinMode(p.io0, INPUT);
    for (const auto &setting : profile) {
        if (setting.reg == CC1101_FREQ2) break; // rest is backup only
        // The whole 315 MHz sweep is below SmartRC's 322.88 MHz VCO boundary.
        uint8_t value = setting.value;
        if (band == Band::MHz315) {
            if (setting.reg == CC1101_TEST0) value = 0x0B;
            if (setting.reg == CC1101_FSCAL2) value = 0x0A;
        }
        if (!write(setting.reg, value)) return false;
    }
    if (!tune(centre)) return false;
    return sample(r);
}

bool Receiver::tune(int bin) {
    if (!configured || bin < 0 || bin >= bins || !idle()) return false;
    const uint32_t word = (uint64_t(frequencyKHz(band, bin)) * 65536 + 13000) / 26000;
    // In IDLE, verify all 22 programmable bits before associating a bin with RSSI.
    for (int i = 0; i < 3; ++i) {
        const uint8_t reg = CC1101_FREQ2 + i;
        const uint8_t expected = word >> (16 - 8 * i);
        uint8_t actual = 0;
        if (!write(reg, expected) || !access(reg | 0x80, &actual) || actual != expected) return false;
    }
    // MCSM0.FS_AUTOCAL=01 already calibrates on SRX. Do not double-calibrate.
    if (!access(CC1101_SRX, nullptr)) return false;
    const uint32_t start = micros();
    do {
        uint8_t state;
        if (!status(CC1101_MARCSTATE, state)) return false;
        if ((state & 31) == rxState) {
            // Give the AGC a full quiet interval *after* calibration. No TFT
            // transfer or UI dispatch occurs between retune and measurement.
            const uint32_t entered = micros();
            delay(3);
            const uint32_t elapsed = micros() - entered;
            if (elapsed < 4000) delayMicroseconds(4000 - elapsed);
            uint8_t discard;
            return status(CC1101_RSSI, discard);
        }
        delayMicroseconds(60);
    } while (micros() - start < 4000);
    return false;
}

bool Receiver::sample(Reading &r) {
    if (!configured) return false;
    uint8_t part, version;
    if (!status(CC1101_PARTNUM, part) || part != r.part ||
        !status(CC1101_VERSION, version) || version != r.version) return false;
    int values[3];
    for (int i = 0; i < 3; ++i) {
        if (i) delayMicroseconds(180);
        uint8_t state, raw;
        if (!status(CC1101_MARCSTATE, state) || (state & 31) != rxState ||
            !status(CC1101_RSSI, raw)) return false;
        r.state = state & 31;
        // Individual RSSI bytes 00 and FF are valid near -74 dBm.
        values[i] = decode(raw);
    }
    const int lo = min(values[0], min(values[1], values[2]));
    const int hi = max(values[0], max(values[1], values[2]));
    r.dbm2 = values[0] + values[1] + values[2] - lo - hi;
    r.raw = static_cast<uint8_t>(r.dbm2 + 148); // Same signed median, in register encoding.
    return true;
}

void Receiver::close() {
    if (!spi) return;
    if (configured && idle()) {
        for (unsigned i = 0; i < count; ++i)
            if (!write(profile[i].reg, saved[i])) break;
    }
    digitalWrite(cs, HIGH);
    configured = false;
    spi = nullptr;
}

bool probe() {
    Receiver receiver;
    Reading r;
    return receiver.open(r);
}

Sweep::Sweep() {
    for (auto &v : level) v = unset;
    resetPeak();
}
void Sweep::resetPeak() {
    for (auto &v : peak) v = unset;
    best = unset;
    bestBin = centre;
}

void Sweep::accept(int bin, int dbm2) {
    cursor = bin;
    level[bin] = dbm2;
    if (peak[bin] < dbm2) peak[bin] = dbm2;
    if (best < dbm2) {
        best = dbm2;
        bestBin = bin;
    }
    // Nearest-rank 25th percentile of the latest measurement in each valid bin.
    uint8_t hist[256]{};
    int samples = 0;
    for (const auto v : level) {
        if (v == unset) continue;
        ++hist[v - minimum];
        ++samples;
    }
    int rank = (samples + 3) / 4;
    for (int i = 0; i < 256; ++i) {
        rank -= hist[i];
        if (rank <= 0) {
            noise = i + minimum;
            break;
        }
    }
}
} // namespace orcaSpectrum
#endif
