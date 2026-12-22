#pragma once
#include <stdint.h>

namespace frostUI {
enum class Severity : uint8_t { Info, Warn, Err };
struct Notice {
    uint32_t at;
    Severity severity;
    char text[35];
};

// Only the foreground UI owns the journal. Network callbacks only set a flag.
struct Journal {
    static constexpr unsigned capacity = 10;
    Notice items[capacity]{};
    uint8_t head = 0, count = 0, unread = 0;
    bool banner = false;

    constexpr const Notice &newest(unsigned offset = 0) const {
        return items[(head + capacity - 1 - offset) % capacity];
    }
    constexpr void push(uint32_t now, Severity severity, const char *text) {
        auto &n = items[head];
        n.at = now;
        n.severity = severity;
        unsigned i = 0;
        for (; i + 1 < sizeof(n.text) && text[i]; ++i) n.text[i] = text[i];
        n.text[i] = 0;
        head = (head + 1) % capacity;
        if (count < capacity) ++count;
        if (unread < count) ++unread;
        banner = true;
    }
    constexpr void read() { unread = 0; banner = false; }
    constexpr void clear() { head = count = 0; read(); }
    constexpr bool visible(uint32_t now) {
        if (banner && now - newest().at >= 2000) banner = false;
        return banner;
    }
};
static_assert(sizeof(Journal) <= 420, "Notification RAM budget");
extern Journal journal;
void notify(const char *text, Severity severity = Severity::Info);
void watchWifi();
void noteWifi();
constexpr bool needsBleReboot(bool usedWifi, bool lowDma) { return usedWifi && lowDma; }
const char *radioNotice(const char *error, bool ble);
void reportRadioError(const char *error, bool ble);
void batteryNotice(int percent, bool usb);
} // namespace frostUI
