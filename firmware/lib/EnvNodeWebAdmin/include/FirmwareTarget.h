// EnvNode: see repository LICENSE.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace EnvNode {
// ESP image header, first segment header and esp_app_desc_t, followed by
// .rodata_custom_desc. The build verifies this location in the exported BIN.
constexpr size_t FirmwareTargetOffset = 24 + 8 + 256;
constexpr size_t FirmwareTargetSize = 16;
extern "C" const char envnodeOtaTarget[FirmwareTargetSize];

inline const char* firmwareType(const char* marker) {
    if (!memcmp(marker, "EnvNode:Device1", FirmwareTargetSize)) return "EnvNode";
    if (!memcmp(marker, "EnvNode:Tester1", FirmwareTargetSize)) return "Tester";
    return nullptr;
}

inline const char* imageFirmwareType(const uint8_t* data, size_t length) {
    if (!data || length < FirmwareTargetOffset + FirmwareTargetSize || data[0] != 0xe9)
        return nullptr;
    return firmwareType(reinterpret_cast<const char*>(data + FirmwareTargetOffset));
}
}
