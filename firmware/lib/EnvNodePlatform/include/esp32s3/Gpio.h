// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>

namespace EnvNode {
namespace GpioCapabilities {
// Physical IO only. Module flash, PSRAM and board wiring can reserve pins.
constexpr uint64_t InputMask = ((UINT64_C(1) << 49) - 1) & ~(UINT64_C(0xf) << 22);
constexpr uint64_t OutputMask = InputMask;
constexpr uint64_t PullupMask = InputMask;
constexpr uint64_t AnalogMask = UINT64_C(0x3ff) << 1;
}
}
