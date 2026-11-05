// EnvNode: see repository LICENSE.
#include "AnalogHydroPressureDescriptor.h"
#include "ModuleProfileTemplate.h"
namespace EnvNode {
namespace {
#include "AnalogHydroPressureProfile.generated.inc"
}
CompactCborStatus AnalogHydroPressureDescriptor::encode(const ModuleManufacturingData& data,
    uint8_t* output, size_t capacity, size_t& size) {
    size = 0;
    return output && capacity && instantiateModuleProfile(AnalogHydroPressureProfileTemplate,
        sizeof(AnalogHydroPressureProfileTemplate), data, output, capacity, size)
        ? CompactCborStatus::Success : CompactCborStatus::InvalidArgument;
}
}
