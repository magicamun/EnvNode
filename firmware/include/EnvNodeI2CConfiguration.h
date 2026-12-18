// EnvNode: see repository LICENSE.
#pragma once
#include "I2CBusTypes.h"
#include "GpioCapabilities.h"
#include "GpioRestrictions.h"

namespace EnvNode {
// Available before the EEPROM identifies the active EnvNode board profile.
constexpr I2CBusConfiguration EnvNodeIdentityI2C = {
    I2CBus::I2C0, ENVNODE_IDENTITY_SDA, ENVNODE_IDENTITY_SCL
};
static_assert(EnvNodeIdentityI2C.sda != EnvNodeIdentityI2C.scl,
              "Identity SDA and SCL must be distinct");
static_assert(isPlatformGpioAllowed(EnvNodeIdentityI2C.sda) && supportsDigitalOutput(EnvNodeIdentityI2C.sda)
           && isPlatformGpioAllowed(EnvNodeIdentityI2C.scl) && supportsDigitalOutput(EnvNodeIdentityI2C.scl),
              "Identity I2C requires two permitted output pins");
}
