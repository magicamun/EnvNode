// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>
#ifdef ARDUINO_ARCH_ESP32
#include <driver/gpio.h>
#endif

namespace EnvNode {
namespace GpioCapabilities {
#ifdef ARDUINO_ARCH_ESP32
constexpr uint64_t SdkInputMask = SOC_GPIO_VALID_GPIO_MASK;
constexpr uint64_t SdkOutputMask = SOC_GPIO_VALID_OUTPUT_GPIO_MASK;
#else
// Native tests model the Classic ESP32, including pins reserved by the board.
constexpr uint64_t SdkInputMask = (UINT64_C(0xFF) << 32) | UINT64_C(0x0EFFFFFF);
constexpr uint64_t SdkOutputMask = SdkInputMask & ((UINT64_C(1) << 34) - 1);
#endif

#if !defined(ARDUINO_ARCH_ESP32) || defined(CONFIG_IDF_TARGET_ESP32)
// The Classic SDK mask includes GPIO20, which has no physical pin.
constexpr uint64_t InputMask = SdkInputMask & ~(UINT64_C(1) << 20);
#else
constexpr uint64_t InputMask = SdkInputMask;
#endif
constexpr uint64_t OutputMask = SdkOutputMask & InputMask;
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
