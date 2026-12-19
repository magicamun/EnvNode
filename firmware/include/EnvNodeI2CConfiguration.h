// EnvNode: see repository LICENSE.
#pragma once
#include "I2CBusTypes.h"
#include "GpioCapabilities.h"
#include "TargetGpio.h"

namespace EnvNode {
// Available before the EEPROM identifies the active EnvNode board profile.
constexpr I2CBusConfiguration EnvNodeIdentityI2C = {
#if !defined(ARDUINO_ARCH_ESP32) && defined(ENVNODE_TEST_IDENTITY_SDA)
    I2CBus::I2C0, ENVNODE_TEST_IDENTITY_SDA, ENVNODE_TEST_IDENTITY_SCL
#else
    I2CBus::I2C0, TargetGpio::IdentitySda, TargetGpio::IdentityScl
#endif
};
static_assert(EnvNodeIdentityI2C.sda != EnvNodeIdentityI2C.scl,
              "Identity SDA and SCL must be distinct");
static_assert(isTargetGpioAllowed(EnvNodeIdentityI2C.sda) && supportsDigitalOutput(EnvNodeIdentityI2C.sda)
           && isTargetGpioAllowed(EnvNodeIdentityI2C.scl) && supportsDigitalOutput(EnvNodeIdentityI2C.scl),
              "Identity I2C requires two permitted output pins");
}
