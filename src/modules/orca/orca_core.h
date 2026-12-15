#pragma once

#if defined(ESP32)
#include <sdkconfig.h>
#endif

#if defined(CONFIG_IDF_TARGET_ESP32S3) && defined(USE_TFT_ESPI) && defined(HAS_2_BUTTONS) && \
    TFT_WIDTH == 170 && TFT_HEIGHT == 320 && ANALOG_BAT_PIN == 4 && !defined(HAS_TOUCH) && !defined(USE_SD_MMC)
#include <stdint.h>
#define ORCA_CORE_AVAILABLE

// Reuse the menu's 36 x 29, MSB-first silhouette.
void orcaCore(const uint8_t (&icon)[29 * 5]);
#endif
