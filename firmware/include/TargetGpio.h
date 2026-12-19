// EnvNode: see repository LICENSE.
#pragma once
#include "GpioCapabilities.h"

namespace EnvNode {
namespace TargetGpio {
#if defined(ENVNODE_TARGET_CLASSIC_DEVKITC) && defined(ENVNODE_PROCESSOR_CLASSIC)
// 38-pin ESP32-DevKitC, WROOM pinout. Keep UART0 available for serial I/O.
constexpr uint64_t Uart0 = (UINT64_C(1) << 1) | (UINT64_C(1) << 3);
constexpr uint64_t SpiFlash = UINT64_C(0x3f) << 6; // GPIO6 through GPIO11
constexpr uint64_t NotExposed = (UINT64_C(1) << 37) | (UINT64_C(1) << 38);
constexpr uint64_t Reserved = Uart0 | SpiFlash | NotExposed;
#else
#error "Select GPIO reservations for the EnvNode hardware target"
#endif
constexpr uint64_t Available = GpioCapabilities::InputMask & ~Reserved;
}

constexpr bool isTargetGpioAllowed(uint8_t pin) {
    return pin < 64 && (TargetGpio::Available & (UINT64_C(1) << pin)) != 0;
}
}
