// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>
#ifdef ARDUINO_ARCH_ESP32
#include <driver/gpio.h>
#endif

namespace EnvNode {
namespace GpioCapabilities {
#ifdef ARDUINO_ARCH_ESP32
constexpr uint64_t InputMask = SOC_GPIO_VALID_GPIO_MASK;
constexpr uint64_t OutputMask = SOC_GPIO_VALID_OUTPUT_GPIO_MASK;
#else
// Native tests model the Classic ESP32, including pins reserved by the board.
constexpr uint64_t InputMask = (UINT64_C(0xFF) << 32) | UINT64_C(0x0EFFFFFF);
constexpr uint64_t OutputMask = InputMask & ((UINT64_C(1) << 34) - 1);
#endif
}

// Port maps can contain any byte. Check the shift count before reading a mask.
constexpr bool supportsDigitalInput(uint8_t gpio) {
    return gpio < 64 && (GpioCapabilities::InputMask & (UINT64_C(1) << gpio)) != 0;
}

constexpr bool supportsDigitalOutput(uint8_t gpio) {
    return gpio < 64 && (GpioCapabilities::OutputMask & (UINT64_C(1) << gpio)) != 0;
}

// Classic PortMap analog range, not a list of every ADC channel on the chip.
constexpr bool supportsAnalogInput(uint8_t gpio) {
    return gpio >= 32 && gpio <= 39;
}

// On Classic the internal pull-up and output masks coincide.
constexpr bool supportsInternalPullup(uint8_t gpio) {
    return supportsDigitalOutput(gpio);
}
}
