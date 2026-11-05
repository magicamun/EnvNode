#pragma once

#include "HardwareDescriptorCompatibility.h"
#include "ModuleDescriptorProvisioningTypes.h"
#include "HardwareDescriptorStore.h"
#include "ModuleDiscoveryService.h"

namespace EnvNode {

class ModuleDescriptorProvisioningService {
public:
    ModuleDescriptorProvisioningService(
        HardwareDescriptorStore& slotAStore,
        HardwareDescriptorStore& slotBStore,
        ModuleDiscoveryService& discoveryService,
        void (*applySafeOutputs)(const ModuleDiscoveryService&) = nullptr);

    bool snapshot(ModuleSlot slot,ProvisioningSnapshot& out) { auto* s=store(slot);return s&&s->snapshot(out,slot); }
    ModuleDescriptorProvisioningResult provision(
        ModuleSlot slot,
        const uint8_t* payload,
        size_t payloadSize,
        bool explicitlyConfirmed);

private:
    HardwareDescriptorStore* store(ModuleSlot slot) const;

    HardwareDescriptorStore* stores_[ModuleDiscoveryService::SlotCount];
    ModuleDiscoveryService& discoveryService_;
    void (*applySafeOutputs_)(const ModuleDiscoveryService&);
};


} // namespace EnvNode
