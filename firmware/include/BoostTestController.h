// EnvNode: see repository LICENSE.
#pragma once
#include "ModuleDiscoveryService.h"
#include "IMonotonicClock.h"
#include "Logger.h"
#include "SensorSlotConfiguration.h"
namespace EnvNode {
// Coordinates timed bench tests and the configured continuous Rev. 0.8 supply.
class BoostTestController {
public:
    static constexpr uint32_t DurationMs = 30000;
    using Output = bool (*)(GpioResource, bool);
    BoostTestController(const ModuleDiscoveryService& modules, IMonotonicClock& clock,
        ILogger& logger, Output output, Output continuousOutput = nullptr)
        : modules_(modules), clock_(clock), logger_(logger), output_(output), continuousOutput_(continuousOutput) {}
    bool identity(ModuleSlot slot, char (&token)[33]) const;
    bool start(ModuleSlot slot, const char* token);
    void stop();
    void service();
    void updateContinuousSupply(const SensorSlotConfiguration* slots);
    bool continuousActive(ModuleSlot slot) const { return continuous_[static_cast<size_t>(slot)].active; }
    bool active() const { return active_; }
    ModuleSlot slot() const { return slot_; }
    uint32_t remainingMs() const;
private:
    bool eligible(ModuleSlot slot, GpioResource& gpio) const;
    const ModuleDiscoveryService& modules_; IMonotonicClock& clock_; ILogger& logger_; Output output_;
    struct ContinuousSupply {
        bool active = false;
        GpioResource gpio;
    };
    Output continuousOutput_;
    ContinuousSupply continuous_[ModuleDiscoveryService::SlotCount];
    bool active_ = false; ModuleSlot slot_ = ModuleSlot::A; GpioResource gpio_;
    uint32_t startedMs_ = 0; uint8_t identity_[16] = {};
};
}
