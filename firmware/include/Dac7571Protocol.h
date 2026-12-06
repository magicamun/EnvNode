// EnvNode-owned: see repository LICENSE.
#pragma once
#include "HardwareResources.h"
#include "ActuatorLevel.h"
namespace EnvNode {
// Shared protocol constraints, independent of the runtime driver instance.
inline bool dac7571ResourceSupported(const HardwareResourceAssignment& hardware) {
    // 0x48 is broadcast, never a configurable primary target.
    return hardware.kind==HardwareResourceKind::I2C
        && (hardware.i2c.address==0x4c || hardware.i2c.address==0x4d);
}
inline uint16_t dac7571CodeForLevel(ActuatorLevel level) {
    return (static_cast<uint32_t>(level.percent())*4095U+50U)/100U;
}
}
