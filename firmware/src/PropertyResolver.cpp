#include "PropertyResolver.h"

#include "SensorManager.h"
#include "ActuatorRuntime.h"
#include "ControllerRuntime.h"
#include "SensorPropertyReader.h"
#include "ActuatorPropertyReader.h"
#include "ControllerPropertyReader.h"

namespace EnvNode {

PropertyResolver::PropertyResolver(const SensorManager& sensors, const IMeasurementResolver& measurements,
    const ActuatorRuntime& actuators, const ControllerRuntime& controllers, const IPropertyReader* system, const IPropertyReader* values, const LocaleFormatter* locale)
    : sensors_(sensors), measurements_(measurements), actuators_(actuators), controllers_(controllers), system_(system), values_(values), locale_(locale) {}

bool PropertyResolver::describe(const PropertyReference& reference, PropertyDescription& result) const {
    result = PropertyDescription{};
    switch (reference.componentKind) {
        case PropertyComponentKind::Sensor: {
            const ISensor* sensor = sensors_.sensor(reference.componentId);
            if (sensor == nullptr) return false;
            return SensorPropertyReader(*sensor, measurements_).describe(reference, result);
        }
        case PropertyComponentKind::Actuator: {
            const IOnOffActuator* actuator = actuators_.onOffActuator(reference.componentId);
            if (actuator == nullptr) return false;
            return ActuatorPropertyReader(reference.componentId, *actuator, actuators_.levelActuator(reference.componentId)).describe(reference, result);
        }
        case PropertyComponentKind::Controller: {
            for (size_t i=0;i<controllers_.runtimeCount();++i) {
                ControllerRuntimeInfo info;
                if (!controllers_.runtimeInfo(i, info) || info.id != reference.componentId) continue;
                if (info.implementation == ControllerImplementation::Selector)
                    return SelectorPropertyReader(info, values_).describe(reference, result);
                if (info.implementation == ControllerImplementation::RainDetector)
                    return RainDetectorPropertyReader(info, locale_).describe(reference, result);
                break;
            }
            const IThresholdReasonProvider* provider = controllers_.reasonProvider(reference.componentId);
            if (provider == nullptr) return false;
            return ControllerPropertyReader(reference.componentId, *provider).describe(reference, result);
        }
        case PropertyComponentKind::Value: return values_ != nullptr && values_->describe(reference, result);
        case PropertyComponentKind::System: return system_ != nullptr && system_->describe(reference, result);
        default: return false;
    }
}

PropertyReadResult PropertyResolver::read(const PropertyReference& reference, PropertySnapshot& result) const {
    result = PropertySnapshot{};
    switch (reference.componentKind) {
        case PropertyComponentKind::Sensor: {
            const ISensor* sensor = sensors_.sensor(reference.componentId);
            if (sensor == nullptr) return PropertyReadResult::UnknownReference;
            return SensorPropertyReader(*sensor, measurements_).read(reference, result);
        }
        case PropertyComponentKind::Actuator: {
            const IOnOffActuator* actuator = actuators_.onOffActuator(reference.componentId);
            if (actuator == nullptr) return PropertyReadResult::UnknownReference;
            return ActuatorPropertyReader(reference.componentId, *actuator, actuators_.levelActuator(reference.componentId)).read(reference, result);
        }
        case PropertyComponentKind::Controller: {
            for (size_t i=0;i<controllers_.runtimeCount();++i) {
                ControllerRuntimeInfo info;
                if (!controllers_.runtimeInfo(i, info) || info.id != reference.componentId) continue;
                if (info.implementation == ControllerImplementation::Selector)
                    return SelectorPropertyReader(info, values_).read(reference, result);
                if (info.implementation == ControllerImplementation::RainDetector)
                    return RainDetectorPropertyReader(info, locale_).read(reference, result);
                break;
            }
            const IThresholdReasonProvider* provider = controllers_.reasonProvider(reference.componentId);
            if (provider == nullptr) return PropertyReadResult::UnknownReference;
            return ControllerPropertyReader(reference.componentId, *provider).read(reference, result);
        }
        case PropertyComponentKind::Value: return values_ == nullptr ? PropertyReadResult::UnknownReference : values_->read(reference, result);
        case PropertyComponentKind::System: return system_ == nullptr ? PropertyReadResult::UnknownReference : system_->read(reference, result);
        default: return PropertyReadResult::UnknownReference;
    }
}

} // namespace EnvNode
