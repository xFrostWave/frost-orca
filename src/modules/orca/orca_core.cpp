#include "orca_core.h"
#include "spectrum/orca_spectrum.h"
#ifdef ORCA_CORE_AVAILABLE
#include "core/bus_HAL.h"
#include "core/display.h"
#include "core/sd_functions.h"
#include "hal/power/gauge.h"
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <driver/gpio.h>
#include <driver/pulse_cnt.h>
#include <driver/uart.h>
#include <esp32-hal-periman.h>
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <esp_timer.h>
#include <globals.h>
#include <hal/gpio_ll.h>

namespace {
constexpr uint16_t navy = 0x0042, cyan = 0x073F, ice = 0xE7BF, grey = 0x5BD1, coral = 0xF9CB;
constexpr uint8_t firstAddr = 0x08, lastAddr = 0x77;

// Never reassign a live peripheral, an interrupt, or one of the board's reserved lines.
bool availablePin(int pin) {
    const auto &sd = bruceConfigPins.SDCARD_bus;
    if (pin < 0 || pin >= GPIO_NUM_MAX || !GPIO_IS_VALID_GPIO(pin)) return false;
    if (pin == 0 || pin == 14 || pin == 19 || pin == 20 || pin == ANALOG_BAT_PIN || pin == PIN_POWER_ON ||
        pin == sd.sck || pin == sd.miso || pin == sd.mosi || pin == sd.cs ||
        pin == TFT_CS || pin == TFT_DC || pin == TFT_RST || pin == TFT_BL ||
        pin == TFT_WR || pin == TFT_RD || (pin >= TFT_D0 && pin <= TFT_D3) ||
        (pin >= TFT_D4 && pin <= TFT_D7) || (pin >= 26 && pin <= 37)) return false;
    auto owner = perimanGetPinBusType(pin);
    return (owner == ESP32_BUS_TYPE_INIT || owner == ESP32_BUS_TYPE_GPIO) &&
           !GPIO.pin[pin].int_ena && !GPIO.pin[pin].int_type && !GPIO.pin[pin].wakeup_enable;
}

void restoreInput(gpio_num_t pin, const gpio_io_config_t &saved) {
    if (saved.ie) gpio_input_enable(pin);
    else gpio_ll_input_disable(&GPIO, pin);
    gpio_set_pull_mode(pin, saved.pu ? (saved.pd ? GPIO_PULLUP_PULLDOWN : GPIO_PULLUP_ONLY)
                                     : (saved.pd ? GPIO_PULLDOWN_ONLY : GPIO_FLOATING));
}

volatile uint32_t pulseCount = 0;
portMUX_TYPE pulseMux = portMUX_INITIALIZER_UNLOCKED;

void IRAM_ATTR irEdge() {
    portENTER_CRITICAL_ISR(&pulseMux);
    pulseCount = pulseCount + 1U;
    portEXIT_CRITICAL_ISR(&pulseMux);
}

struct IrMonitor {
    static constexpr int limit = 30000;
    pcnt_unit_handle_t unit = nullptr;
    pcnt_channel_handle_t channel = nullptr;
    bool enabled = false;
    int previous = 0;
    gpio_num_t pin = GPIO_NUM_NC;
    gpio_io_config_t saved{};
    uint32_t count = 0, lastPulse = 0;
    uint8_t trace[32]{};
    uint32_t badgeAt = 0;
    const char *badge = nullptr;
    char result[13]{};
    bool noEdges = false;

    // Count demodulated falling edges in hardware even while IRsend is bit-banging TX.
    bool startCounter(gpio_num_t gpio) {
        pcnt_unit_config_t cfg{};
        cfg.low_limit = -1;
        cfg.high_limit = limit;
        if (pcnt_new_unit(&cfg, &unit) != ESP_OK) return false;
        pcnt_chan_config_t input{};
        input.edge_gpio_num = gpio;
        input.level_gpio_num = -1;
        if (pcnt_new_channel(unit, &input, &channel) != ESP_OK) return false;
        if (pcnt_channel_set_edge_action(channel, PCNT_CHANNEL_EDGE_ACTION_HOLD,
                                         PCNT_CHANNEL_EDGE_ACTION_INCREASE) != ESP_OK) return false;
        if (pcnt_unit_enable(unit) != ESP_OK) return false;
        enabled = true;
        return pcnt_unit_clear_count(unit) == ESP_OK && pcnt_unit_start(unit) == ESP_OK;
    }

    void releaseCounter() {
        if (enabled) {
            pcnt_unit_stop(unit);
            pcnt_unit_disable(unit);
            enabled = false;
        }
        if (channel) pcnt_del_channel(channel);
        if (unit) pcnt_del_unit(unit);
        channel = nullptr;
        unit = nullptr;
    }

    IrMonitor() {
        const int rx = bruceConfigPins.irRx;
        const auto &bus = bruceConfigPins.i2c_bus;
        if (!availablePin(rx) || rx == bus.sda || rx == bus.scl || rx == bruceConfigPins.irTx) return;
        auto gpio = static_cast<gpio_num_t>(rx);
        if (gpio_get_io_config(gpio, &saved) != ESP_OK || saved.oe) return;

        if (startCounter(gpio)) {
            pin = gpio;
            return;
        }
        // Other modules may own all PCNT units. Use the original ISR only as a fallback.
        releaseCounter();
        restoreInput(gpio, saved);
        if (gpio_set_pull_mode(gpio, GPIO_PULLUP_ONLY) != ESP_OK) return;
        pulseCount = 0;
        attachInterrupt(rx, irEdge, FALLING);
        if (GPIO.pin[rx].int_ena) pin = gpio;
        else restore(gpio);
    }

    void restore(gpio_num_t gpio) {
        detachInterrupt(gpio);
        restoreInput(gpio, saved);
    }

    ~IrMonitor() {
        if (unit) {
            releaseCounter();
            restoreInput(pin, saved);
        } else if (pin != GPIO_NUM_NC) restore(pin);
    }

    bool sendTestFrame() const {
        // The board supplies GPIO 17 as the default. Respect disabled or remapped pins.
        const int tx = bruceConfigPins.irTx;
        const auto &bus = bruceConfigPins.i2c_bus;
        if (pin == GPIO_NUM_NC || tx == pin || tx == bus.sda || tx == bus.scl ||
            !availablePin(tx) || !GPIO_IS_VALID_OUTPUT_GPIO(tx)) return false;

        const auto gpio = static_cast<gpio_num_t>(tx);
        const bool unassigned = perimanGetPinBusType(tx) == ESP32_BUS_TYPE_INIT;
        gpio_io_config_t before{};
        if (gpio_get_io_config(gpio, &before) != ESP_OK || before.od ||
            (before.oe && (unassigned || gpio_get_level(gpio)))) return false;

        // IRsend uses software modulation. Leave the receiver active throughout.
        IRsend sender(tx);
        gpio_set_level(gpio, 0);
        sender.begin();
        sender.sendNEC(0x00FF00FFULL, 32, 0);
        digitalWrite(tx, LOW);
        if (!before.oe) pinMode(tx, INPUT);
        restoreInput(gpio, before);
        if (unassigned) perimanClearPinBus(tx);
        return true;
    }

    uint32_t readCount() {
        if (unit) {
            int raw = 0;
            if (pcnt_unit_get_count(unit, &raw) != ESP_OK) return total;
            // The counter rolls to zero at its high limit. Never clear it between samples.
            total += raw >= previous ? raw - previous : limit - previous + raw;
            previous = raw;
            return total;
        }
        portENTER_CRITICAL(&pulseMux);
        const uint32_t n = pulseCount;
        portEXIT_CRITICAL(&pulseMux);
        return n;
    }

    uint32_t total = 0;

    void loopback() {
        const uint32_t before = readCount();
        result[0] = 0;
        noEdges = false;
        if (sendTestFrame()) {
            const uint32_t edges = readCount() - before;
            badge = "[TX PULSE]";
            noEdges = edges == 0;
            if (noEdges) snprintf(result, sizeof(result), "[NO RX %s]", gpio_get_level(pin) ? "HI" : "LO");
            else snprintf(result, sizeof(result), "[RX +%u]", min(99999U, unsigned(edges)));
        } else badge = "[TX BUSY]";
        badgeAt = millis();
    }

    void sample(uint32_t now) {
        if (badge && now - badgeAt >= 800)
            badge = result[0] && now - badgeAt < 2600 ? result : nullptr;
        const uint32_t n = readCount();
        memmove(trace, trace + 1, sizeof(trace) - 1);
        trace[sizeof(trace) - 1] = min(8U, unsigned(n - count));
        if (n != count) lastPulse = now;
        count = n;
    }
};

const char *guess(uint8_t addr) {
    switch (addr) {
        case 0x24: return "PN532";
        case 0x3C:
        case 0x3D: return "OLED";
        case 0x68:
        case 0x69: return "IMU/RTC";
        case 0x76:
        case 0x77: return "BME/BMP280";
        default: return "UNKNOWN";
    }
}

// The bus HAL checks for idle lines using INPUT_PULLUP, even when acquiring the lease fails.
struct BusPin {
    gpio_num_t pin = GPIO_NUM_NC;
    gpio_io_config_t saved{};
    bool wasGpio = false;

    bool save(gpio_num_t p) {
        if (!availablePin(p) || gpio_get_io_config(p, &saved) != ESP_OK || saved.oe) return false;
        wasGpio = perimanGetPinBusType(p) == ESP32_BUS_TYPE_GPIO;
        pin = p;
        return true;
    }

    void restore() {
        if (pin != GPIO_NUM_NC && availablePin(pin)) {
            if (wasGpio) pinMode(pin, INPUT);
            else perimanClearPinBus(pin);
            restoreInput(pin, saved);
        }
        pin = GPIO_NUM_NC;
    }
};

struct BusScan {
    static constexpr uint16_t probeTimeoutMs = 30;
    static constexpr uint32_t scanTimeoutMs = 5000;
    I2CLease lease;
    BusPin sda, scl;
    uint8_t found[lastAddr - firstAddr + 1]{};
    int count = 0, next = firstAddr;
    uint16_t oldTimeout = 0;
    bool resumeConsole = false;
    bool retrying = false;
    uint32_t started = 0;
    const char *error = nullptr;
    char detail[23]{};

    ~BusScan() { stop(); }

    void stop() {
        if (lease) {
            lease.setTimeOut(oldTimeout);
            lease.release();
        }
        sda.restore();
        scl.restore();
        if (resumeConsole) {
            Serial0.begin(115200, SERIAL_8N1, RX, TX);
            resumeConsole = false;
            if (!Serial0) error = "UART RESTORE FAILED";
        }
    }

    void start() {
        if (lease) return;
        count = 0;
        next = firstAddr;
        retrying = false;
        error = nullptr;
        const auto &bus = bruceConfigPins.i2c_bus;
        if (bus.sda == bus.scl || bus.sda == bruceConfigPins.irRx || bus.scl == bruceConfigPins.irRx ||
            bus.sda == bruceConfigPins.irTx || bus.scl == bruceConfigPins.irTx) {
            error = "PIN BUSY / CONFLICT";
            return;
        }
#if !ARDUINO_USB_CDC_ON_BOOT
        // On this variant Bruce starts its console on the same 44/43 pair as Grove.
        // Wire.begin would detach UART0. Borrow only the idle default console, never GPS/UART1.
        if (bus.sda == RX && bus.scl == TX && perimanGetPinBusType(RX) == ESP32_BUS_TYPE_UART_RX &&
            perimanGetPinBusType(TX) == ESP32_BUS_TYPE_UART_TX && perimanGetPinBusNum(RX) == 0 &&
            perimanGetPinBusNum(TX) == 0) {
            const uint32_t baud = Serial0.baudRate();
            // Bound the wait for pending TX and recheck RX before releasing the console.
            if (baud < 115000 || baud > 115400 || Serial0.available() ||
                uart_wait_tx_done(UART_NUM_0, pdMS_TO_TICKS(30)) != ESP_OK || Serial0.available()) {
                error = "UART0 BUSY";
                return;
            }
            Serial0.end();
            resumeConsole = true;
        }
#endif
        // UART TX may still have its output bit set until the HAL changes it to INPUT_PULLUP.
        // The console restores both pins itself in this case.
        if (resumeConsole ? (!availablePin(bus.sda) || !availablePin(bus.scl))
                          : (!sda.save(bus.sda) || !scl.save(bus.scl))) {
            error = "PIN BUSY / CONFLICT";
            stop();
            return;
        }
        if (resumeConsole) {
            pinMode(bus.sda, INPUT_PULLUP);
            pinMode(bus.scl, INPUT_PULLUP);
            delay(2); // Let both lines settle before the HAL checks their idle levels.
        }
        lease = i2cLeaseBus(I2CBusId::User);
        if (!lease) {
            error = "BUS BUSY / LINE LOW";
            stop();
            return;
        }
        oldTimeout = lease.wire()->getTimeOut();
        lease.setTimeOut(probeTimeoutMs);
        started = millis();
    }

    // One probe per iteration. A normal address NACK (2) is not a bus fault.
    void tick(uint32_t now) {
        if (!lease) return;
        if (now - started >= scanTimeoutMs) {
            snprintf(detail, sizeof(detail), "SCAN 5s LIMIT @0x%02X", next);
            error = detail;
            stop();
            return;
        }
        auto &wire = *lease.wire();
        wire.beginTransmission(uint8_t(next));
        const uint8_t result = wire.endTransmission();
        if (result != 0 && result != 2) {
            if (!retrying) {
                retrying = true;
                return; // Keep this address for one retry after the UI loop yields.
            }
            if (result == 5) snprintf(detail, sizeof(detail), "ADDR TIMEOUT @0x%02X", next);
            else snprintf(detail, sizeof(detail), "BUS ERR %u @0x%02X", unsigned(result), next);
            error = detail;
            stop();
            return;
        }
        retrying = false;
        if (result == 0) found[count++] = next;
        if (++next > lastAddr) stop();
    }
};

struct Storage {
    bool mountedHere = false;
    bool checked = false;
    uint64_t sdTotal = 0, sdFree = 0, fsTotal = 0, fsFree = 0;

    void refresh() {
        if (!sdcardMounted) mountedHere = setupSdCard();
        sdTotal = sdcardMounted && SD.cardType() != CARD_NONE ? SD.totalBytes() : 0;
        sdFree = sdTotal ? sdTotal - min(sdTotal, uint64_t(SD.usedBytes())) : 0;
        fsTotal = LittleFS.totalBytes();
        fsFree = fsTotal - min(fsTotal, uint64_t(LittleFS.usedBytes()));
        checked = true;
    }

    ~Storage() {
        if (mountedHere && sdcardMounted) closeSdCard();
    }
};

struct SystemStats {
    int mv = -1, pct = -1;
    bool usb = false;
    uint32_t freeHeap = 0, heap = 0, largest = 0, freePsram = 0, psram = 0;
    float temp = NAN;

    void refresh() {
        // On the T-Display-S3 the battery divider is unreliable under USB power.
        usb = hal_gauge_is_charging();
        mv = usb ? -1 : hal_gauge_get_millivolts();
        // Also suppress out-of-range readings between the gauge's two-second USB checks.
        if (mv > 4220) mv = -1;
        pct = mv > 0 ? hal_gauge_get_percent() : -1;
        temp = temperatureRead();
        freeHeap = ESP.getFreeHeap();
        largest = ESP.getMaxAllocHeap();
        heap = ESP.getHeapSize();
        freePsram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
        psram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    }
};

void label(TFT_eSprite &g, int x, int y, uint16_t color, const char *text) {
    g.setTextColor(color);
    g.drawString(text, x, y, 1);
}

void frame(TFT_eSprite &g, const uint8_t *icon, bool sys, uint32_t now) {
    g.fillSprite(navy);
    g.fillRect(0, 0, 320, 20, TFT_BLACK);
    g.fillRect(0, 150, 320, 20, TFT_BLACK);
    for (int y = 0; y < 10; ++y) {
        for (int x = 0; x < 12; ++x) {
            int sx = x * 3 + 1;
            if (pgm_read_byte(icon + y * 3 * 5 + sx / 8) & (0x80 >> (sx % 8)))
                g.drawPixel(7 + x, 5 + y, cyan);
        }
    }
    g.drawPixel(15, 10, TFT_BLACK);
    g.setTextSize(2);
    label(g, 25, 2, ice, "ORCA CORE");
    g.setTextSize(1);
    g.fillCircle(141, 9, 2, (now / 600) % 2 ? cyan : grey);
    label(g, 251, 6, cyan, sys ? "[2/2 SYS]" : "[1/2 HW]");
    for (int x : {3, 316}) {
        for (int y : {22, 147}) {
            g.drawFastHLine(x == 3 ? x : x - 10, y, 11, cyan);
            g.drawFastVLine(x, y == 22 ? y : y - 8, 9, cyan);
        }
    }
    label(g, 9, 156, cyan, "GPIO 14");
    label(g, 57, 156, ice, sys ? "TAB" : "TAB/HOLD SCAN");
    label(g, sys ? 233 : 181, 156, cyan, "GPIO 0");
    label(g, sys ? 278 : 225, 156, ice, sys ? "EXIT" : "EXIT/HOLD TX");
}

void spaceLabel(TFT_eSprite &g, int x, uint64_t freeBytes, uint64_t total) {
    if (!total) {
        label(g, x, 114, grey, "NOT MOUNTED");
        return;
    }
    char buf[28];
    snprintf(buf, sizeof(buf), "%.1f/%.1f MB", freeBytes / 1048576., total / 1048576.);
    label(g, x, 114, ice, buf);
}

void drawHardware(TFT_eSprite &g, const BusScan &scan, const IrMonitor &ir, const Storage &disk,
                  uint32_t now, bool wifi, bool ble, bool radio, bool checking) {
    char buf[48];
    // Chip, demodulated IR waveform and SD card.
    g.drawRect(14, 30, 8, 8, cyan);
    for (int i : {0, 3, 6}) {
        g.drawFastHLine(12, 31 + i, 2, cyan);
        g.drawFastHLine(22, 31 + i, 2, cyan);
        g.drawFastVLine(15 + i, 28, 2, cyan);
        g.drawFastVLine(15 + i, 38, 2, cyan);
    }
    g.drawFastHLine(12, 85, 4, cyan);
    g.drawRect(15, 77, 5, 9, cyan);
    g.drawFastHLine(16, 85, 3, navy);
    g.drawFastHLine(20, 85, 4, cyan);
    g.drawRect(13, 99, 10, 11, cyan);
    for (int x = 15; x < 22; x += 2) g.drawFastVLine(x, 100, 3, cyan);

    const auto &bus = bruceConfigPins.i2c_bus;
    snprintf(buf, sizeof(buf), "I2C  SDA %d  SCL %d", int(bus.sda), int(bus.scl));
    label(g, 31, 30, ice, buf);
    uint16_t status = scan.error ? coral : (scan.count || scan.lease ? cyan : grey);
    g.fillCircle(165, 33, 2, status);
    if (scan.lease) {
        label(g, 174, 30, cyan, "SCAN");
        g.drawFastHLine(209, 33, 95, grey);
        g.drawFastHLine(209, 33, 1 + (scan.next - firstAddr) * 94 / sizeof(scan.found), cyan);
    } else if (scan.error) label(g, 174, 30, coral, scan.error);
    else {
        snprintf(buf, sizeof(buf), "%02d FOUND", scan.count);
        label(g, 174, 30, status, buf);
    }
    if (scan.count) {
        const int pages = (scan.count + 3) / 4;
        const int page = scan.lease ? pages - 1 : int((now - scan.started) / 3000 % pages);
        for (int i = 0; i < 4 && page * 4 + i < scan.count; ++i) {
            const uint8_t addr = scan.found[page * 4 + i];
            snprintf(buf, sizeof(buf), "0x%02X  %s?", addr, guess(addr));
            label(g, 31 + (i % 2) * 143, 45 + (i / 2) * 12, cyan, buf);
        }
        if (pages > 1 && !scan.lease && !scan.error) {
            snprintf(buf, sizeof(buf), "%d/%d", page + 1, pages);
            label(g, 269, 30, grey, buf);
        }
    } else if (!scan.lease) label(g, 31, 50, grey, scan.error ? "SCAN INCOMPLETE" : "NO I2C RESPONSE");

    g.drawFastHLine(13, 69, 294, grey);
    snprintf(buf, sizeof(buf), "IR RX %d", bruceConfigPins.irRx);
    label(g, 31, 78, ice, buf);
    bool pulse = ir.count && now - ir.lastPulse < 300;
    if (ir.pin == GPIO_NUM_NC) label(g, 92, 78, coral, "[PIN BUSY / UNAVAILABLE]");
    else {
        if (ir.badge) label(g, 92, 78, ir.noEdges && ir.badge == ir.result ? coral : cyan, ir.badge);
        else label(g, 92, 78, pulse ? cyan : grey, pulse ? "[IR PULSE!]" : "[IDLE]");
        snprintf(buf, sizeof(buf), "#%lu", (unsigned long)ir.count);
        label(g, 166, 78, ice, buf);
        for (int i = 0; i < 32; ++i) {
            int height = ir.trace[i];
            int x = 242 + 2 * i;
            g.drawFastHLine(x, 82, 2, grey);
            if (height) g.drawFastVLine(x, 80 - height, height + 5 + (i % 3), cyan);
        }
    }
    g.drawFastHLine(13, 94, 294, grey);
    label(g, 31, 100, cyan, "SD / FREE");
    label(g, 174, 100, cyan, "LITTLEFS / FREE");
    if (disk.checked) {
        spaceLabel(g, 31, disk.sdFree, disk.sdTotal);
        spaceLabel(g, 174, disk.fsFree, disk.fsTotal);
    } else label(g, 31, 114, grey, "CHECKING...");
    g.drawFastHLine(13, 127, 294, grey);
    label(g, 15, 133, ice, "WI-FI");
    label(g, 54, 133, wifi ? cyan : grey, wifi ? "ON" : "OFF");
    label(g, 116, 133, ice, "BLE");
    label(g, 142, 133, ble ? cyan : grey, ble ? "ON" : "OFF");
    label(g, 219, 133, ice, "CC1101");
    label(g, 265, 133, radio && !checking ? cyan : grey, checking ? "..." : radio ? "OK" : "N/A");
}

void segments(TFT_eSprite &g, int x, int y, int n, int step, int h, float ratio, uint16_t color) {
    int lit = int(ratio * n + 0.5f);
    for (int i = 0; i < n; ++i) g.fillRect(x + step * i, y, step - 2, h, i < lit ? color : grey);
}

void drawSystem(TFT_eSprite &g, const SystemStats &s) {
    char buf[48];
    if (s.usb) {
        g.fillTriangle(27, 28, 19, 39, 26, 39, cyan);
        g.fillTriangle(23, 48, 32, 36, 25, 36, cyan);
        g.setTextSize(2);
        label(g, 44, 30, cyan, "USB POWER");
        g.setTextSize(1);
        label(g, 248, 34, ice, "BAT N/A");
    } else if (s.mv > 0 && s.pct >= 0) {
        const uint16_t bat = s.pct <= 15 ? coral : cyan;
        g.drawRect(15, 30, 52, 16, bat);
        g.fillRect(67, 34, 3, 8, bat);
        segments(g, 18, 33, 8, 6, 10, s.pct / 100.f, bat);
        snprintf(buf, sizeof(buf), "%.2fV  %d%%", s.mv / 1000., s.pct);
        g.setTextSize(2);
        label(g, 80, 30, s.pct <= 15 ? coral : ice, buf);
        g.setTextSize(1);
        label(g, 248, 34, grey, "BATTERY");
    } else label(g, 15, 34, grey, "BAT N/A");
    g.drawFastHLine(13, 53, 294, grey);
    snprintf(buf, sizeof(buf), "HEAP FREE  %lu/%lu KiB", (unsigned long)(s.freeHeap / 1024),
             (unsigned long)(s.heap / 1024));
    label(g, 15, 60, ice, buf);
    segments(g, 186, 61, 20, 6, 6, s.heap ? float(s.freeHeap) / s.heap : 0, cyan);
    snprintf(buf, sizeof(buf), "LARGEST BLOCK  %lu B", (unsigned long)s.largest);
    label(g, 15, 74, grey, buf);
    snprintf(buf, sizeof(buf), "OPI PSRAM  %.1f/%.1f MiB", s.freePsram / 1048576., s.psram / 1048576.);
    label(g, 15, 89, ice, s.psram ? buf : "OPI PSRAM N/A");
    segments(g, 186, 90, 20, 6, 6, s.psram ? float(s.freePsram) / s.psram : 0, cyan);
    g.drawFastHLine(13, 104, 294, grey);
    const bool valid = isfinite(s.temp);
    const auto thermal = s.temp >= 75 ? coral : cyan;
    snprintf(buf, sizeof(buf), "CHIP  %.1f C", s.temp);
    label(g, 15, 112, valid ? thermal : grey, valid ? buf : "CHIP  N/A");
    segments(g, 99, 113, 14, 6, 6, valid ? s.temp / 100.f : 0, thermal);
    snprintf(buf, sizeof(buf), "CPU  %u MHz", unsigned(ESP.getCpuFreqMHz()));
    label(g, 219, 112, ice, buf);
    unsigned long up = esp_timer_get_time() / 1000000ULL;
    snprintf(buf, sizeof(buf), "UPTIME   %lud  %02lu:%02lu:%02lu", up / 86400, up / 3600 % 24,
             up / 60 % 60, up % 60);
    label(g, 15, 132, ice, buf);
}

// GPIO 0 also generates delayed Prev/Esc events (including double-click).
// Only a fresh physical press entirely on HW may authorize transmission.
struct ExitButton {
    enum class Action { None, Exit, Transmit };
    bool down = false, longPressHandled = false;
    bool blocked = gpio_get_level(GPIO_NUM_0) == LOW;
    uint32_t pressedAt = 0, releasedAt = 0;
    bool releasing = false;

    Action update(uint32_t now, bool held, bool sys, bool changedPage) {
        if (changedPage && (down || held)) blocked = true;
        if (held) {
            releasing = false;
            if (blocked) return Action::None;
            if (!down) {
                down = true;
                pressedAt = now;
            }
        } else if (!releasing) {
            releasing = true;
            releasedAt = now;
        }
        const uint32_t duration = (held ? now : releasedAt) - pressedAt;
        // A late poll after release (e.g. following an SD mount) cannot authorize TX.
        if (held && down && !blocked && !longPressHandled && duration >= 600) {
            longPressHandled = true;
            return sys ? Action::Exit : Action::Transmit;
        }
        if (!held && now - releasedAt >= 20) {
            const bool exit = down && !blocked && !longPressHandled && duration >= 15;
            down = blocked = longPressHandled = false;
            if (exit) return Action::Exit;
        }
        return Action::None;
    }
};

void run(TFT_eSprite &g, const uint8_t *icon, int rows) {
    ExitButton button;
    Storage disk;
    BusScan scan;
    IrMonitor ir;
    SystemStats stats;
    bool sys = false, wifi = false, ble = false;
    uint32_t lastFrame = millis() - 50, lastStats = millis() - 1000;
    bool redraw = true;
    scan.start();
    bool readStorage = true, radio = false;
    while (true) {
        previousMillis = millis();
        const bool wasSys = sys;
        // Consume the hardware HAL echoes without treating a long press as an exit.
        const bool remote = SerialCmdPress;
        const bool prev = check(PrevPress);
        const bool esc = check(EscPress);
        if (remote && (prev || esc)) break;
        if (check(NextPress)) {
            sys = !sys;
            redraw = true;
        }
        // Double-click also maps to Sel. Only a held button should trigger another scan.
        if (check(SelPress) && gpio_get_level(GPIO_NUM_14) == LOW && !scan.lease) {
            sys = false;
            scan.start();
            redraw = readStorage = true;
        }
        uint32_t now = millis();
        const auto action = button.update(now, gpio_get_level(GPIO_NUM_0) == LOW, sys, wasSys != sys);
        if (action == ExitButton::Action::Exit) {
            // Drain the two-button HAL's delayed click before returning to the menu.
            const uint32_t released = millis();
            while (millis() - released < 200 && !check(PrevPress) && !check(EscPress)) delay(5);
            break;
        }
        if (action == ExitButton::Action::Transmit) {
            ir.loopback();
            now = millis();
            redraw = true;
        }
        scan.tick(now);
        if (now - lastStats >= 1000 || redraw) {
            lastStats = now;
            if (sys) stats.refresh();
            else {
                wifi = WiFi.getMode() != WIFI_MODE_NULL;
                ble = NimBLEDevice::isInitialized();
            }
        }
        if (redraw || now - lastFrame >= (sys ? 200U : 50U)) {
            redraw = false;
            lastFrame = now;
            ir.sample(now);
            for (int y = 0; y < 170; y += rows) {
                g.setOrigin(0, -y);
                frame(g, icon, sys, now);
                if (sys) drawSystem(g, stats);
                else drawHardware(g, scan, ir, disk, now, wifi, ble, radio, readStorage);
                g.pushSprite(0, y);
            }
        }
        // Never hold an I2C lease across a potentially slow SD mount.
        if (readStorage && !scan.lease) {
            disk.refresh();
            // Probe once per HW scan after any SD activity on the shared bus.
            radio = orcaSpectrum::probe();
            readStorage = false;
        }
        delay(5);
    }
}
} // namespace

void orcaCore(const uint8_t (&icon)[29 * 5]) {
    tft_sprite canvas(&tft);
    auto &g = *canvas.nativeSprite();
    g.setAttribute(PSRAM_ENABLE, true);
    g.setColorDepth(16);
    // The allocator can fall back to internal RAM. Never keep a full-screen buffer there.
    int rows = 170;
    const size_t bytes = (320 * rows + 1) * sizeof(uint16_t);
    void *pixels = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) >= bytes
                       ? g.createSprite(320, rows) : nullptr;
    if (!pixels || !esp_ptr_external_ram(pixels)) {
        if (pixels) g.deleteSprite();
        rows = 34; // five clipped strips, 21.25 KiB total working memory
        g.setAttribute(PSRAM_ENABLE, false);
        if (!g.createSprite(320, rows)) {
            displayError("Orca Core: low memory", true);
            return;
        }
    }
    g.setTextDatum(TL_DATUM);
    run(g, icon, rows);
    g.deleteSprite();
}
#endif
