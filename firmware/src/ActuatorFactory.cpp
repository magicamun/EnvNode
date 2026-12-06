#include "ActuatorFactory.h"

#include <new>

namespace EnvNode {

ActuatorFactory::ActuatorFactory(ILogger& logger, II2CBusProvider* buses)
    : logger_(logger), buses_(buses) {
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        constructed_[index] = ActuatorImplementation::None;
    }
}

ActuatorFactory::~ActuatorFactory() {
    destroyAll();
}

ActuatorFactoryInstance ActuatorFactory::create(
    size_t storageIndex,
    const ActuatorSlotConfiguration& slot,
    ActuatorFactoryResult& result) {
    ActuatorFactoryInstance instance;
    if (storageIndex >= MaxActuatorSlotCount) {
        result = ActuatorFactoryResult::InvalidStorageIndex;
        return instance;
    }
    if (constructed_[storageIndex] != ActuatorImplementation::None) {
        result = ActuatorFactoryResult::StorageOccupied;
        return instance;
    }
    if (!slot.enabled || slot.implementation == ActuatorImplementation::None) {
        result = ActuatorFactoryResult::NoRuntimeActuator;
        return instance;
    }

    const ActuatorImplementationMetadata* metadata =
        ActuatorImplementationRegistry::find(slot.implementation);
    if (metadata == nullptr) {
        result = ActuatorFactoryResult::UnknownImplementation;
        return instance;
    }
    if (BoardCapabilities::current().validate(
            metadata->interfaceKind,
            slot.hardware,
            metadata->requiredGpioCapabilities)
        != HardwareResourceValidationResult::Valid) {
        result = ActuatorFactoryResult::InvalidResource;
        return instance;
    }

    void* target = &storage_[storageIndex];
    switch (slot.implementation) {
        case ActuatorImplementation::GpioOnOff:
            instance.onOff = new (target) GpioOnOffActuator(slot.hardware, logger_, slot.slotId);
            break;
        case ActuatorImplementation::GpioPwm:
            instance.level = new (target) GpioPwmActuator(
                slot.hardware, static_cast<uint8_t>(storageIndex), logger_, slot.slotId);
            instance.onOff = instance.level;
            break;
        case ActuatorImplementation::Dac7571:
            if(!buses_ || !dac7571ResourceSupported(slot.hardware)) {
                result=ActuatorFactoryResult::InvalidResource;
                return instance;
            }
            instance.level=new(target) Dac7571Actuator(slot.hardware,*buses_,logger_,slot.slotId);
            instance.onOff=instance.level;
            break;
        case ActuatorImplementation::None:
        default:
            result = ActuatorFactoryResult::UnknownImplementation;
            return ActuatorFactoryInstance{};
    }

    constructed_[storageIndex] = slot.implementation;
    result = ActuatorFactoryResult::Created;
    return instance;
}

void ActuatorFactory::destroy(size_t storageIndex) {
    if (constructed_[storageIndex] == ActuatorImplementation::GpioOnOff) {
        static_cast<GpioOnOffActuator*>(
            static_cast<void*>(&storage_[storageIndex]))->~GpioOnOffActuator();
    } else if (constructed_[storageIndex] == ActuatorImplementation::GpioPwm) {
        static_cast<GpioPwmActuator*>(
            static_cast<void*>(&storage_[storageIndex]))->~GpioPwmActuator();
    }
    if (constructed_[storageIndex] == ActuatorImplementation::Dac7571) {
        static_cast<Dac7571Actuator*>(static_cast<void*>(&storage_[storageIndex]))->~Dac7571Actuator();
    }
    constructed_[storageIndex] = ActuatorImplementation::None;
}

void ActuatorFactory::destroyAll() {
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        destroy(index);
    }
}

} // namespace EnvNode
