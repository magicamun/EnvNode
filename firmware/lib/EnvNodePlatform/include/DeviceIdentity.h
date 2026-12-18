// EnvNode: see repository LICENSE.
#pragma once
#include <Arduino.h>

namespace EnvNode {
// Preserve the numeric byte order used by existing discovery and UDP IDs.
inline uint64_t deviceMac48() {
    return ESP.getEfuseMac() & 0x0000FFFFFFFFFFFFULL;
}
}
