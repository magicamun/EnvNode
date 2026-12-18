// EnvNode: see repository LICENSE.
#pragma once
#include <esp_system.h>

namespace EnvNode {
inline bool wasBrownoutReset() {
    return esp_reset_reason() == ESP_RST_BROWNOUT;
}
}
