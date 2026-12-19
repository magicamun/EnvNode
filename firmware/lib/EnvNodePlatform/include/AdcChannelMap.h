// EnvNode: see repository LICENSE.
#pragma once
#include "AdcChannelLookup.h"
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#endif

// Native tests and the DMA recovery harness model the Classic ESP32.
#if !defined(ARDUINO_ARCH_ESP32) || defined(CONFIG_IDF_TARGET_ESP32)
#include "ClassicAdcChannels.h"
namespace EnvNode {
namespace AdcChannelMap {
using ClassicAdcChannels::Routes;
}
}
#else
#error "No ADC channel map selected for this processor"
#endif

namespace EnvNode {
namespace AdcChannelMap {
constexpr uint8_t Count = sizeof(Routes) / sizeof(Routes[0]);
}

static inline bool resolveAdcChannel(uint8_t gpio, AdcChannel& result, uint8_t* routeIndex = nullptr) {
    return AdcChannelMap::lookup(AdcChannelMap::Routes, gpio, result, routeIndex);
}
}
