// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>

namespace EnvNode {
namespace GpioCapabilities {
// GPIO20 appears in the Classic SDK mask but has no physical pin.
constexpr uint64_t InputMask = (UINT64_C(0xff) << 32) | UINT64_C(0x0eefffff);
constexpr uint64_t OutputMask = InputMask & ((UINT64_C(1) << 34) - 1);
constexpr uint64_t PullupMask = OutputMask;
constexpr uint64_t AnalogMask = UINT64_C(0xff) << 32;
}
}
