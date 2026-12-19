// EnvNode: see repository LICENSE.
#pragma once
#include "ProcessorPlatform.h"
#include ENVNODE_PLATFORM_HEADER(Gpio.h)
#ifdef ARDUINO_ARCH_ESP32
#include <driver/gpio.h>
#endif

namespace EnvNode {
namespace GpioCapabilities {
#ifdef ARDUINO_ARCH_ESP32
static_assert((InputMask & SOC_GPIO_VALID_GPIO_MASK) == InputMask, "Unsupported input GPIO");
static_assert((OutputMask & SOC_GPIO_VALID_OUTPUT_GPIO_MASK) == OutputMask, "Unsupported output GPIO");
#endif
}

// Port maps can contain any byte. Check the shift count before reading a mask.
constexpr bool supportsDigitalInput(uint8_t gpio) {
    return gpio < 64 && (GpioCapabilities::InputMask & (UINT64_C(1) << gpio)) != 0;
}

constexpr bool supportsDigitalOutput(uint8_t gpio) {
    return gpio < 64 && (GpioCapabilities::OutputMask & (UINT64_C(1) << gpio)) != 0;
}

// Port maps use ADC1 only. Physical ADC2 routes do not grant permission.
constexpr bool supportsAnalogInput(uint8_t gpio) {
    return gpio < 64 && (GpioCapabilities::AnalogMask & (UINT64_C(1) << gpio)) != 0;
}

constexpr bool supportsInternalPullup(uint8_t gpio) {
    return gpio < 64 && (GpioCapabilities::PullupMask & (UINT64_C(1) << gpio)) != 0;
}
}
