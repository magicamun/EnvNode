// EnvNode: see repository LICENSE.
#include "AnalogHydroPressureDescriptor.h"
#include "ModuleProfileTemplate.h"
namespace EnvNode {
namespace {
#include "AnalogHydroPressureProfile.generated.inc"
#include "AnalogHydroPressureRev08Profile.generated.inc"
}
CompactCborStatus AnalogHydroPressureDescriptor::encode(const ModuleManufacturingData& data,
    uint8_t* output, size_t capacity, size_t& size, Revision revision) {
    size = 0;
    const bool rev08 = revision == Revision::Rev08;
    const auto* profile = rev08 ? AnalogHydroPressureRev08ProfileTemplate : AnalogHydroPressureProfileTemplate;
    const size_t profileSize = rev08 ? sizeof(AnalogHydroPressureRev08ProfileTemplate) : sizeof(AnalogHydroPressureProfileTemplate);
    return output && capacity && instantiateModuleProfile(profile, profileSize, data, output, capacity, size)
        ? CompactCborStatus::Success : CompactCborStatus::InvalidArgument;
}
}
