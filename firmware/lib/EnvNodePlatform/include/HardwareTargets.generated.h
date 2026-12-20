// EnvNode: see repository LICENSE. Generated; do not edit.
#pragma once
#include "GpioCapabilities.h"

#if (defined(ENVNODE_TARGET_CLASSIC_DEVKITC_WROOM_38)) != 1
#error "Select exactly one EnvNode hardware target"
#elif defined(ENVNODE_TARGET_CLASSIC_DEVKITC_WROOM_38)
#if !defined(ENVNODE_PROCESSOR_CLASSIC)
#error "Select GPIO reservations for the matching processor"
#endif
#define ENVNODE_OTA_TARGET_MARKER "HT:0001"
namespace EnvNode {
namespace TargetGpio {
constexpr uint16_t HardwareTargetId = 1;
constexpr uint64_t SpiFlash = UINT64_C(0x0000000000000fc0);
constexpr uint64_t Uart0 = UINT64_C(0x000000000000000a);
constexpr uint64_t NotExposed = UINT64_C(0x0000006000000000);
constexpr uint64_t Reserved = NotExposed | SpiFlash | Uart0;
constexpr uint8_t IdentitySda = 21;
constexpr uint8_t IdentityScl = 22;
}
}
#endif

namespace EnvNode {
inline const char* hardwareTargetName(uint16_t id) {
    switch (id) {
        case 1: return "ESP32 DevKitC WROOM 38";
        default: return nullptr;
    }
}
}
