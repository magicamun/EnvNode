// EnvNode: see repository LICENSE.
#pragma once
#include "DuoRelayDescriptor.h"
namespace EnvNode {
class AnalogHydroPressureDescriptor {
public:
    static constexpr size_t MaximumEncodedSize = 1536;
    static CompactCborStatus encode(const ModuleManufacturingData&, uint8_t*, size_t, size_t&);
};
}
