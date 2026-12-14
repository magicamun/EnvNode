// EnvNode: see repository LICENSE.
#pragma once
#include "DuoRelayDescriptor.h"
namespace EnvNode {
class AnalogHydroPressureDescriptor {
public:
    static constexpr size_t MaximumEncodedSize = 1536;
    enum class Revision { Rev06, Rev08 };
    static CompactCborStatus encode(const ModuleManufacturingData&, uint8_t*, size_t, size_t&,
        Revision = Revision::Rev06);
};
}
