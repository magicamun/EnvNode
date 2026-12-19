// EnvNode: see repository LICENSE.
#pragma once
#include "ProcessorPlatform.h"
#include "AdcChannelLookup.h"

// A physical route alone grants no board or SCT permission.
#include ENVNODE_PLATFORM_HEADER(AdcChannels.h)

namespace EnvNode {
inline bool resolveProcessorAdc(uint8_t gpio, AdcChannel& result) {
    return AdcChannelMap::lookup(ProcessorAdc::Routes, gpio, result);
}
}
