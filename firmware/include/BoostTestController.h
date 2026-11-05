// EnvNode: see repository LICENSE.
#pragma once
#include "ModuleDiscoveryService.h"
#include "IMonotonicClock.h"
#include "Logger.h"
namespace EnvNode {
// Bench-only manual release, never persisted or automatically restarted.
class BoostTestController {
public:
    static constexpr uint32_t DurationMs = 30000;
    using Output = bool (*)(GpioResource, bool);
    BoostTestController(const ModuleDiscoveryService& modules, IMonotonicClock& clock,
        ILogger& logger, Output output) : modules_(modules), clock_(clock), logger_(logger), output_(output) {}
    bool identity(ModuleSlot slot, char (&token)[33]) const;
    bool start(ModuleSlot slot, const char* token);
    void stop();
    void service();
    bool active() const { return active_; }
    ModuleSlot slot() const { return slot_; }
    uint32_t remainingMs() const;
private:
    bool eligible(ModuleSlot slot, GpioResource& gpio) const;
    const ModuleDiscoveryService& modules_; IMonotonicClock& clock_; ILogger& logger_; Output output_;
    bool active_ = false; ModuleSlot slot_ = ModuleSlot::A; GpioResource gpio_;
    uint32_t startedMs_ = 0; uint8_t identity_[16] = {};
};
}
