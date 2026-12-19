// EnvNode: see repository LICENSE.
#pragma once
#include "AcquisitionModeSelection.h"
#include "SensorImplementationRegistry.h"

namespace EnvNode {
// Registry identity and board resource validation remain separate.
constexpr bool sensorDriverAvailable(SensorImplementation implementation) {
    return implementation == SensorImplementation::SCT013 ? ENVNODE_SCT_MODE != ENVNODE_SCT_OFF
        : implementation == SensorImplementation::RainDetector ? ENVNODE_RAIN_FREQUENCY_AVAILABLE
        : true;
}

constexpr bool sensorActivationAllowed(SensorImplementation implementation, bool enabled) {
    return !enabled || sensorDriverAvailable(implementation);
}

template<typename Slots>
bool sensorDriversAvailableForRestore(const Slots& slots) {
    for (const auto& slot : slots) {
        if (!sensorActivationAllowed(slot.implementation, slot.enabled)) return false;
    }
    return true;
}
}
