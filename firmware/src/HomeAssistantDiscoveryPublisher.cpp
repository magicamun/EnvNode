#include "HomeAssistantDiscoveryPublisher.h"

#include <Arduino.h>

#include "FirmwareVersion.h"
#include "JsonWriter.h"
#include "MqttTopic.h"
#include "UnitConverter.h"
#include "ValueMqttTopic.h"
#include <algorithm>

namespace EnvNode {
namespace {

static_assert(SupportedMeasurementTypeCount <= 32, "Discovery masks must cover all measurement types");


// Including time or datetime would republish the entire system status every second.
const char* const SystemKeys[] = {
    "date", "version", "build", "git_commit", "git_branch",
    "build_identity", "device_name", "hostname", "ip_address"
};

const MeasurementType DiscoverableMeasurementTypes[] = {
    MeasurementType::Temperature,
    MeasurementType::RelativeHumidity,
    MeasurementType::AtmosphericPressure,
    MeasurementType::SeaLevelPressure,
    MeasurementType::DewPoint,
    MeasurementType::AbsoluteHumidity,
    MeasurementType::SolarAzimuth,
    MeasurementType::SolarElevation,

    MeasurementType::SolarIrradiance,
    MeasurementType::SolarCellTemperature,
    MeasurementType::ElectricCurrent,
    MeasurementType::InputVoltage,
    MeasurementType::HydrostaticPressure,
    MeasurementType::WaterLevel,
    MeasurementType::TankVolume,
    MeasurementType::TankFillPercent,
    MeasurementType::RainDetectorFrequency,
    MeasurementType::RainDetectorLevel,
    MeasurementType::RainDetectorWet,
    MeasurementType::RainGaugeTip,
    MeasurementType::RainfallIncrement,
};

void hashByte(uint32_t& hash, uint8_t value) {
    hash ^= value;
    hash *= 16777619UL;
}

void hashText(uint32_t& hash, const char* value) {
    if (value == nullptr) return;
    while (*value != '\0') hashByte(hash, static_cast<uint8_t>(*value++));
}

bool supports(const SensorRuntimeInfo& info, MeasurementType type) {
    switch (type) {
        case MeasurementType::Temperature: return info.supportsTemperature;
        case MeasurementType::RelativeHumidity: return info.supportsRelativeHumidity;
        case MeasurementType::DewPoint: return info.supportsDewPoint;
        case MeasurementType::AbsoluteHumidity: return info.supportsAbsoluteHumidity;
        case MeasurementType::SolarAzimuth: return info.supportsSolarAzimuth;
        case MeasurementType::SolarElevation: return info.supportsSolarElevation;
        case MeasurementType::SeaLevelPressure: return info.supportsSeaLevelPressure;
        case MeasurementType::AtmosphericPressure: return info.supportsAtmosphericPressure;
        case MeasurementType::SolarIrradiance: return info.supportsSolarIrradiance;
        case MeasurementType::SolarCellTemperature: return info.supportsSolarCellTemperature;
        case MeasurementType::ElectricCurrent: return info.supportsElectricCurrent;
        case MeasurementType::InputVoltage: return info.supportsInputVoltage;
        case MeasurementType::HydrostaticPressure: return info.supportsHydrostaticPressure;
        case MeasurementType::WaterLevel: return info.supportsWaterLevel;
        case MeasurementType::TankVolume: return info.supportsTankVolume;
        case MeasurementType::TankFillPercent: return info.supportsTankFillPercent;
        case MeasurementType::RainDetectorFrequency: return info.supportsRainDetectorFrequency;
        case MeasurementType::RainDetectorLevel: return info.supportsRainDetectorLevel;
        case MeasurementType::RainDetectorWet: return info.supportsRainDetectorWet;
        case MeasurementType::RainGaugeTip: return info.supportsRainGaugeTip;
        case MeasurementType::RainfallIncrement: return info.supportsRainfallIncrement;
        default: return false;
    }
}

const char* entityPlatform(MeasurementType type) {
    if (type == MeasurementType::RainGaugeTip) return "event";
    if (type == MeasurementType::RainDetectorWet) return "binary_sensor";
    return "sensor";
}

const char* deviceClass(MeasurementType type) {
    switch (type) {
        case MeasurementType::InputVoltage: return "voltage";
        case MeasurementType::TankVolume: return "volume";
        case MeasurementType::DewPoint:
        case MeasurementType::Temperature:
        case MeasurementType::SolarCellTemperature: return "temperature";
        case MeasurementType::RelativeHumidity: return "humidity";
        case MeasurementType::SeaLevelPressure:
        case MeasurementType::AtmosphericPressure: return "atmospheric_pressure";
        case MeasurementType::ElectricCurrent: return "current";
        case MeasurementType::SolarIrradiance: return "irradiance";
        case MeasurementType::RainDetectorWet: return "moisture";
        default: return nullptr;
    }
}

bool hasMeasurementStateClass(MeasurementType type) {
    return measurementTypeMetadata(type).semantics == MeasurementSemantics::State
        && measurementTypeMetadata(type).expectedValueKind == ValueKind::FloatingPoint;
}

enum ActuatorDiscoveryPlatform : uint8_t {
    NoActuatorPlatform = 0,
    SwitchActuatorPlatform = 1,
    LightActuatorPlatform = 2,
};

uint8_t actuatorDiscoveryPlatform(ActuatorCapability capabilities) {
    if (hasActuatorCapability(capabilities, ActuatorCapability::Level)) {
        return LightActuatorPlatform;
    }
    if (hasActuatorCapability(capabilities, ActuatorCapability::OnOff)) {
        return SwitchActuatorPlatform;
    }
    return NoActuatorPlatform;
}

const char* actuatorPlatformName(uint8_t platform) {
    switch (platform) {
        case SwitchActuatorPlatform: return "switch";
        case LightActuatorPlatform: return "light";
        default: return nullptr;
    }
}

} // namespace

HomeAssistantDiscoveryPublisher::HomeAssistantDiscoveryPublisher(
    ILogger& logger,
    IConfigurationService& configurationService,
    IMqttService& mqttService,
    SensorManager& sensorManager,
    ActuatorRuntime& actuatorRuntime,
    const IPropertyReader* system)
    : logger_(logger)
    , configurationService_(configurationService)
    , mqttService_(mqttService)
    , sensorManager_(sensorManager)
    , actuatorRuntime_(actuatorRuntime)
    , system_(system) {
}

String HomeAssistantDiscoveryPublisher::stableDeviceId() const {
    char identifier[32];
    const uint64_t mac = ESP.getEfuseMac() & 0x0000FFFFFFFFFFFFULL;
    snprintf(identifier, sizeof(identifier), "weatherstation_%012llx",
        static_cast<unsigned long long>(mac));
    return String(identifier);
}

String HomeAssistantDiscoveryPublisher::discoveryTopic() const {
    return "homeassistant/device/" + stableDeviceId() + "/config";
}

uint32_t HomeAssistantDiscoveryPublisher::discoverySignature(
    uint32_t* sensorComponentMasks,
    uint8_t* actuatorPlatforms,
    ControllerTypes& controllers) const {
    controllers.fill(ControllerImplementation::None);
    for (size_t index = 0; index < MaxSensorCount; ++index) sensorComponentMasks[index] = 0;
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) actuatorPlatforms[index] = 0;
    uint32_t hash = 2166136261UL;
    const Configuration& configuration = configurationService_.getConfiguration();
    hashText(hash, configuration.device.name.c_str());
    hashByte(hash, static_cast<uint8_t>(configuration.presentation.temperature));
    hashByte(hash, static_cast<uint8_t>(configuration.presentation.atmosphericPressure));
    hashByte(hash, static_cast<uint8_t>(configuration.presentation.solarCellTemperature));
    hashByte(hash, static_cast<uint8_t>(configuration.presentation.rainDetectorLevel));

    for (size_t index = 0; index < sensorManager_.sensorCount(); ++index) {
        SensorRuntimeInfo info;
        if (!sensorManager_.runtimeInfo(index, info)
            || !isValidSensorId(info.id)
            || info.id > MaxSensorCount) continue;
        hashByte(hash, static_cast<uint8_t>(info.id & 0xFF));
        hashByte(hash, static_cast<uint8_t>(info.id >> 8));
        hashText(hash, info.name);
        for (MeasurementType type : DiscoverableMeasurementTypes) {
            if (!supports(info, type)) continue;
            const uint8_t bit = static_cast<uint8_t>(type) - 1;
            sensorComponentMasks[info.id - 1] |= static_cast<uint32_t>(1U << bit);
            hashByte(hash, static_cast<uint8_t>(type));
        }
    }
    for (size_t index = 0; index < actuatorRuntime_.runtimeCount(); ++index) {
        ActuatorRuntimeInfo info;
        if (!actuatorRuntime_.runtimeInfo(index, info)
            || !isValidActuatorId(info.id)
            || info.id > MaxActuatorSlotCount) continue;
        const uint8_t platform = actuatorDiscoveryPlatform(info.capabilities);
        if (platform == NoActuatorPlatform) continue;
        actuatorPlatforms[info.id - 1] = platform;
        hashByte(hash, static_cast<uint8_t>(info.id & 0xFF));
        hashByte(hash, static_cast<uint8_t>(info.id >> 8));
        hashText(hash, info.name);
        hashByte(hash, platform);
    }
    for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
        const auto& slot = configuration.controllerSlots[index];
        if (!slot.enabled) continue;
        controllers[index] = slot.implementation;
        hashByte(hash, static_cast<uint8_t>(slot.implementation));
        hashByte(hash, static_cast<uint8_t>(index + 1));
        hashText(hash, slot.name.c_str());
        if (slot.implementation == ControllerImplementation::Threshold) {
            const auto& t = slot.implementationConfiguration.threshold;
            hashByte(hash, static_cast<uint8_t>(t.source.measurementType));
            for (float step : {t.onThresholdOptions.step, t.offThresholdOptions.step}) {
                const auto* bytes = reinterpret_cast<const unsigned char*>(&step);
                for (size_t i = 0; i < sizeof(step); ++i) hashByte(hash, bytes[i]);
            }
        }
    }
    for (const auto& value : configuration.values) {
        const auto& definition = value.definition;
        hashByte(hash, static_cast<uint8_t>(definition.id));
        hashByte(hash, static_cast<uint8_t>(definition.id >> 8));
        hashText(hash, definition.name.c_str());
        hashByte(hash, static_cast<uint8_t>(definition.options.size()));
        for (const auto& option : definition.options) {
            hashText(hash, option.code.c_str());
            hashText(hash, option.label.c_str());
        }
    }
    return hash;
}

String HomeAssistantDiscoveryPublisher::buildPayload(
    const uint32_t* sensorComponentMasks,
    const uint32_t* sensorRemovalMasks,
    const uint8_t* actuatorPlatforms,
    const uint8_t* actuatorRemovalPlatforms,
    const ControllerTypes& controllers,
    const ControllerTypes& removedControllers,
    const std::vector<ValueId>& removedValues,
    size_t& entityCount) const {
    const Configuration& configuration = configurationService_.getConfiguration();
    const String deviceId = stableDeviceId();
    const String stateRoot = mqttDeviceTopicRoot(configuration.device.name);
    String payload;
    payload.reserve(12288);
    payload = "{\"dev\":{\"ids\":[";
    appendJsonString(payload, deviceId.c_str());
    payload += "],\"name\":";
    appendJsonString(payload, configuration.device.name.c_str());
    payload += ",\"mf\":\"EnvNode Project\",\"mdl\":\"EnvNode\",\"sw\":";
    appendJsonString(payload, FirmwareVersion);
    payload += ",\"sn\":";
    appendJsonString(payload, deviceId.c_str());
    payload += "},\"o\":{\"name\":\"EnvNode\",\"sw\":";
    appendJsonString(payload, FirmwareVersion);
    payload += "},\"cmps\":{";

    bool firstComponent = true;
    entityCount = 0;
    if (system_) {
        for (auto key : SystemKeys) {
            PropertyDescription description;
            if (!system_->describe({PropertyComponentKind::System, 1, key}, description)) continue;
            if (!firstComponent) payload += ',';
            firstComponent = false;
            const String uid = deviceId + "_system_" + key;
            appendJsonString(payload, uid.c_str());
            payload += ":{\"p\":\"sensor\",\"entity_category\":\"diagnostic\",\"unique_id\":";
            appendJsonString(payload, uid.c_str());
            payload += ",\"name\":";
            appendJsonString(payload, description.displayName);
            payload += ",\"state_topic\":";
            appendJsonString(payload, (stateRoot + "/system/1/status").c_str());
            payload += ",\"value_template\":\"{{ value_json.";
            payload += key;
            payload += " }}\"}";
            ++entityCount;
        }
    }
    for (size_t slotIndex = 0; slotIndex < MaxSensorCount; ++slotIndex) {
        SensorRuntimeInfo runtime;
        bool hasRuntime = false;
        for (size_t runtimeIndex = 0; runtimeIndex < sensorManager_.sensorCount(); ++runtimeIndex) {
            SensorRuntimeInfo candidate;
            if (sensorManager_.runtimeInfo(runtimeIndex, candidate)
                && candidate.id == slotIndex + 1) {
                runtime = candidate;
                hasRuntime = true;
                break;
            }
        }
        for (MeasurementType type : DiscoverableMeasurementTypes) {
            const uint8_t bit = static_cast<uint8_t>(type) - 1;
            const uint32_t bitMask = static_cast<uint32_t>(1U << bit);
            const bool current = (sensorComponentMasks[slotIndex] & bitMask) != 0;
            const bool remove = sensorRemovalMasks != nullptr
                && (sensorRemovalMasks[slotIndex] & bitMask) != 0;
            if (!current && !remove) continue;
            const char* typeTopic = mqttMeasurementTypeTopic(type);
            if (typeTopic == nullptr) continue;
            const String uniqueId = deviceId + "_sensor_" + String(slotIndex + 1) + "_" + typeTopic;
            if (!firstComponent) payload += ',';
            firstComponent = false;
            appendJsonString(payload, uniqueId.c_str());
            payload += ":{\"p\":";
            appendJsonString(payload, entityPlatform(type));
            if (!current) {
                payload += '}';
                continue;
            }
            ++entityCount;
            payload += ",\"en\":true,\"unique_id\":";
            appendJsonString(payload, uniqueId.c_str());
            payload += ",\"name\":";
            const String entityName = String(hasRuntime ? runtime.name : "Sensor") + " "
                + measurementTypeMetadata(type).displayName;
            appendJsonString(payload, entityName.c_str());
            payload += ",\"state_topic\":";
            const String stateTopic = stateRoot + "/sensor/" + String(slotIndex + 1) + "/" + typeTopic;
            appendJsonString(payload, stateTopic.c_str());

            if (type == MeasurementType::RainGaugeTip) {
                payload += ",\"event_types\":[\"tip\"],\"value_template\":\"{\\\"event_type\\\":\\\"tip\\\"}\"";
            } else if (type == MeasurementType::RainDetectorWet) {
                payload += ",\"value_template\":\"{{ 'ON' if value_json.value else 'OFF' }}\"";
            } else if (isDerivedMeasurementType(type)) {
                payload += ",\"value_template\":\"{{ value_json.value if value_json.valid else none }}\"";
            } else {
                payload += ",\"value_template\":\"{{ value_json.value }}\"";
            }
            const char* mappedDeviceClass = deviceClass(type);
            if (mappedDeviceClass != nullptr) {
                payload += ",\"device_class\":";
                appendJsonString(payload, mappedDeviceClass);
            }
            if (hasMeasurementStateClass(type)) payload += ",\"state_class\":\"measurement\"";
            if (type != MeasurementType::RainDetectorWet && type != MeasurementType::RainGaugeTip) {
                PresentationUnit unit = configuration.presentationUnitFor(type);
                if (!supportsPresentationUnit(type, unit)) unit = measurementTypeMetadata(type).defaultPresentationUnit;
                const char* symbol = UnitConverter::symbol(unit);
                if (symbol != nullptr) {
                    payload += ",\"unit_of_measurement\":";
                    appendJsonString(payload, symbol);
                }
            }
            payload += '}';
        }
    }
    for (size_t slotIndex = 0; slotIndex < MaxActuatorSlotCount; ++slotIndex) {
        const uint8_t platform = actuatorPlatforms[slotIndex];
        const uint8_t removalPlatform = actuatorRemovalPlatforms == nullptr
            ? NoActuatorPlatform : actuatorRemovalPlatforms[slotIndex];
        const uint8_t emittedPlatform = removalPlatform != NoActuatorPlatform
            ? removalPlatform : platform;
        const char* platformName = actuatorPlatformName(emittedPlatform);
        if (platformName == nullptr) continue;

        ActuatorRuntimeInfo runtime;
        bool hasRuntime = false;
        for (size_t runtimeIndex = 0;
             runtimeIndex < actuatorRuntime_.runtimeCount();
             ++runtimeIndex) {
            ActuatorRuntimeInfo candidate;
            if (actuatorRuntime_.runtimeInfo(runtimeIndex, candidate)
                && candidate.id == slotIndex + 1) {
                runtime = candidate;
                hasRuntime = true;
                break;
            }
        }

        const String uniqueId = deviceId + "_actuator_" + String(slotIndex + 1);
        if (!firstComponent) payload += ',';
        firstComponent = false;
        appendJsonString(payload, uniqueId.c_str());
        payload += ":{\"p\":";
        appendJsonString(payload, platformName);
        if (platform == NoActuatorPlatform || removalPlatform != NoActuatorPlatform) {
            payload += '}';
            continue;
        }

        ++entityCount;
        const ActuatorId id = static_cast<ActuatorId>(slotIndex + 1);
        payload += ",\"en\":true,\"unique_id\":";
        appendJsonString(payload, uniqueId.c_str());
        payload += ",\"name\":";
        appendJsonString(payload, hasRuntime ? runtime.name : "Actuator");
        payload += ",\"command_topic\":";
        const String commandTopic = mqttActuatorCommandTopic(configuration.device.name, id);
        appendJsonString(payload, commandTopic.c_str());
        payload += ",\"state_topic\":";
        const String statusTopic = mqttActuatorStatusTopic(configuration.device.name, id);
        appendJsonString(payload, statusTopic.c_str());
        payload += ",\"payload_on\":\"ON\",\"payload_off\":\"OFF\"";
        if (platform == LightActuatorPlatform) {
            payload += ",\"on_command_type\":\"first\"";
            payload += ",\"brightness_command_topic\":";
            const String levelCommandTopic = mqttActuatorLevelCommandTopic(
                configuration.device.name, id);
            appendJsonString(payload, levelCommandTopic.c_str());
            payload += ",\"brightness_state_topic\":";
            const String levelStatusTopic = mqttActuatorLevelStatusTopic(
                configuration.device.name, id);
            appendJsonString(payload, levelStatusTopic.c_str());
            payload += ",\"brightness_scale\":100";
        }
        payload += '}';
    }
    for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
        const auto id = static_cast<ControllerId>(index + 1);
        const auto& slot = configuration.controllerSlots[index];
        for (bool removing : {false, true}) {
            const auto kind = removing ? removedControllers[index] : controllers[index];
            if (kind == ControllerImplementation::None) continue;
            const String prefix = deviceId + "_controller_" + String(index + 1) + "_";
            auto component = [&](const char* key, const char* platform, const char* label) {
                if (!firstComponent) payload += ',';
                firstComponent = false;
                const String uid = prefix + key;
                appendJsonString(payload, uid.c_str());
                payload += ":{\"p\":";
                appendJsonString(payload, platform);
                if (removing) {
                    payload += '}';
                    return false;
                }
                ++entityCount;
                payload += ",\"unique_id\":";
                appendJsonString(payload, uid.c_str());
                payload += ",\"name\":";
                appendJsonString(payload, (slot.name + " " + label).c_str());
                return true;
            };
            size_t count = 0;
            const auto* params = controllerParameterDescriptors(kind, count);
            for (size_t i = 0; i < count; ++i) {
                const auto& d = params[i];
                const bool select = d.parameter == ControllerParameter::ThresholdDirection;
                if (!d.writable || !component(d.stableName, select ? "select" : "number", d.displayName)) continue;
                payload += ",\"command_topic\":";
                appendJsonString(payload, mqttControllerParameterCommandTopic(configuration.device.name, id, d.parameter).c_str());
                payload += ",\"state_topic\":";
                appendJsonString(payload, mqttControllerParameterTopic(configuration.device.name, id, d.parameter).c_str());
                payload += ",\"retain\":false";
                if (select) {
                    payload += ",\"options\":[\"on_above\",\"on_below\"]}";
                    continue;
                }
                payload += ",\"mode\":\"box\",\"min\":";
                const char* symbol = nullptr;
                if (d.unit == ControllerParameterUnit::SourceMeasurementCanonical) {
                    const auto& metadata = measurementTypeMetadata(slot.implementationConfiguration.threshold.source.measurementType);
                    payload += metadata.canonicalUnit == PresentationUnit::Litre ? "0" : "-1000000000";
                    payload += ",\"max\":1000000000,\"step\":";
                    const float step = configuredParameterStep(slot, d.parameter);
                    if (step > 0) {
                        payload += parameterNumber(step);
                    } else {
                        float automatic = 1.0F;
                        for (uint8_t n = 0; n < metadata.recommendedDisplayPrecision; ++n) automatic /= 10.0F;
                        payload += String(automatic, static_cast<unsigned int>(metadata.recommendedDisplayPrecision));
                    }
                    symbol = UnitConverter::symbol(metadata.canonicalUnit);
                } else {
                    payload += String(d.minimum) + ",\"max\":" + String(d.maximum) + ",\"step\":1";
                    // MQTT integer parameters accept digits only, including for HA float input.
                    payload += ",\"command_template\":\"{{ value | int }}\"";
                    switch (d.unit) {
                        case ControllerParameterUnit::Milliseconds: symbol = "ms"; break;
                        case ControllerParameterUnit::Seconds: symbol = "s"; break;
                        case ControllerParameterUnit::Hertz: symbol = "Hz"; break;
                        case ControllerParameterUnit::Permille: symbol = "‰"; break;
                        default: break;
                    }
                }
                if (symbol) {
                    payload += ",\"unit_of_measurement\":";
                    appendJsonString(payload, symbol);
                }
                payload += '}';
            }
            auto status = [&](const char* key, const char* label, const char* attributes = "") {
                if (!component(key, "sensor", label)) return;
                payload += ",\"state_topic\":";
                appendJsonString(payload, mqttControllerStatusTopic(configuration.device.name, id).c_str());
                payload += ",\"value_template\":\"{{ value_json.";
                payload += key;
                if (kind == ControllerImplementation::Threshold && !strcmp(key, "decision"))
                    payload += " if value_json.running and value_json.source_available else 'unknown'";
                payload += " }}\"";
                payload += attributes;
                payload += '}';
            };
            if (kind == ControllerImplementation::Threshold || kind == ControllerImplementation::Selector) {
                // Both kinds share the same decision entity when a slot changes type.
                if (!removing || (controllers[index] != ControllerImplementation::Threshold
                        && controllers[index] != ControllerImplementation::Selector)) status("decision", "Decision");
                if (kind == ControllerImplementation::Threshold) status("reason", "Reason");
            } else if (kind == ControllerImplementation::RainDetector) {
                for (auto key : {"rain", "valid", "heating", "dry", "wetting_count", "running", "target_available"})
                    status(key, key);
                status("heater_percent", "Heater", ",\"unit_of_measurement\":\"%\"");
                for (auto key : {"rain_start", "rain_end", "rain_end_detected"})
                    status(key, key, ",\"device_class\":\"timestamp\"");
            } else if (kind == ControllerImplementation::Blink) {
                status("phase", "Phase");
            }
        }
    }
    for (const auto& value : configuration.values) {
        const auto& definition = value.definition;
        if (!firstComponent) payload += ',';
        firstComponent = false;
        const String uniqueId = deviceId + "_value_" + String(definition.id);
        appendJsonString(payload, uniqueId.c_str());
        payload += ":{\"p\":\"select\",\"unique_id\":";
        appendJsonString(payload, uniqueId.c_str());
        payload += ",\"name\":";
        appendJsonString(payload, definition.name.c_str());
        payload += ",\"command_topic\":";
        appendJsonString(payload, mqttValueCommandTopic(configuration.device.name, definition.id).c_str());
        payload += ",\"state_topic\":";
        appendJsonString(payload, mqttValueStatusTopic(configuration.device.name, definition.id).c_str());
        payload += ",\"retain\":false,\"options\":[";

        bool uniqueLabels = true;
        for (size_t j = 0; j < definition.options.size(); ++j) {
            for (size_t k = 0; k < j; ++k) {
                if (definition.options[j].label == definition.options[k].label) uniqueLabels = false;
            }
        }

        String commandTemplate("{{ {"), stateTemplate("{{ {");
        for (size_t j = 0; j < definition.options.size(); ++j) {
            const auto& option = definition.options[j];
            const String& label = uniqueLabels ? option.label : option.code;
            if (j != 0) {
                payload += ',';
                commandTemplate += ',';
                stateTemplate += ',';
            }
            appendJsonString(payload, label.c_str());
            if (uniqueLabels) {
                appendJsonString(commandTemplate, label.c_str());
                commandTemplate += ':';
                appendJsonString(commandTemplate, option.code.c_str());
                appendJsonString(stateTemplate, option.code.c_str());
                stateTemplate += ':';
                appendJsonString(stateTemplate, label.c_str());
            }
        }
        payload += ']';
        if (uniqueLabels) {
            commandTemplate += "}.get(value, '') }}";
            stateTemplate += "}.get(value, 'None') }}";
            payload += ",\"command_template\":";
            appendJsonString(payload, commandTemplate.c_str());
            payload += ",\"value_template\":";
            appendJsonString(payload, stateTemplate.c_str());
        }
        payload += '}';
        ++entityCount;
    }
    for (const auto id : removedValues) {
        if (!firstComponent) payload += ',';
        firstComponent = false;
        const String uniqueId = deviceId + "_value_" + String(id);
        appendJsonString(payload, uniqueId.c_str());
        payload += ":{\"p\":\"select\"}";
    }
    payload += "}}";
    return payload;
}

bool HomeAssistantDiscoveryPublisher::publishPayload(const String& payload) {
    return mqttService_.publish(discoveryTopic().c_str(), payload.c_str(), true);
}

bool HomeAssistantDiscoveryPublisher::publishDiscovery(
    const uint32_t* sensorComponentMasks,
    const uint8_t* actuatorPlatforms,
    const ControllerTypes& controllers,
    bool logPublication) {
    uint32_t sensorRemovals[MaxSensorCount];
    uint8_t actuatorRemovals[MaxActuatorSlotCount];
    ControllerTypes removedControllers{};
    const auto& values = configurationService_.getConfiguration().values;
    std::vector<ValueId> removedValues;
    for (const auto id : publishedValues_) {
        const auto current = std::find_if(values.begin(), values.end(),
            [id](const StoredEnumValue& value) { return value.definition.id == id; });
        if (current == values.end()) removedValues.push_back(id);
    }
    bool hasRemovals = !removedValues.empty();
    for (size_t i = 0; i < MaxControllerSlotCount; ++i) {
        if (publishedControllers_[i] != ControllerImplementation::None && publishedControllers_[i] != controllers[i]) {
            removedControllers[i] = publishedControllers_[i];
            hasRemovals = true;
        }
    }
    for (size_t index = 0; index < MaxSensorCount; ++index) {
        sensorRemovals[index] = publishedComponentMasks_[index] & ~sensorComponentMasks[index];
        hasRemovals = hasRemovals || sensorRemovals[index] != 0;
    }
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        actuatorRemovals[index] = publishedActuatorPlatforms_[index] != NoActuatorPlatform
                && publishedActuatorPlatforms_[index] != actuatorPlatforms[index]
            ? publishedActuatorPlatforms_[index] : NoActuatorPlatform;
        hasRemovals = hasRemovals || actuatorRemovals[index] != NoActuatorPlatform;
    }
    if (hasRemovals) {
        size_t updateEntityCount = 0;
        const String removalPayload = buildPayload(
            sensorComponentMasks,
            sensorRemovals,
            actuatorPlatforms,
            actuatorRemovals,
            controllers, removedControllers, removedValues, updateEntityCount);
        if (!publishPayload(removalPayload)) return false;
    }
    size_t entityCount = 0;
    const String payload = buildPayload(
        sensorComponentMasks, nullptr, actuatorPlatforms, nullptr, controllers, {}, {}, entityCount);
    if (!publishPayload(payload)) return false;
    for (size_t index = 0; index < MaxSensorCount; ++index) {
        publishedComponentMasks_[index] = sensorComponentMasks[index];
    }
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        publishedActuatorPlatforms_[index] = actuatorPlatforms[index];
    }
    publishedControllers_ = controllers;
    publishedValues_.clear();
    for (const auto& value : values) publishedValues_.push_back(value.definition.id);
    lastPayloadSize_ = payload.length();
    lastEntityCount_ = entityCount;
    if (logPublication) {
        logger_.infof("Home Assistant discovery published: %u entities",
            static_cast<unsigned int>(entityCount));
    }
    return true;
}

DiscoveryRepublishResult HomeAssistantDiscoveryPublisher::republish() {
    if (!mqttService_.connected()) return DiscoveryRepublishResult::MqttUnavailable;

    uint32_t sensorComponentMasks[MaxSensorCount];
    uint8_t actuatorPlatforms[MaxActuatorSlotCount];
    ControllerTypes controllers{};
    const uint32_t signature = discoverySignature(sensorComponentMasks, actuatorPlatforms, controllers);
    if (!clearedAfterBoot_) {
        if (!publishPayload(String())) return DiscoveryRepublishResult::PublishFailed;
        clearedAfterBoot_ = true;
    }
    if (!publishDiscovery(sensorComponentMasks, actuatorPlatforms, controllers, false)) {
        return DiscoveryRepublishResult::PublishFailed;
    }
    publishedSignature_ = signature;
    wasConnected_ = true;
    logger_.infof("Home Assistant Discovery manually republished: %u entities",
        static_cast<unsigned int>(lastEntityCount_));
    return DiscoveryRepublishResult::Published;
}

void HomeAssistantDiscoveryPublisher::publishSystemStatus(bool force) {
    if (!system_) return;
    const uint32_t now = millis();
    if (!force && now - lastSystemMs_ < 1000) return;
    lastSystemMs_ = now;
    String json = "{";
    for (auto key : SystemKeys) {
        PropertySnapshot snapshot;
        const char* text = nullptr;
        if (json.length() > 1) json += ',';
        appendJsonString(json, key);
        json += ':';
        if (system_->read({PropertyComponentKind::System, 1, key}, snapshot) == PropertyReadResult::Available
                && snapshot.valid && snapshot.value.tryGetText(text)) appendJsonString(json, text);
        else json += "null";
    }
    json += '}';
    if (!force && json == lastSystemPayload_) return;
    const auto topic = mqttDeviceTopicRoot(configurationService_.getConfiguration().device.name) + "/system/1/status";
    if (mqttService_.publish(topic.c_str(), json.c_str(), false)) lastSystemPayload_ = json;
}

void HomeAssistantDiscoveryPublisher::loop() {
    const bool connected = mqttService_.connected();
    if (!connected) {
        wasConnected_ = false;
        return;
    }
    const bool connectionEstablished = !wasConnected_;
    publishSystemStatus(connectionEstablished);
    wasConnected_ = true;
    uint32_t sensorComponentMasks[MaxSensorCount];
    uint8_t actuatorPlatforms[MaxActuatorSlotCount];
    ControllerTypes controllers{};
    const uint32_t signature = discoverySignature(sensorComponentMasks, actuatorPlatforms, controllers);
    if (!connectionEstablished && signature == publishedSignature_) return;
    const uint32_t nowMs = millis();
    if (!connectionEstablished
        && static_cast<uint32_t>(nowMs - lastAttemptMs_) < RetryIntervalMs) return;
    lastAttemptMs_ = nowMs;

    if (!clearedAfterBoot_) {
        if (!publishPayload(String())) {
            if (!publicationFailureReported_) {
                logger_.warn("Discovery publication failed; retry pending");
                publicationFailureReported_ = true;
            }
            return;
        }
        clearedAfterBoot_ = true;
    }
    if (!publishDiscovery(sensorComponentMasks, actuatorPlatforms, controllers)) {
        if (!publicationFailureReported_) {
            logger_.warn("Discovery publication failed; retry pending");
            publicationFailureReported_ = true;
        }
        return;
    }
    if (publicationFailureReported_) {
        logger_.info("Discovery publication recovered");
        publicationFailureReported_ = false;
    }
    if (publishedSignature_ != 0 && signature != publishedSignature_) {
        logger_.info("Discovery updated after runtime composition change");
    }
    publishedSignature_ = signature;
}

size_t HomeAssistantDiscoveryPublisher::lastPayloadSize() const {
    return lastPayloadSize_;
}

size_t HomeAssistantDiscoveryPublisher::lastEntityCount() const {
    return lastEntityCount_;
}

} // namespace EnvNode
