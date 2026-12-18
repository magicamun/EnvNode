// EnvNode: see repository LICENSE.
#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef ARDUINO_ARCH_ESP32
#include <esp_system.h>
#else
#include <random>
#endif

namespace EnvNode {
inline void fillRandomBytes(uint8_t* buffer, size_t length) {
    if (length == 0) return;
#ifdef ARDUINO_ARCH_ESP32
    esp_fill_random(buffer, length);
#else
    std::random_device random;
    for (size_t i = 0; i < length; ++i) {
        buffer[i] = static_cast<uint8_t>(random());
    }
#endif
}
}
