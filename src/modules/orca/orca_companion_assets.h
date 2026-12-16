#pragma once
#include <Arduino.h>

namespace orcaCompanion {
// 3 by 5 capitals. One nibble per row, top to bottom.
constexpr uint32_t letters[] PROGMEM = {
    0x25755, 0x65656, 0x34443, 0x65556, 0x74647, 0x74644, 0x34553,
    0x55755, 0x72227, 0x11152, 0x55655, 0x44447, 0x57755, 0x57775,
    0x25552, 0x65644, 0x25573, 0x65655, 0x34216, 0x72222, 0x55557,
    0x55552, 0x55775, 0x55255, 0x55222, 0x71247
};
constexpr int8_t swell[] PROGMEM = {0, 1, 1, 2, 2, 2, 1, 1, 0, -1, -1, -2, -2, -2, -1, -1};
constexpr uint16_t frost[] = {0x0000, 0xE7BF, 0x5BD1, 0x073F};

// Shared indexed colours keep the diff valid when browsing. Index 1 is always
// the white body. Only the existing shade mask (2) and overlays use other hues.
constexpr uint16_t ink[] PROGMEM = {
    0x0000, 0xFFFF, 0xA69F, 0x073F, 0x094B, 0x0479, 0xC51F, 0x839F,
    0xFE00, 0xFFF0, 0xB320, 0xFB3C, 0x30B0, 0x2A96, 0x77FD, 0x3D9F
};

// Pixel rows face left, '.' is transparent and 0..F index ink[].
constexpr char beanie[][16] PROGMEM = {
    "........111....",
    ".......12121...",
    "........111....",
    ".....455554....",
    "....53F3F3F5...",
    "...53F3F3F3F5..",
    "..53F3F3F3F3F5.",
    ".44444444444444",
    ".4E1E1E1E1E1E14",
    ".45555555555554"
};
constexpr char crown[][16] PROGMEM = {
    ".......9.......",
    "9.....898.....9",
    "88....898....88",
    "898..88988..898",
    ".89888A8A88898.",
    ".8888A3E3A8888.",
    ".A8888A8A8888A.",
    ".9999999999999.",
    ".AAAAAAAAAAAAA."
};
constexpr char goggles[][17] PROGMEM = {
    "..4444444.......",
    ".43EEEEE34......",
    "43F11FFFF34.....",
    "4E1FF00FFE444444",
    "4EFFF03FFE355555",
    "43FFFFFFF3444444",
    ".43EEEEE34......",
    "..4444444......."
};
constexpr char visor[][19] PROGMEM = {
    "...44444444444444.",
    ".4BBBBBBBBBBBBBB4.",
    "4C1ECCC3CCC3CCCC44",
    "4E3CCC3CCC3CCCBB54",
    "43333333333333444.",
    ".4444444444444...."
};
constexpr char halo[][22] PROGMEM = {
    "......776666677......",
    "..77661.......16677..",
    ".6C...............C6.",
    "7C.................C7",
    ".76C.............C67.",
    "...776661111166677..."
};
} // namespace orcaCompanion
