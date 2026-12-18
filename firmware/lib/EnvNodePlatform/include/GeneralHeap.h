// EnvNode: see repository LICENSE.
#pragma once
#include <Arduino.h>

namespace EnvNode {
// Preserve Arduino's heap metrics. InternalDataHeap.h explicitly filters by capability.
inline uint32_t freeHeap() { return ESP.getFreeHeap(); }
inline uint32_t largestHeapBlock() { return ESP.getMaxAllocHeap(); }
}
