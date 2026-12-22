#ifndef __RADIO_MEM_H__
#define __RADIO_MEM_H__
/*
    Internal-DRAM contiguous-block guard for radio bring-up on no-PSRAM boards.

    On boards without PSRAM (e.g. m5stack-cardputer) the Wi-Fi and BLE stacks —
    plus the SD/SPI DMA buffers — all compete for the SAME internal DRAM. What
    actually gates them is not total free heap but the LARGEST CONTIGUOUS
    DMA-capable block. When that block is exhausted, esp_wifi_init /
    esp_bt_controller_init fail deep inside the SDK and leave the driver in a
    half-initialized state, which then crashes (LoadProhibited / abort()) on the
    next operation.

    These helpers let callers refuse to start a radio *before* touching it when
    there isn't enough contiguous DMA memory, turning an unavoidable crash into a
    clean, user-visible error.
*/
#include <esp_heap_caps.h>
#include <stddef.h>
#include "core/wifi/wifi_common.h"
#include <WiFi.h>
#include "modules/orca/orca_core.h"
#if defined(ORCA_CORE_AVAILABLE) && defined(BUTTONS_IDF_COMPONENT)
#define ORCA_RADIO_GUARD
#include "modules/orca/ui/orca_notify.h"
constexpr uint8_t ORCA_BLE_SCAN_LIMIT = 32;
#include <stdio.h>
#include <NimBLEDevice.h>
#include <NimBLEScan.h>
#include <esp_bt.h>
bool bleSessionBusy();
bool bleEndSession(NimBLEScan *scan);
#endif

// Largest contiguous DMA-capable internal block, in bytes. This is the number
// that gates Wi-Fi/BLE controller init.
static inline size_t radioLargestDmaBlock() { return heap_caps_get_largest_free_block(MALLOC_CAP_DMA); }

// Minimum contiguous DMA block required BEFORE bringing Wi-Fi up (checked at the
// scan/menu entry, i.e. before esp_wifi is touched at all).
constexpr size_t RADIO_WIFI_MIN_DMA_BLOCK = 15 * 1024;

// Minimum contiguous DMA block required before bringing the BLE stack up.
// Measured on Cardputer ADV: with the SDR bank reserved the menu heap only has
// ~15.8 kB contiguous and the controller still fails ("Malloc failed"), so the
// threshold must sit comfortably above that; the SDR bank hand-off below gives
// the heap ~64 kB more when the check fails.
constexpr size_t RADIO_BLE_MIN_DMA_BLOCK = 48 * 1024;

#ifdef ORCA_RADIO_GUARD
// Only a running, Wi-Fi-exclusive BLE host has already paid the stack cost.
static inline bool radioDmaFits(const multi_heap_info_t &dma, bool warmBle) {
    return dma.total_free_bytes >= (warmBle ? 56u : 80u) * 1024 &&
           dma.largest_free_block >= (warmBle ? 12u : 24u) * 1024;
}

static inline const char *radioDmaError(bool warmBle) {
    multi_heap_info_t dma{};
    heap_caps_get_info(&dma, MALLOC_CAP_DMA);
    if (radioDmaFits(dma, warmBle)) return nullptr;
    // The panel keeps the notice across frames. Capture before teardown frees DMA.
    static char warning[24];
    snprintf(warning, sizeof(warning), "Low DMA %u/%uK",
             unsigned(dma.total_free_bytes / 1024), unsigned(dma.largest_free_block / 1024));
    return warning;
}

static inline bool radioBtActive() {
    return NimBLEDevice::isInitialized() || esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_IDLE;
}

// A second stack's allocation cost cannot be predicted from the pre-init
// snapshot. Leave the user's other radio alone and request an explicit OFF.
static inline const char *radioBleScanError(bool requireHost = false) {
    if (WiFi.getMode() != WIFI_MODE_NULL || xTaskGetHandle("wifiConnectTask")) return "Turn off Wi-Fi";
    const bool warm = NimBLEDevice::isInitialized();
    const auto controller = esp_bt_controller_get_status();
    if (warm && controller != ESP_BT_CONTROLLER_STATUS_ENABLED) return "BLE busy";
    if (!warm && (requireHost || controller != ESP_BT_CONTROLLER_STATUS_IDLE)) return "BLE busy";
    return radioDmaError(warm);
}

static inline const char *radioWifiScanError() {
    if (radioBtActive()) return "Turn off BLE";
    return radioDmaError(false);
}

// Only start a cold controller we own. A controller without a NimBLE host
// may be transitioning or owned elsewhere; don't initialize it a second time.
static inline const char *radioStartIdleBle() {
    if (const char *error = radioBleScanError()) return error;
    if (bleSessionBusy()) return "BLE busy";
    if (NimBLEDevice::isInitialized() || NimBLEDevice::init("")) return nullptr;
    if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_INITED) esp_bt_controller_deinit();
    return "BLE init failed";
}
#endif

static inline bool radioBleDmaReady() {
#ifdef ORCA_RADIO_GUARD
    multi_heap_info_t dma{};
    heap_caps_get_info(&dma, MALLOC_CAP_DMA);
    return radioDmaFits(dma, false);
#else
    return radioLargestDmaBlock() >= RADIO_BLE_MIN_DMA_BLOCK;
#endif
}

// SDR bank hand-off (implemented in modules/wifi/sdr.cpp): the SDR engine's
// 64 KiB SRAM bank is kept out of the heap behind a fence allocation so the IQ
// record/jammer can always start; when a radio bring-up finds the heap too
// small, releasing the fence returns the bank to the heap. After that the SDR
// needs a reboot (it refuses cleanly instead of corrupting the heap).
#if !defined(LITE_VERSION) && !defined(BRUCE_NO_SDR_JAMMER)
void sdrBankReleaseForRadio();
void sdrBankHeapInit();
#else
static inline void sdrBankReleaseForRadio() {}
static inline void sdrBankHeapInit() {}
#endif

static inline bool radioHasMemForWifi() {
#ifdef ORCA_RADIO_GUARD
    return !radioWifiScanError();
#else
    if (radioLargestDmaBlock() >= RADIO_WIFI_MIN_DMA_BLOCK) return true;
    // Heap looks tight: hand the SDR bank back to the heap before Wi-Fi init
    sdrBankHeapInit();
    sdrBankReleaseForRadio();
    return radioLargestDmaBlock() >= RADIO_WIFI_MIN_DMA_BLOCK;
#endif
}

static inline bool radioHasMemForBle() {
#ifdef ORCA_RADIO_GUARD
    return radioBleDmaReady(); // Never erase stored AP credentials on a rejected scan.
#else
    if (radioBleDmaReady()) return true;

    // Not enough DMA memory - first hand the SDR bank back to the heap
    sdrBankHeapInit();
    sdrBankReleaseForRadio();
    if (radioBleDmaReady()) {
        return true;
    }

    // Still not enough - try to free WiFi
    Serial.println("[RAM] Low contiguous DMA memory for BLE, attempting to free WiFi...");

    // Disconnect WiFi if active
    if (WiFi.getMode() != WIFI_MODE_NULL || wifiConnected) {
        wifiDisconnect();
        delay(200);
        #ifdef WIFI_DEINIT_ON_DISCONNECT
        WiFi.mode(WIFI_OFF);
        #endif
        delay(300);
    }

    // Recheck after freeing WiFi
    if (radioBleDmaReady()) {
        Serial.printf("[RAM] WiFi freed, DMA block: %d bytes\n", radioLargestDmaBlock());
        return true;
    }

    // Still not enough - return false, caller shows error
    Serial.printf("[RAM] BLE: DMA free/max %u/%u bytes\n",
                  unsigned(heap_caps_get_free_size(MALLOC_CAP_DMA)), unsigned(radioLargestDmaBlock()));
    return false;
#endif
}

#endif // __RADIO_MEM_H__
