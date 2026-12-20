#pragma once
#include "EnvNode/Locale.h"

#include <Arduino.h>

#include "ActuatorSlotConfiguration.h"
#include "ControllerSlotConfiguration.h"
#include "SensorSlotConfiguration.h"

namespace EnvNode {

bool parseParameterStep(const String& text, NumericParameterOptions& options);
bool isThresholdCompatibleMeasurementType(MeasurementType type);
bool sensorSupportsThresholdMeasurement(
    const SensorSlotConfiguration& slot,
    MeasurementType type);
size_t thresholdMeasurementTypesForSensor(
    const SensorSlotConfiguration& slot,
    MeasurementType* types,
    size_t capacity);
bool isEligibleThresholdSensor(const SensorSlotConfiguration& slot);
bool isEligibleThresholdActuator(const ActuatorSlotConfiguration& slot);
bool isControllerTargetClaimedByOtherEnabledSlot(
    const ControllerSlotConfiguration* slots,
    size_t slotCount,
    ControllerId editedSlotId,
    ActuatorId targetActuatorId);
bool applyThresholdControllerWebFields(
    const String& sourceSensor,
    const String& measurementType,
    const String& targetActuator,
    const String& onThreshold,
    const String& offThreshold,
    const String& thresholdDirection,
    const String& maxMeasurementAge,
    ControllerSlotConfiguration& slot);
bool applyThresholdControllerWebFields(
    const String& sourceSensor,
    const String& measurementType,
    const String& targetActuator,
    const String& onThreshold,
    const String& offThreshold,
    const String& maxMeasurementAge,
    ControllerSlotConfiguration& slot);

bool applyRainDewWebFields(const String& source, const String& onGap,
    const String& offGap, Locale locale, RainDetectorControllerConfiguration& result);

} // namespace EnvNode
