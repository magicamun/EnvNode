// EnvNode: see repository LICENSE.
#pragma once
#include <Arduino.h>

namespace EnvNode {
inline const char* chipModel() { return ESP.getChipModel(); }
inline uint32_t cpuFrequencyMHz() { return ESP.getCpuFreqMHz(); }
inline uint32_t flashSizeBytes() { return ESP.getFlashChipSize(); }
}
