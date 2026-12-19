// EnvNode: see repository LICENSE.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace EnvNode {
struct AdcChannel {
    uint8_t unit; // Physical ADC number, not an ESP-IDF enum or DMA pattern index.
    uint8_t channel;
};

namespace AdcChannelMap {
struct Route {
    uint8_t gpio;
    AdcChannel adc;
};

// The optional dense index lets a driver keep one stable context per route.
template<size_t N>
inline bool lookup(const Route (&routes)[N], uint8_t gpio, AdcChannel& result,
                   uint8_t* routeIndex = nullptr) {
    static_assert(N <= UINT8_MAX, "ADC route count must fit in a byte");
    for (uint8_t i = 0; i < N; ++i) {
        const auto& route = routes[i];
        if (route.gpio != gpio) continue;
        result = route.adc;
        if (routeIndex) *routeIndex = i;
        return true;
    }
    return false;
}
}
}
