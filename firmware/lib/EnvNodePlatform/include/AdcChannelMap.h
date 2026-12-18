// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>

namespace EnvNode {
struct AdcChannel {
    uint8_t unit; // Physical ADC number, not an ESP-IDF enum or DMA pattern index.
    uint8_t channel;
};

namespace AdcChannelMap {
// Classic ESP32 routes currently supported by SCT. Board permissions are separate.
struct Route {
    uint8_t gpio;
    AdcChannel adc;
};
constexpr Route Routes[] = {
    {34, {1, 6}},
    {35, {1, 7}},
    {36, {1, 0}},
    {39, {1, 3}},
};
constexpr uint8_t Count = sizeof(Routes) / sizeof(Routes[0]);
}

// The optional dense index lets a driver keep one stable context per route.
static inline bool resolveAdcChannel(uint8_t gpio, AdcChannel& result, uint8_t* routeIndex = nullptr) {
    for (uint8_t i = 0; i < AdcChannelMap::Count; ++i) {
        const auto& route = AdcChannelMap::Routes[i];
        if (route.gpio != gpio) continue;
        result = route.adc;
        if (routeIndex) *routeIndex = i;
        return true;
    }
    return false;
}
}
