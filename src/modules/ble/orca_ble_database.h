#pragma once
#include <stdint.h>
#include <string.h>

namespace EchoDB {
// Bluetooth SIG Assigned Numbers, Company Identifiers and Appearance Values.
// A company identifier describes the payload owner, not necessarily the product.
enum Kind : uint8_t { Unknown, Phone, Watch, Headset, Speaker, Computer, Keyboard, Sensor, Tag, Tablet, Band,
                     Wearable, Input, Audio, Fitness, KindCount };
constexpr const char *labels[] = {"OTHER", "PHONE", "WATCH", "HEADSET", "SPEAKER", "PC", "KEYBOARD",
                                 "SENSOR", "TAG", "TABLET", "BAND", "WEARABLE", "INPUT", "AUDIO", "FITNESS"};

// Aggregate independent AD fields across advertisements and scan responses.
enum Evidence : uint16_t {
    Heart = 1, Motion = 2, Health = 4, Environment = 8, Hid = 16, Sound = 32,
    Hearing = 64, Activity = 128, Tracker = 256, Equipment = 512
};

inline uint16_t serviceEvidence(uint16_t uuid) {
    switch (uuid) {
        case 0x180d: return Heart;
        case 0x1814: case 0x1816: case 0x1818: return Motion;
        case 0x1808: case 0x1809: case 0x1810: case 0x1822: return Health;
        case 0x181a: return Environment;
        case 0x1812: return Hid;
        case 0x184e: case 0x1850: return Sound;
        case 0x1854: return Hearing;
        case 0xfd62: case 0xfd63: case 0xfee0: case 0xfee1: return Activity;
        case 0xfd5a: case 0xfeed: return Tracker;
        case 0x1826: return Equipment;
        default: return 0;
    }
}

inline Kind serviceHint(uint16_t flags, const char *brand) {
    if (flags & Tracker) return Tag;
    if (flags & Hearing) return Headset;
    if (flags & Equipment) return Fitness;
    if (flags & Environment) return Sensor;
    if ((flags & Heart) && ((flags & (Motion | Activity)) ||
        (brand && (!strcmp(brand, "Garmin BLE") || !strcmp(brand, "Fitbit BLE") ||
                   !strcmp(brand, "Huami BLE"))))) return Wearable;
    if (flags & (Heart | Motion | Health)) return Sensor;
    if (flags & Sound) return Audio;
    if (flags & Hid) return Input;
    if (flags & Activity) return Wearable;
    return Unknown;
}

// Local names are user-editable. Only treat product-family words as hints.
inline Kind nameHint(const char *name) {
    if (!name[0]) return Unknown;
    char text[32]{};
    for (unsigned i = 0; i < 31 && name[i]; ++i) {
        char c = name[i];
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        text[i] = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ? c : ' ';
    }
    static constexpr struct { const char *word; Kind kind; } hints[] = {
        {"airpods", Headset}, {"buds", Headset}, {"freebuds", Headset}, {"earbuds", Headset},
        {"headphones", Headset}, {"headset", Headset}, {"wh 1000xm", Headset}, {"wf 1000xm", Headset},
        {"watch", Watch}, {"amazfit gtr", Watch}, {"amazfit gts", Watch}, {"forerunner", Watch},
        {"mi band", Band}, {"smart band", Band}, {"huawei band", Band}, {"galaxy fit", Band},
        {"airtag", Tag}, {"smarttag", Tag}, {"keyboard", Keyboard}, {"speaker", Speaker},
        {"homepod", Speaker}, {"jbl flip", Speaker}, {"jbl charge", Speaker},
        {"ipad", Tablet}, {"galaxy tab", Tablet}, {"xiaomi pad", Tablet}, {"redmi pad", Tablet},
        {"pixel tablet", Tablet}, {"oneplus pad", Tablet}, {"matepad", Tablet},
        {"macbook", Computer}, {"imac", Computer}, {"galaxy book", Computer},
        {"iphone", Phone}, {"galaxy s", Phone}, {"galaxy a", Phone}, {"galaxy m", Phone},
        {"galaxy z flip", Phone}, {"galaxy z fold", Phone}, {"pixel", Phone},
        {"xiaomi", Phone}, {"redmi note", Phone}, {"redmi", Phone}, {"poco f", Phone},
        {"oneplus", Phone}, {"oppo reno", Phone}, {"vivo v", Phone}, {"huawei p", Phone}
    };
    for (const auto &hint : hints) {
        for (const char *p = text; *p; ++p) {
            if (p != text && p[-1] != ' ') continue;
            const char *q = p, *word = hint.word;
            while (*word && *q == *word) { ++q; ++word; }
            if (*word) continue;
            if (*q == ' ') ++q;
            if (hint.kind == Phone && strcmp(hint.word, "iphone") != 0) {
                if (*q >= '0' && *q <= '9') return Phone;
            } else if (!*q || q[-1] == ' ' || (*q >= '0' && *q <= '9')) return hint.kind;
        }
    }
    return Unknown;
}

inline Kind appearance(uint16_t value) {
    if (value == 0x03c1) return Keyboard;
    if (value == 0x0087) return Tablet;
    if (value == 0x0841 || (value >= 0x0843 && value <= 0x0845)) return Speaker;
    switch (value >> 6) {
        case 1: return Phone;
        case 2: return Computer;
        case 3: return Watch;
        case 8: return Tag;
        case 15: return Input;
        case 33: return Audio;
        case 12: case 13: case 14: case 21: return Sensor;
        case 37: return Headset;
        default: return Unknown;
    }
}

inline const char *company(uint16_t id) {
    switch (id) {
        case 0x004c: return "Apple BLE";
        case 0x0075: return "Samsung BLE";
        case 0x0006: return "Microsoft BLE";
        case 0x00e0: return "Google BLE";
        case 0x038f: return "Xiaomi BLE";
        case 0x0059: return "Nordic BLE";
        case 0x0087: return "Garmin BLE";
        case 0x009e: return "Bose BLE";
        case 0x027d: return "Huawei BLE";
        case 0x012d: return "Sony BLE";
        case 0x001d: return "Qualcomm BLE";
        case 0x000f: return "Broadcom BLE";
        case 0x072f: return "OnePlus BLE";
        case 0x079a: return "OPPO BLE";
        case 0x0837: return "vivo BLE";
        case 0x0057: return "Harman BLE";
        case 0x0cc2: return "Anker BLE";
        case 0x018e: return "Fitbit BLE";
        case 0x0157: case 0x022f: return "Huami BLE";
        case 0x00cc: return "Beats BLE";
        case 0x01da: return "Logitech BLE";
        default: return nullptr;
    }
}

// Selected public model IDs from github.com/DiamondRoPlayz/FastPair-Models.
// Match the three bytes in network order. Never infer a phone model from its brand.
struct Model {
    uint32_t id;
    const char *name;
    Kind kind;
};
inline const Model *model(uint32_t id) {
    static constexpr Model products[] = {
        {0x000006, "Google Pixel Buds", Headset}, {0x0582fd, "Google Pixel Buds", Headset},
        {0x92bbbd, "Google Pixel Buds", Headset}, {0x038f16, "Beats Studio Buds", Headset},
        {0x00c95c, "Sony WF-1000X", Headset}, {0x01c95c, "Sony WF-1000X", Headset},
        {0x02c95c, "Sony WH-1000XM2", Headset}, {0x03c95c, "Sony WH-1000XM2", Headset},
        {0x04c95c, "Sony WI-1000X", Headset}, {0x05c95c, "Sony WI-1000X", Headset},
        {0x2d7a23, "Sony WF-1000XM4", Headset}, {0x821f66, "JBL Flip 6", Speaker},
        {0x718fa4, "JBL Live 300TWS", Headset}, {0x03c99c, "Moto Buds 135", Headset},
        {0x0000f0, "Bose QC35 II", Headset}, {0xcd8256, "Bose NC 700", Headset},
        {0x72ef8d, "Razer Hammerhead TWS X", Headset}, {0x0e30c3, "Razer Hammerhead TWS", Headset}
    };
    for (const auto &product : products)
        if (product.id == id) return &product;
    return nullptr;
}
} // namespace EchoDB
