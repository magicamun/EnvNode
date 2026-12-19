// EnvNode: see repository LICENSE.
#pragma once
#include "DriverSelection.h"
#include "AdcChannelLookup.h"

#if ENVNODE_SCT_DMA_DRIVER == ENVNODE_DRIVER_AVAILABLE || ENVNODE_SCT_TIMER_DRIVER == ENVNODE_DRIVER_AVAILABLE
#include ENVNODE_PLATFORM_HEADER(SctChannels.h)
#else
#error "No SCT ADC channel map selected for this processor"
#endif

namespace EnvNode {
namespace AdcChannelMap {
constexpr uint8_t Count = sizeof(Routes) / sizeof(Routes[0]);
}

static inline bool resolveAdcChannel(uint8_t gpio, AdcChannel& result, uint8_t* routeIndex = nullptr) {
    return AdcChannelMap::lookup(AdcChannelMap::Routes, gpio, result, routeIndex);
}
}
