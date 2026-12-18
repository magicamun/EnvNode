// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>
#include <esp_timer.h>

namespace EnvNode {
inline int64_t monotonicTimeUs() {
    return esp_timer_get_time();
}
}
