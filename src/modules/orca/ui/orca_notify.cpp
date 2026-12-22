#include "orca_notify.h"
#include "../orca_companion.h"
#ifdef ORCA_COMPANION_AVAILABLE
#include "core/display.h"
#include <WiFi.h>
#include <atomic>

namespace frostUI {
Journal journal;
static std::atomic<bool> usedWifi{false};

void watchWifi() {
    WiFi.onEvent([](WiFiEvent_t) { noteWifi(); }, ARDUINO_EVENT_WIFI_READY);
}
void noteWifi() { usedWifi.store(true); }

void notify(const char *text, Severity severity) {
    journal.push(millis(), severity, text);
}

const char *radioNotice(const char *error, bool ble) {
    if (!error) return nullptr;
    const bool dma = !strncmp(error, "Low DMA ", 8);
    if (ble && needsBleReboot(usedWifi.load(), dma)) {
        char detail[35];
        snprintf(detail, sizeof(detail), "Reboot for BLE / %s", error + 8);
        notify(detail, Severity::Warn);
        return "Reboot for BLE";
    }
    notify(error, strstr(error, "failed") ? Severity::Err : Severity::Warn);
    return error;
}

void reportRadioError(const char *error, bool ble) {
    displayError(radioNotice(error, ble), true);
}

void batteryNotice(int percent, bool usb) {
    static bool warned = false;
    if (usb || percent >= 20) warned = false;
    if (usb || percent < 0 || percent > 10 || warned) return;
    warned = true;
    char text[24];
    snprintf(text, sizeof(text), "Low battery / %d%%", percent);
    notify(text, Severity::Warn);
}
} // namespace frostUI
#endif
