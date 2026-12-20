#pragma once

#include <Arduino.h>
#include <cstddef>
#include <cstdint>

#include "ControllerImplementationRegistry.h"

namespace EnvNode {

enum class ControllerParameter : uint8_t {
    OnDurationMs,
    OffDurationMs,
    OnThreshold,
    OffThreshold,
    ThresholdDirection,
    MaxMeasurementAgeMs,
    RainEdgeMs,
    RainDropHz,
    RainDropPermille,
    RainEndSeconds,
    RainDryHz,
    RainHysteresisHz,
    RainDrySeconds,
    Count,
};

enum class ControllerParameterValueType : uint8_t {
    UnsignedInteger,
    FloatingPoint,
    String,
};

enum class ControllerParameterUnit : uint8_t {
    Milliseconds,
    SourceMeasurementCanonical,
    Hertz, Seconds, Permille,
    None,
};

struct ControllerParameterDescriptor {
    ControllerParameter parameter;
    const char* stableName;
    const char* displayName;
    ControllerParameterValueType valueType;
    ControllerParameterUnit unit;
    bool writable;
    bool hasMinimum;
    uint32_t minimum;
    bool hasMaximum;
    uint32_t maximum;
};

struct ControllerSlotConfiguration;
float configuredParameterStep(const ControllerSlotConfiguration& slot, ControllerParameter parameter);
String parameterNumber(float value, float step = 0.0F);

const char* controllerParameterValueTypeStableName(
    ControllerParameterValueType valueType);
const ControllerParameterDescriptor* controllerParameterDescriptor(
    ControllerParameter parameter);
const ControllerParameterDescriptor* controllerParameterDescriptors(
    ControllerImplementation implementation,
    size_t& count);

} // namespace EnvNode
