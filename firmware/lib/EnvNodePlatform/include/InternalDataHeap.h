// EnvNode: see repository LICENSE.
#pragma once
#include <Arduino.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif

namespace EnvNode {
// Require byte-addressable internal RAM to exclude PSRAM and word-only blocks.
inline uint32_t freeInternalHeap8() {
#if defined(ARDUINO_ARCH_ESP32)
    return heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
    return ESP.getFreeHeap();
#endif
}

inline uint32_t largestInternalHeap8() {
#if defined(ARDUINO_ARCH_ESP32)
    return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
    return ESP.getMaxAllocHeap();
#endif
}
}
