// EnvNode: see repository LICENSE.
#pragma once
#include "ModuleDiscoveryService.h"
namespace EnvNode {
// Apply explicit, low-only safe-output bindings of compatible infrastructure.
// The composition supplies GPIO I/O; discovery and the descriptor codec do no I/O.
inline void applyModuleSafeOutputs(const ModuleDiscoveryService& discovery,
    const BoardProfile& board, void (*writeLow)(GpioResource)) {
    if (!writeLow) return;
    for (size_t i = 0; i < ModuleDiscoveryService::SlotCount; ++i) {
        const auto slotId = static_cast<ModuleSlot>(i);
        const auto* module = discovery.result(slotId);
        const auto* slot = boardModuleSlot(board, slotId);
        if (!module || !slot || !module->identified()
            || module->descriptorCompatibility != HardwareDescriptorCompatibilityStatus::Compatible) continue;
        const auto& descriptor = module->descriptor;
        for (size_t d = 0; d < descriptor.deviceCount; ++d) {
            const auto& device = descriptor.devices[d];
            if (device.kind != HardwareDescriptorDeviceKind::Infrastructure
                || !device.hasSafeLevel || device.safeLevelHigh) continue;
            for (size_t b = 0; b < device.bindingCount; ++b) {
                if (!device.bindings[b].name.equals("safe-output")) continue;
                for (size_t r = 0; r < descriptor.requirementCount; ++r) {
                    const auto& requirement = descriptor.requirements[r];
                    if (requirement.kind != HardwareDescriptorResourceKind::Gpio
                        || !requirement.capabilities.contains(HardwareDescriptorCapabilityCode::DigitalOutput)
                        || requirement.id.size != device.bindings[b].target.size) continue;
                    bool matches = true;
                    for (size_t c = 0; c < requirement.id.size; ++c)
                        if (requirement.id.data[c] != device.bindings[b].target.data[c]) matches = false;
                    if (!matches) continue;
                    if (requirement.resource.equals("AUX_GPIO1")) writeLow(slot->auxGpio1);
                    else if (requirement.resource.equals("AUX_GPIO2")) writeLow(slot->auxGpio2);
                }
            }
        }
    }
}
}
