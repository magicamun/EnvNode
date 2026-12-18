// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>

namespace EnvNode {
// EnvNode Classic port-map policy, independent of direction and board wiring.
constexpr bool isPlatformGpioAllowed(uint8_t pin) {
    return (pin <= 5 && pin != 1 && pin != 3)
        || (pin >= 12 && pin <= 19) || (pin >= 21 && pin <= 23)
        || (pin >= 25 && pin <= 27) || (pin >= 32 && pin <= 36) || pin == 39;
}
}
