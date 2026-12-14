// EnvNode: see repository LICENSE.
#include "BoostTestController.h"
#include <cstring>
namespace EnvNode {
bool BoostTestController::eligible(ModuleSlot slot, GpioResource& gpio) const {
    const auto* module = modules_.result(slot);
    const auto* physical = boardModuleSlot(currentBoardProfile(), slot);
    if (!module || !physical || !module->identified() || !module->descriptorHasInstanceId
        || module->descriptorCompatibility != HardwareDescriptorCompatibilityStatus::Compatible
        || !module->descriptor.typeId.equals("org.envnode.module.analog-hydro-pressure")
        || module->descriptor.hardwareRevision.major != 0) return false;
    const auto& d = module->descriptor;
    if (d.hardwareRevision.minor != 6 && d.hardwareRevision.minor != 8) return false;
    for (size_t i=0; i<d.deviceCount; ++i) {
        const auto& device=d.devices[i];
        if (device.kind!=HardwareDescriptorDeviceKind::Infrastructure || !device.hasSafeLevel || device.safeLevelHigh) continue;
        for (size_t b=0; b<device.bindingCount; ++b) {
            const auto& binding=device.bindings[b];
            if (!binding.name.equals("safe-output")) continue;
            for (size_t r=0; r<d.requirementCount; ++r) {
                const auto& requirement=d.requirements[r];
                if (requirement.kind!=HardwareDescriptorResourceKind::Gpio
                    || !requirement.resource.equals("AUX_GPIO2")
                    || !requirement.capabilities.contains(HardwareDescriptorCapabilityCode::DigitalOutput)
                    || requirement.id.size!=binding.target.size
                    || std::memcmp(requirement.id.data,binding.target.data,binding.target.size)) continue;
                gpio=physical->auxGpio2; return true;
            }
        }
    }
    return false;
}
bool BoostTestController::identity(ModuleSlot slot, char (&token)[33]) const {
    GpioResource gpio;
    if (!eligible(slot,gpio)) { token[0]=0;return false; }
    const char hex[]="0123456789abcdef";
    const auto* module=modules_.result(slot);
    for (size_t i=0;i<16;++i) {token[i*2]=hex[module->descriptorInstanceId[i]>>4];token[i*2+1]=hex[module->descriptorInstanceId[i]&15];}
    token[32]=0;return true;
}
bool BoostTestController::start(ModuleSlot slot, const char* token) {
    service();
    char expected[33];GpioResource gpio;
    if (active_ || continuousActive(slot) || !output_ || !token || !identity(slot,expected)
        || std::strcmp(token,expected) || !eligible(slot,gpio)) return false;
    slot_=slot;gpio_=gpio;startedMs_=clock_.nowMs();
    std::memcpy(identity_,modules_.result(slot)->descriptorInstanceId,sizeof(identity_));
    if (!output_(gpio_,true)) {
        output_(gpio_,false);logger_.error("Boost bench test output/timer unavailable");return false;
    }
    active_=true;
    logger_.infof("Boost bench test ON slot=%s limit_ms=30000",moduleSlotName(slot_));
    return true;
}
void BoostTestController::stop() {
    if (!active_) return;
    output_(gpio_,false);active_=false;
    logger_.infof("Boost bench test OFF slot=%s",moduleSlotName(slot_));
}
void BoostTestController::updateContinuousSupply(const SensorSlotConfiguration* slots) {
    if (!continuousOutput_) return;
    bool requested[ModuleDiscoveryService::SlotCount] = {};
    if (slots) {
        for (size_t i = 0; i < MaxSensorSlotCount; ++i) {
            const auto& sensor = slots[i];
            if (!sensor.enabled || sensor.implementation != SensorImplementation::Ads1115) continue;
            if (sensor.probeSupply == ProbeSupply::SlotA) requested[static_cast<size_t>(ModuleSlot::A)] = true;
            if (sensor.probeSupply == ProbeSupply::SlotB) requested[static_cast<size_t>(ModuleSlot::B)] = true;
        }
    }
    for (size_t i = 0; i < ModuleDiscoveryService::SlotCount; ++i) {
        auto& current = continuous_[i];
        const auto slot = static_cast<ModuleSlot>(i);
        GpioResource gpio;
        const bool enable = requested[i] && eligible(slot, gpio)
            && modules_.result(slot)->descriptor.hardwareRevision.minor == 8;
        if (current.active && (!enable || current.gpio.number != gpio.number)) {
            continuousOutput_(current.gpio, false);
            current.active = false;
            logger_.infof("Probe supply OFF slot=%s", moduleSlotName(slot));
        }
        if (enable && !current.active) {
            if (active_ && slot_ == slot) stop();
            if (continuousOutput_(gpio, true)) {
                current.gpio = gpio;
                current.active = true;
                logger_.infof("Probe supply ON slot=%s", moduleSlotName(slot));
            }
        }
    }
}
uint32_t BoostTestController::remainingMs() const {
    if (!active_) return 0;
    const uint32_t elapsed=static_cast<uint32_t>(clock_.nowMs()-startedMs_);
    return elapsed>=DurationMs?0:DurationMs-elapsed;
}
void BoostTestController::service() {
    if (!active_) return;
    GpioResource gpio;
    if (!remainingMs() || !eligible(slot_,gpio) || gpio.number!=gpio_.number
        || std::memcmp(identity_,modules_.result(slot_)->descriptorInstanceId,sizeof(identity_))) stop();
}
}
