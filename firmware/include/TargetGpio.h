// EnvNode: see repository LICENSE.
#pragma once
#include "GpioCapabilities.h"
#include <HardwareTargets.generated.h>

namespace EnvNode {
namespace TargetGpio {
constexpr uint64_t Available = GpioCapabilities::InputMask & ~Reserved;
}

constexpr bool isTargetGpioAllowed(uint8_t pin) {
    return pin < 64 && (TargetGpio::Available & (UINT64_C(1) << pin)) != 0;
}
}
