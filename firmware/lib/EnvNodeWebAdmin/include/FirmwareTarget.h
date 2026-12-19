// EnvNode: see repository LICENSE.
#pragma once
#include "HardwareTargets.generated.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#include <esp_app_format.h>
#endif

// String literals also initialize the linker-retained application descriptor.
#define ENVNODE_DEVICE_MARKER "EnvNode:Device1"
#define ENVNODE_TESTER_MARKER "EnvNode:Tester1"

namespace EnvNode {
// ESP image header, 16-bit little-endian chip ID at bytes 12 and 13.
constexpr size_t FirmwareChipOffset = 12;
#ifdef ARDUINO_ARCH_ESP32
static_assert(offsetof(esp_image_header_t, chip_id) == FirmwareChipOffset, "Unexpected ESP image header");
constexpr uint16_t InstalledFirmwareChip = CONFIG_IDF_FIRMWARE_CHIP_ID;
#else
constexpr uint16_t InstalledFirmwareChip = 0; // Native tests model Classic.
#endif

struct FirmwareTarget {
    const char* type;
    uint16_t chip;
};

// ESP image header, first segment header and esp_app_desc_t, followed by
// .rodata_custom_desc. The build verifies this location in the exported BIN.
constexpr size_t FirmwareTargetOffset = 24 + 8 + 256;
constexpr size_t FirmwareTargetSize = 16;
constexpr size_t FirmwareHardwareOffset = FirmwareTargetOffset + FirmwareTargetSize;
constexpr size_t FirmwareHardwareSize = sizeof(ENVNODE_OTA_TARGET_MARKER);
static_assert(FirmwareHardwareSize == 8, "Unexpected OTA hardware marker");
constexpr size_t FirmwareDescriptorSize = FirmwareTargetSize + FirmwareHardwareSize;
constexpr size_t FirmwareHeaderBytes = FirmwareTargetOffset + FirmwareDescriptorSize;
static_assert(sizeof(ENVNODE_DEVICE_MARKER) == FirmwareTargetSize &&
              sizeof(ENVNODE_TESTER_MARKER) == FirmwareTargetSize, "Invalid OTA marker length");
extern "C" const char envnodeOtaTarget[FirmwareDescriptorSize];

inline const char* firmwareType(const char* marker) {
    if (!memcmp(marker, ENVNODE_DEVICE_MARKER, FirmwareTargetSize)) return "EnvNode";
    if (!memcmp(marker, ENVNODE_TESTER_MARKER, FirmwareTargetSize)) return "Tester";
    return nullptr;
}

inline const char* imageFirmwareType(const uint8_t* data, size_t length) {
    if (!data || length < FirmwareHeaderBytes || data[0] != 0xe9)
        return nullptr;
    return firmwareType(reinterpret_cast<const char*>(data + FirmwareTargetOffset));
}

inline FirmwareTarget imageFirmwareTarget(const uint8_t* data, size_t length) {
    const char* type = imageFirmwareType(data, length);
    if (!type) return {nullptr, 0xffff};
    const uint16_t chip = data[FirmwareChipOffset] | (uint16_t(data[FirmwareChipOffset + 1]) << 8);
    return {type, chip};
}

enum class FirmwareUploadDecision { Accept, InvalidImage, WrongChip, WrongHardware, ConfirmationRequired };

inline FirmwareUploadDecision checkFirmwareUpload(const uint8_t* data, size_t length,
                                                  const char* confirmedType) {
    const auto target = imageFirmwareTarget(data, length);
    const char* installed = firmwareType(envnodeOtaTarget);
    if (!target.type || !installed) return FirmwareUploadDecision::InvalidImage;
    if (target.chip != InstalledFirmwareChip) return FirmwareUploadDecision::WrongChip;
    if (memcmp(data + FirmwareHardwareOffset, ENVNODE_OTA_TARGET_MARKER, FirmwareHardwareSize))
        return FirmwareUploadDecision::WrongHardware;
    if (strcmp(target.type, installed) && (!confirmedType || strcmp(target.type, confirmedType)))
        return FirmwareUploadDecision::ConfirmationRequired;
    return FirmwareUploadDecision::Accept;
}
}
