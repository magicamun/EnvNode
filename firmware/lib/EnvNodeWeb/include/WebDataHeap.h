// EnvNode: see repository LICENSE.
#pragma once
#include <Arduino.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif

namespace EnvNode {
// Match runtime_health. Internal memory alone also includes word-only blocks.
inline unsigned webFreeHeap8() {
#if defined(ARDUINO_ARCH_ESP32)
    return heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
    return ESP.getFreeHeap();
#endif
}
inline unsigned webLargestHeap8() {
#if defined(ARDUINO_ARCH_ESP32)
    return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
    return ESP.getMaxAllocHeap();
#endif
}
}
