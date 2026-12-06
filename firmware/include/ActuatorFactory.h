#pragma once

#include <cstddef>
#include <type_traits>

#include "ActuatorSlotConfiguration.h"
#include "GpioOnOffActuator.h"
#include "GpioPwmActuator.h"
#include "Dac7571Actuator.h"
#include "Logger.h"

namespace EnvNode {

enum class ActuatorFactoryResult : uint8_t {
    Created,
    NoRuntimeActuator,
    InvalidStorageIndex,
    StorageOccupied,
    UnknownImplementation,
    InvalidResource,
};

struct ActuatorFactoryInstance {
    IOnOffActuator* onOff = nullptr;
    ILevelActuator* level = nullptr;
};

class ActuatorFactory {
public:
    explicit ActuatorFactory(ILogger& logger, II2CBusProvider* buses = nullptr);
    II2CBusProvider* buses() const { return buses_; }
    ~ActuatorFactory();

    ActuatorFactoryInstance create(
        size_t storageIndex,
        const ActuatorSlotConfiguration& slot,
        ActuatorFactoryResult& result);
    void destroyAll();

private:
    using ActuatorStorage = typename std::aligned_union<
        0, GpioOnOffActuator, GpioPwmActuator, Dac7571Actuator>::type;

    void destroy(size_t storageIndex);

    ILogger& logger_;
    II2CBusProvider* buses_;
    ActuatorStorage storage_[MaxActuatorSlotCount];
    ActuatorImplementation constructed_[MaxActuatorSlotCount];
};

} // namespace EnvNode
