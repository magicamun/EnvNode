#include "Logger.h"
#include "ControllerTargetIdentity.h"
#include "ConfigurationService.h"
#include "ConfigurationBackup.h"
#include <memory>
#include <Arduino.h>
#include <Preferences.h>
#include "BaseConfigurationValidation.h"
#include "SensorImplementationRegistry.h"
#include "ActuatorImplementationRegistry.h"
#include "Dac7571Protocol.h"
#include "ControllerImplementationRegistry.h"
#include "HardwareResources.h"
#include "BoardProfile.h"
#include <cmath>
#include <cstring>

namespace EnvNode {

namespace {
constexpr const char* KeyMqttServer = "mqttServer";
constexpr const char* KeyMqttPort = "mqttPort";
constexpr const char* KeyMqttUsername = "mqttUsername";
constexpr const char* KeyMqttPassword = "mqttPassword";
constexpr const char* KeyTemperatureUnit = "unitTemp";
constexpr const char* KeyPressureUnit = "unitPressure";
constexpr const char* KeySolarCellTemperatureUnit = "unitSolarTemp";
constexpr const char* KeyRainFrequencyUnit = "unitRainFreq";
constexpr const char* KeyRainDetectorLevelUnit = "unitRainLevel";
constexpr BaseSettingsDefaults EnvNodeBaseDefaults = {
    "WeatherStation", "WeatherStation", "CET-1CEST,M3.5.0/2,M10.5.0/3",
    "pool.ntp.org", "time.cloudflare.com", Locale::GermanGermany,
};
constexpr uint16_t DefaultMqttPort = 1883;
constexpr size_t MaxMqttServerLength = 64;
constexpr size_t MaxMqttUsernameLength = 32;
constexpr size_t MaxMqttPasswordLength = 64;

String sensorKey(SensorId slotId, const char* field) {
    return "s" + String(slotId) + "_" + field;
}

String actuatorKey(ActuatorId slotId, const char* field) {
    return "a" + String(slotId) + "_" + field;
}

String controllerKey(ControllerId slotId, const char* field) {
    return "c" + String(slotId) + "_" + field;
}

String bytesHex(const uint8_t* value, size_t length) {
    static const char Hex[] = "0123456789abcdef";
    String result;
    result.reserve(length * 2);
    for (size_t index = 0; index < length; ++index) {
        result += Hex[value[index] >> 4];
        result += Hex[value[index] & 0x0f];
    }
    return result;
}

bool parseHex(const String& text, uint8_t* value, size_t length) {
    if (text.length() != length * 2) return false;
    for (size_t index = 0; index < length; ++index) {
        const char high = text[index * 2];
        const char low = text[index * 2 + 1];
        const auto digit = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        const int h = digit(high);
        const int l = digit(low);
        if (h < 0 || l < 0) return false;
        value[index] = static_cast<uint8_t>((h << 4) | l);
    }
    return true;
}

void loadModuleTarget(
    Preferences& preferences, ControllerId id, const char* prefix,
    ModuleActuatorReference& target) {
    target = ModuleActuatorReference{};
    const String kindKey = controllerKey(id, (String(prefix) + "kind").c_str());
    if (preferences.getUInt(kindKey.c_str(), 0) != 1) return;
    const String uuid = preferences.getString(
        controllerKey(id, (String(prefix) + "uuid").c_str()).c_str(), "");
    const String deviceHash = preferences.getString(
        controllerKey(id, (String(prefix) + "dev").c_str()).c_str(), "");
    if (!parseHex(uuid, target.moduleInstanceFingerprint,
            sizeof(target.moduleInstanceFingerprint))
        || !parseHex(deviceHash, target.deviceIdHash,
            sizeof(target.deviceIdHash))) return;
}
}


void ConfigurationService::initializeDefaults() {
    configuration_.networkLogging = NetworkLoggingConfiguration{};
    configuration_.values.clear();
    configuration_.display = DisplayConfiguration{};
    configuration_.geoPosition = GeoPosition{};
    configuration_.pressureReduction = PressureReductionConfiguration{};
    baseSettings().initializeDefaults();
    configuration_.mqtt.server = String();
    configuration_.mqtt.port = DefaultMqttPort;
    configuration_.mqtt.username = String();
    configuration_.mqtt.password = String();
    configuration_.presentation.temperature =
        measurementTypeMetadata(MeasurementType::Temperature).defaultPresentationUnit;
    configuration_.presentation.atmosphericPressure =
        measurementTypeMetadata(MeasurementType::AtmosphericPressure).defaultPresentationUnit;
    configuration_.presentation.solarCellTemperature =
        measurementTypeMetadata(MeasurementType::SolarCellTemperature).defaultPresentationUnit;
    configuration_.presentation.rainDetectorLevel =
        measurementTypeMetadata(MeasurementType::RainDetectorLevel).defaultPresentationUnit;
    configuration_.presentation.rainDetectorFrequency = PresentationUnit::Hertz;
    initializeSensorDefaults();
    initializeActuatorDefaults();
    initializeControllerDefaults();
}

void ConfigurationService::initializeSensorDefaults() {
    for (size_t index = 0; index < MaxSensorSlotCount; ++index) {
        SensorSlotConfiguration& slot = configuration_.sensorSlots[index];
        slot.slotId = static_cast<SensorId>(index + 1);
        slot.enabled = false;
        slot.name = "Slot " + String(index + 1);
        slot.implementation = SensorImplementation::None;
        slot.schedule = SensorSchedule::eventOnly(false);
        slot.hardware = HardwareResourceAssignment::none();
        slot.implementationConfiguration.am2302 = AM2302Configuration();
        slot.implementationConfiguration.bme280 = BME280Configuration();
        slot.implementationConfiguration.sht4x = SHT4xConfiguration();
        slot.implementationConfiguration.shtc3 = SHTC3Configuration();
        slot.implementationConfiguration.rainGauge = RainGaugeConfiguration();
    }

    SensorSlotConfiguration& temperature = configuration_.sensorSlots[0];
    temperature.enabled = true;
    temperature.name = "Simulated Temperature";
    temperature.implementation = SensorImplementation::SimulatedTemperature;
    temperature.schedule = SensorSchedule::periodic(5000);

    SensorSlotConfiguration& humidity = configuration_.sensorSlots[1];
    humidity.enabled = true;
    humidity.name = "Simulated Humidity";
    humidity.implementation = SensorImplementation::SimulatedHumidity;
    humidity.schedule = SensorSchedule::periodic(5000);

    SensorSlotConfiguration& pressure = configuration_.sensorSlots[2];
    pressure.enabled = true;
    pressure.name = "Simulated Barometer";
    pressure.implementation = SensorImplementation::SimulatedPressure;
    pressure.schedule = SensorSchedule::periodic(10000);

    SensorSlotConfiguration& am2302 = configuration_.sensorSlots[3];
    am2302.enabled = true;
    am2302.name = "Outside";
    am2302.implementation = SensorImplementation::AM2302;
    am2302.schedule = SensorSchedule::periodic(5000);
    am2302.hardware = HardwareResourceAssignment::gpioResource(GpioResource(4));
    am2302.implementationConfiguration.am2302 = AM2302Configuration(GpioResource(4));
}

void ConfigurationService::initializeActuatorDefaults() {
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        ActuatorSlotConfiguration& slot = configuration_.actuatorSlots[index];
        slot.slotId = static_cast<ActuatorId>(index + 1);
        slot.enabled = false;
        slot.name = "Actuator Slot " + String(index + 1);
        slot.implementation = ActuatorImplementation::None;
        slot.hardware = HardwareResourceAssignment::none();
        slot.moduleTarget = ModuleActuatorReference{};
    }
}

void ConfigurationService::initializeControllerDefaults() {
    for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
        ControllerSlotConfiguration& slot = configuration_.controllerSlots[index];
        slot.slotId = static_cast<ControllerId>(index + 1);
        slot.enabled = false;
        slot.name = "Controller Slot " + String(index + 1);
        slot.implementation = ControllerImplementation::None;
        slot.implementationConfiguration.blink = BlinkControllerConfiguration{};
        slot.implementationConfiguration.threshold = ThresholdControllerConfiguration{};
        slot.implementationConfiguration.selector = SelectorControllerConfiguration{};
        slot.moduleTarget = ModuleActuatorReference{};
    }
}

void ConfigurationService::loadFromPreferences() {
    ensurePreferencesStarted();

    if (storage_.preferences().isKey("pressureReduce")) {
        PressureReductionConfiguration reduction;
        if (decodePressureReduction(storage_.preferences().getString("pressureReduce"), reduction))
            configuration_.pressureReduction = reduction;
        else configuration_.pressureReduction = PressureReductionConfiguration{};
    }
    if (storage_.preferences().isKey("geoPosition")) {
        GeoPosition position;
        if (decodeGeoPosition(storage_.preferences().getString("geoPosition"), position))
            configuration_.geoPosition = position;
        else configuration_.geoPosition = GeoPosition{};
    }
    const uint32_t legacySd=storage_.preferences().getUInt("sdStorage",0);
    // Legacy selections migrate without enabling a destination implicitly.
    if (storage_.preferences().isKey("udpLog")) {
        NetworkLoggingConfiguration candidate;
        if (decodeNetworkLogging(storage_.preferences().getString("udpLog"),candidate)) configuration_.networkLogging=candidate;
        else configuration_.networkLogging=NetworkLoggingConfiguration{};
    } else if (!storage_.preferences().isKey("cfg_snapshot")) {
        configuration_.networkLogging.systemLog=(legacySd<=15 && (legacySd&4)!=0);
        configuration_.networkLogging.systemDiagnostics=(legacySd<=15 && (legacySd&8)!=0);
    }
    baseSettings().loadIdentityAndNetworkOverrides();
    if (storage_.preferences().isKey(KeyMqttServer)) {
        configuration_.mqtt.server = storage_.preferences().getString(KeyMqttServer, configuration_.mqtt.server);
    }
    if (storage_.preferences().isKey(KeyMqttPort)) {
        configuration_.mqtt.port = static_cast<uint16_t>(storage_.preferences().getUInt(KeyMqttPort, configuration_.mqtt.port));
    }
    if (storage_.preferences().isKey(KeyMqttUsername)) {
        configuration_.mqtt.username = storage_.preferences().getString(KeyMqttUsername, configuration_.mqtt.username);
    }
    if (storage_.preferences().isKey(KeyMqttPassword)) {
        configuration_.mqtt.password = storage_.preferences().getString(KeyMqttPassword, configuration_.mqtt.password);
    }
    baseSettings().loadTimeAndLocaleOverrides();
    configuration_.presentation.temperature =
        loadPresentationUnit(KeyTemperatureUnit, MeasurementType::Temperature);
    configuration_.presentation.atmosphericPressure =
        loadPresentationUnit(KeyPressureUnit, MeasurementType::AtmosphericPressure);
    configuration_.presentation.solarCellTemperature =
        loadPresentationUnit(KeySolarCellTemperatureUnit, MeasurementType::SolarCellTemperature);
    configuration_.presentation.rainDetectorLevel =
        loadPresentationUnit(KeyRainDetectorLevelUnit, MeasurementType::RainDetectorLevel);
    configuration_.presentation.rainDetectorFrequency =
        loadPresentationUnit(KeyRainFrequencyUnit, MeasurementType::RainDetectorFrequency);
    // Read both hardware domains before checking occupancy. Otherwise an edited Sensor
    // can collide with an Actuator's old snapshot assignment that is about to be replaced.
    std::unique_ptr<Configuration> baseline(new (std::nothrow) Configuration(configuration_));
    if (baseline) {
        configuration_.display.hardware.enabled = false;
        configuration_.display.secondHardware.enabled = false;
        loadSensorSlots(false);
        loadActuatorSlots(false);
        if (!validateHardwareOccupancy(configuration_.sensorSlots, configuration_.actuatorSlots)) {
            for (size_t i = 0; i < MaxSensorSlotCount; ++i) configuration_.sensorSlots[i] = baseline->sensorSlots[i];
            for (size_t i = 0; i < MaxActuatorSlotCount; ++i) configuration_.actuatorSlots[i] = baseline->actuatorSlots[i];
        }
        configuration_.display = baseline->display;
    }
    baseline.reset();
    loadValues();
    loadControllerSlots();
    String displayRecord;
    if (storage_.preferences().isKey("display_page4")) {
        const size_t length = storage_.preferences().getBytesLength("display_page4");
        if (length > 0 && length <= MaxDisplayEncodedLength) {
            std::vector<char> bytes(length + 1, 0);
            if (storage_.preferences().getBytes("display_page4", bytes.data(), length) == length
                && strlen(bytes.data()) == length) displayRecord = bytes.data();
        }
    } else if (storage_.preferences().isKey("display_page")) {
        displayRecord = storage_.preferences().getString("display_page");
    }
    DisplayConfiguration display;
    if (decodeDisplayConfiguration(displayRecord, display)) {
        if (!validateHardwareOccupancy(configuration_.sensorSlots, configuration_.actuatorSlots, &display)) {
            display.hardware.enabled = false;
            display.secondHardware.enabled = false;
        }
        configuration_.display = display;
    }
    if (!validateHardwareOccupancy(configuration_.sensorSlots, configuration_.actuatorSlots, &configuration_.display)) {
        configuration_.display.hardware.enabled = false;
        configuration_.display.secondHardware.enabled = false;
    }

}

void ConfigurationService::loadSensorSlots(bool checkOccupancy) {
    SensorSlotConfiguration loaded[MaxSensorSlotCount];
    for (size_t index = 0; index < MaxSensorSlotCount; ++index) {
        loaded[index] = configuration_.sensorSlots[index];
        const SensorId expectedId = static_cast<SensorId>(index + 1);
        const String implementationKey = sensorKey(expectedId, "impl");
        if (!storage_.preferences().isKey(implementationKey.c_str())) continue;

        loaded[index].slotId = static_cast<SensorId>(storage_.preferences().getUInt(
            sensorKey(expectedId, "id").c_str(), expectedId));
        loaded[index].enabled = storage_.preferences().getUInt(
            sensorKey(expectedId, "en").c_str(), loaded[index].enabled ? 1 : 0) != 0;
        loaded[index].extendedDiagnostics = storage_.preferences().getUInt(sensorKey(expectedId,"diag").c_str(),loaded[index].extendedDiagnostics ? 1 : 0)!=0;
        loaded[index].name = storage_.preferences().getString(
            sensorKey(expectedId, "name").c_str(), loaded[index].name);
        const String stableImplementation = storage_.preferences().getString(
            implementationKey.c_str(), "none");
        const SensorImplementationMetadata* metadata =
            SensorImplementationRegistry::findByStableId(stableImplementation.c_str());
        loaded[index].implementation = metadata == nullptr
            ? static_cast<SensorImplementation>(255) : metadata->implementation;
        const auto supply = storage_.preferences().getUInt(sensorKey(expectedId, "probe").c_str(), 0);
        loaded[index].probeSupply = loaded[index].implementation == SensorImplementation::Ads1115 && supply <= 2
            ? static_cast<ProbeSupply>(supply) : ProbeSupply::Off;
        if (loaded[index].implementation == SensorImplementation::CisternVolume) {
            auto& c = loaded[index].cistern;
            const auto source = storage_.preferences().getUInt(sensorKey(expectedId, "cisSrc").c_str(), 0);
            c.source = source <= MaxSensorSlotCount ? static_cast<SensorId>(source) : InvalidSensorId;
            c.emptyMv = storage_.preferences().getFloat(sensorKey(expectedId, "cisEMv").c_str(), c.emptyMv);
            c.fullMv = storage_.preferences().getFloat(sensorKey(expectedId, "cisFMv").c_str(), c.fullMv);
            c.emptyLitres = storage_.preferences().getFloat(sensorKey(expectedId, "cisEL").c_str(), c.emptyLitres);
            c.fullLitres = storage_.preferences().getFloat(sensorKey(expectedId, "cisFL").c_str(), c.fullLitres);
        }
        loaded[index].ads1115 = {};
        if (loaded[index].implementation == SensorImplementation::Ads1115) {
            const auto channel = storage_.preferences().getUInt(sensorKey(expectedId, "adcChan").c_str(), 0);
            const auto module = storage_.preferences().getUInt(sensorKey(expectedId, "adcMod").c_str(), 0);
            loaded[index].ads1115.channel = channel <= 3 ? static_cast<uint8_t>(channel) : 0;
            loaded[index].ads1115.module = module <= 2 ? static_cast<Ads1115Module>(module) : Ads1115Module::Unbound;
        }
        const uint32_t mode = storage_.preferences().getUInt(sensorKey(expectedId, "mode").c_str(), 0);
        loaded[index].schedule.acquisitionMode = mode == 1
            ? AcquisitionMode::Periodic : AcquisitionMode::EventOnly;
        loaded[index].schedule.sampleIntervalMs = storage_.preferences().getUInt(
            sensorKey(expectedId, "int").c_str(), 0);
        loaded[index].schedule.enabled = loaded[index].enabled;
        const uint8_t gpio = static_cast<uint8_t>(storage_.preferences().getUInt(
            sensorKey(expectedId, "gpio").c_str(), 0));
        const uint8_t i2cAddress = static_cast<uint8_t>(storage_.preferences().getUInt(
            sensorKey(expectedId, "i2caddr").c_str(), 0x76));
        const uint32_t storedI2CBus = storage_.preferences().getUInt(
            sensorKey(expectedId, "i2cbus").c_str(), static_cast<uint32_t>(I2CBus::I2C0));
        const I2CBus i2cBus = storedI2CBus == static_cast<uint32_t>(I2CBus::I2C1)
            ? I2CBus::I2C1 : I2CBus::I2C0;
        if (loaded[index].implementation == SensorImplementation::AM2302
            || loaded[index].implementation == SensorImplementation::RainGauge
            || loaded[index].implementation == SensorImplementation::SCT013
            || loaded[index].implementation == SensorImplementation::RainDetector) {
            loaded[index].hardware = HardwareResourceAssignment::gpioResource(GpioResource(gpio));
        } else if (loaded[index].implementation == SensorImplementation::BME280
            || loaded[index].implementation == SensorImplementation::SHT4x
            || loaded[index].implementation == SensorImplementation::SHTC3
            || loaded[index].implementation == SensorImplementation::Ads1115) {
            loaded[index].hardware = HardwareResourceAssignment::i2cResource(
                I2CResource(i2cBus, i2cAddress));
        } else {
            loaded[index].hardware = HardwareResourceAssignment::none();
        }
        loaded[index].implementationConfiguration.am2302 = AM2302Configuration(GpioResource(gpio));
        loaded[index].implementationConfiguration.bme280 = BME280Configuration(
            I2CResource(i2cBus, i2cAddress));
        loaded[index].implementationConfiguration.sht4x = SHT4xConfiguration(
            I2CResource(i2cBus, i2cAddress));
        loaded[index].implementationConfiguration.shtc3 = SHTC3Configuration(
            I2CResource(i2cBus, i2cAddress));
        if (loaded[index].implementation == SensorImplementation::SCT013) {
            auto& c = loaded[index].implementationConfiguration.sct013;
            c.ratedA = storage_.preferences().getFloat(sensorKey(expectedId, "ratedA").c_str(), c.ratedA);
            c.ratedMv = storage_.preferences().getUInt(sensorKey(expectedId, "ratedMv").c_str(), c.ratedMv);
            c.cal = storage_.preferences().getFloat(sensorKey(expectedId, "cal").c_str(), c.cal);
            c.filterHz = storage_.preferences().getUInt(sensorKey(expectedId, "filterHz").c_str(), c.filterHz);
            c.offMa = storage_.preferences().getUInt(sensorKey(expectedId, "offMa").c_str(), c.offMa);
            c.onMa = storage_.preferences().getUInt(sensorKey(expectedId, "onMa").c_str(), c.onMa);
        }
        loaded[index].implementationConfiguration.rainGauge = RainGaugeConfiguration(
            GpioResource(gpio),
            storage_.preferences().getFloat(sensorKey(expectedId, "rgmm").c_str(), 0.2794F),
            storage_.preferences().getUInt(sensorKey(expectedId, "rgdeb").c_str(), 50));
    }

    if (validateSensorSlots(loaded)
        && (!checkOccupancy || validateHardwareOccupancy(loaded, configuration_.actuatorSlots))) {
        for (size_t index = 0; index < MaxSensorSlotCount; ++index) {
            configuration_.sensorSlots[index] = loaded[index];
        }
    }
}

void ConfigurationService::loadActuatorSlots(bool checkOccupancy) {
    ActuatorSlotConfiguration loaded[MaxActuatorSlotCount];
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        loaded[index] = configuration_.actuatorSlots[index];
        const ActuatorId expectedId = static_cast<ActuatorId>(index + 1);
        const String implementationKey = actuatorKey(expectedId, "impl");
        if (!storage_.preferences().isKey(implementationKey.c_str())) continue;

        loaded[index].slotId = static_cast<ActuatorId>(storage_.preferences().getUInt(
            actuatorKey(expectedId, "id").c_str(), expectedId));
        loaded[index].enabled = storage_.preferences().getUInt(
            actuatorKey(expectedId, "en").c_str(), loaded[index].enabled ? 1 : 0) != 0;
        loaded[index].extendedDiagnostics = storage_.preferences().getUInt(actuatorKey(expectedId,"diag").c_str(),loaded[index].extendedDiagnostics ? 1 : 0)!=0;
        loaded[index].name = storage_.preferences().getString(
            actuatorKey(expectedId, "name").c_str(), loaded[index].name);
        const String stableImplementation = storage_.preferences().getString(
            implementationKey.c_str(), "none");
        const ActuatorImplementationMetadata* metadata =
            ActuatorImplementationRegistry::findByStableId(stableImplementation.c_str());
        loaded[index].implementation = metadata == nullptr
            ? static_cast<ActuatorImplementation>(255) : metadata->implementation;
        const uint8_t gpio = static_cast<uint8_t>(storage_.preferences().getUInt(
            actuatorKey(expectedId, "gpio").c_str(), 0));
        loaded[index].hardware = metadata != nullptr
                && metadata->interfaceKind == HardwareInterfaceKind::GPIO
            ? HardwareResourceAssignment::gpioResource(GpioResource(gpio))
            : HardwareResourceAssignment::none();
        if(metadata && metadata->interfaceKind==HardwareInterfaceKind::I2C) {
            const auto bus=storage_.preferences().getUInt(actuatorKey(expectedId,"bus").c_str(),0);
            const auto address=storage_.preferences().getUInt(actuatorKey(expectedId,"addr").c_str(),0);
            if(bus>1 || address>127)return;
            loaded[index].hardware=HardwareResourceAssignment::i2cResource(
                I2CResource(static_cast<I2CBus>(bus),static_cast<uint8_t>(address)));
        }
        loaded[index].moduleTarget = ModuleActuatorReference{};
        if (storage_.preferences().getUInt(actuatorKey(expectedId, "mkind").c_str(), 0) == 1) {
            if (!parseHex(storage_.preferences().getString(actuatorKey(expectedId, "muuid").c_str(), ""),
                    loaded[index].moduleTarget.moduleInstanceFingerprint, 8)
                || !parseHex(storage_.preferences().getString(actuatorKey(expectedId, "mdev").c_str(), ""),
                    loaded[index].moduleTarget.deviceIdHash, 4)
                || !validModuleActuatorReference(loaded[index].moduleTarget)) return;
            loaded[index].hardware = HardwareResourceAssignment::none();
        }
    }

    if (validateActuatorSlots(loaded)
        && (!checkOccupancy || validateHardwareOccupancy(configuration_.sensorSlots, loaded))) {
        for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
            configuration_.actuatorSlots[index] = loaded[index];
        }
    }
}

void ConfigurationService::loadControllerSlots() {
    ControllerSlotConfiguration loaded[MaxControllerSlotCount];
    for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
        loaded[index] = configuration_.controllerSlots[index];
        const ControllerId expectedId = static_cast<ControllerId>(index + 1);
        const String implementationKey = controllerKey(expectedId, "impl");
        if (!storage_.preferences().isKey(implementationKey.c_str())) continue;

        loaded[index].slotId = static_cast<ControllerId>(storage_.preferences().getUInt(
            controllerKey(expectedId, "id").c_str(), expectedId));
        loaded[index].enabled = storage_.preferences().getUInt(
            controllerKey(expectedId, "en").c_str(), loaded[index].enabled ? 1 : 0) != 0;
        loaded[index].extendedDiagnostics = storage_.preferences().getUInt(controllerKey(expectedId,"diag").c_str(),loaded[index].extendedDiagnostics ? 1 : 0)!=0;
        loaded[index].name = storage_.preferences().getString(
            controllerKey(expectedId, "name").c_str(), loaded[index].name);
        const String stableImplementation = storage_.preferences().getString(
            implementationKey.c_str(), "none");
        const ControllerImplementationMetadata* metadata =
            ControllerImplementationRegistry::findByStableId(stableImplementation.c_str());
        loaded[index].implementation = metadata == nullptr
            ? static_cast<ControllerImplementation>(255) : metadata->implementation;
        loaded[index].implementationConfiguration.blink.targetActuatorId =
            static_cast<ActuatorId>(storage_.preferences().getUInt(
                controllerKey(expectedId, "act").c_str(), InvalidActuatorId));
        loadModuleTarget(storage_.preferences(), expectedId, "m", loaded[index].moduleTarget);
        loaded[index].implementationConfiguration.blink.onDurationMs = storage_.preferences().getUInt(
            controllerKey(expectedId, "onms").c_str(), 1000);
        loaded[index].implementationConfiguration.blink.offDurationMs = storage_.preferences().getUInt(
            controllerKey(expectedId, "offms").c_str(), 1000);
        ThresholdControllerConfiguration& threshold =
            loaded[index].implementationConfiguration.threshold;
        threshold.source.sensorId = static_cast<SensorId>(storage_.preferences().getUInt(
            controllerKey(expectedId, "src").c_str(), InvalidSensorId));
        threshold.source.measurementType = measurementTypeFromStableId(
            storage_.preferences().getString(
                controllerKey(expectedId, "type").c_str(), "unknown").c_str());
        threshold.targetActuatorId = static_cast<ActuatorId>(storage_.preferences().getUInt(
            controllerKey(expectedId, "tact").c_str(), InvalidActuatorId));
        threshold.onThreshold = storage_.preferences().getFloat(
            controllerKey(expectedId, "on").c_str(), 70.0F);
        threshold.offThreshold = storage_.preferences().getFloat(
            controllerKey(expectedId, "off").c_str(), 65.0F);
        threshold.direction = storage_.preferences().getUInt(
            controllerKey(expectedId, "tdir").c_str(), 0) == 1
            ? ThresholdDirection::OnBelow : ThresholdDirection::OnAbove;
        threshold.decisionOnly = storage_.preferences().getUInt(controllerKey(expectedId, "decOnly").c_str(), 0) != 0;
        auto& selector = loaded[index].implementationConfiguration.selector;
        if (storage_.preferences().isKey(controllerKey(expectedId, "selmode").c_str())) {
            selector.modeValueId = storage_.preferences().getUInt(controllerKey(expectedId, "selmode").c_str(), 0);
            selector.automaticControllerId = storage_.preferences().getUInt(controllerKey(expectedId, "selsrc").c_str(), 0);
            selector.targetActuatorId = storage_.preferences().getUInt(controllerKey(expectedId, "selact").c_str(), 0);
            selector.automaticCode = storage_.preferences().isKey(controllerKey(expectedId, "selauto").c_str())
                ? storage_.preferences().getString(controllerKey(expectedId, "selauto").c_str(), "") : String();
            selector.onCode = storage_.preferences().isKey(controllerKey(expectedId, "selon").c_str())
                ? storage_.preferences().getString(controllerKey(expectedId, "selon").c_str(), "") : String();
            selector.offCode = storage_.preferences().isKey(controllerKey(expectedId, "seloff").c_str())
                ? storage_.preferences().getString(controllerKey(expectedId, "seloff").c_str(), "") : String();
        }
        auto& rain = loaded[index].implementationConfiguration.rainDetector;
        rain.climateSensorId=storage_.preferences().getUInt(controllerKey(expectedId,"rclim").c_str(),0);
        rain.dewOnC=storage_.preferences().getFloat(controllerKey(expectedId,"rdon").c_str(),2.0F);
        rain.dewOffC=storage_.preferences().getFloat(controllerKey(expectedId,"rdoff").c_str(),4.0F);
        rain.temperatureSource.sensorId=storage_.preferences().getUInt(controllerKey(expectedId,"rtemp").c_str(),0);
        rain.temperatureSource.measurementType=MeasurementType::Temperature;
        rain.humiditySource.sensorId=storage_.preferences().getUInt(controllerKey(expectedId,"rhum").c_str(),0);
        rain.humiditySource.measurementType=MeasurementType::RelativeHumidity;
        rain.sourceSensorId = storage_.preferences().getUInt(controllerKey(expectedId,"rsrc").c_str(),0);
        rain.targetActuatorId = storage_.preferences().getUInt(controllerKey(expectedId,"ract").c_str(),0);
        rain.policy.edgeMs = storage_.preferences().getUInt(controllerKey(expectedId,"redge").c_str(),1000);
        rain.policy.dropHz = storage_.preferences().getUInt(controllerKey(expectedId,"rdrop").c_str(),150);
        rain.policy.dropPermille = storage_.preferences().getUInt(controllerKey(expectedId,"rrel").c_str(),5);
        rain.policy.endSeconds = storage_.preferences().getUInt(controllerKey(expectedId,"rend").c_str(),60);
        rain.policy.dryHz = storage_.preferences().getUInt(controllerKey(expectedId,"rdry").c_str(),32000);
        rain.policy.hysteresisHz = storage_.preferences().getUInt(controllerKey(expectedId,"rhyst").c_str(),500);
        rain.policy.drySeconds = storage_.preferences().getUInt(controllerKey(expectedId,"rconf").c_str(),10);
        threshold.maxMeasurementAgeMs = storage_.preferences().getUInt(
            controllerKey(expectedId, "age").c_str(), 15000);
    }

    if (validateControllerSlots(
            loaded, configuration_.sensorSlots, configuration_.actuatorSlots)) {
        for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
            configuration_.controllerSlots[index] = loaded[index];
        }
    }
}

PresentationUnit ConfigurationService::loadPresentationUnit(const char* key, MeasurementType type) {
    const PresentationUnit fallback = configuration_.presentationUnitFor(type);
    if (!storage_.preferences().isKey(key)) {
        return fallback;
    }

    const uint32_t encoded = storage_.preferences().getUInt(key, static_cast<uint32_t>(fallback));
    if (encoded > static_cast<uint32_t>(PresentationUnit::Kilohertz)) {
        return fallback;
    }
    const PresentationUnit unit = static_cast<PresentationUnit>(encoded);
    return supportsPresentationUnit(type, unit) ? unit : fallback;
}

void ConfigurationService::validateConfiguration() {
    if (!validPressureReduction(configuration_.pressureReduction, configuration_.sensorSlots))
        configuration_.pressureReduction = PressureReductionConfiguration{};
    baseSettings().validateIdentityAndNetwork();
    if (!validateMqttServer(configuration_.mqtt.server)) {
        configuration_.mqtt.server = String();
    }
    if (!validateMqttPort(configuration_.mqtt.port)) {
        configuration_.mqtt.port = DefaultMqttPort;
    }
    if (!validateMqttUsername(configuration_.mqtt.username)) {
        configuration_.mqtt.username = String();
    }
    if (!validateMqttPassword(configuration_.mqtt.password)) {
        configuration_.mqtt.password = String();
    }
    baseSettings().validateTime();
}

void ConfigurationService::loadConfiguration() {
    loadingConfiguration_ = true;
    initializeDefaults();
    ensurePreferencesStarted();
    const size_t length = storage_.preferences().getBytesLength("cfg_snapshot");
    if (length > 0 && length <= MaxConfigurationBackupLength) {
        std::vector<uint8_t> bytes(length);
        std::unique_ptr<Configuration> candidate(new (std::nothrow) Configuration);
        if (candidate && storage_.preferences().getBytes("cfg_snapshot", bytes.data(), length) == length
            && decodeConfigurationRecord(bytes, configuration_, *candidate)
            && validateRestore(*candidate)) configuration_ = *candidate;
    }
    loadFromPreferences();
    loadingConfiguration_ = false;
    // Preserve saved settings, but never initialize a manual driver on a module port.
    if (moduleOwnsHardware_) {
        for (auto& slot : configuration_.sensorSlots)
            if (moduleOwnsHardware_(slot.hardware)) { slot.enabled = false; slot.schedule.enabled = false; }
        for (auto& slot : configuration_.actuatorSlots)
            if (!validModuleActuatorReference(slot.moduleTarget) && moduleOwnsHardware_(slot.hardware))
                slot.enabled = false;
    }
    if (moduleOwnsHardware_) {
        auto& first = configuration_.display.hardware;
        auto& second = configuration_.display.secondHardware;
        if (moduleOwnsHardware_(HardwareResourceAssignment::i2cResource(I2CResource(first.bus,first.address)))) first.enabled = false;
        if (moduleOwnsHardware_(HardwareResourceAssignment::i2cResource(I2CResource(second.bus,second.address)))) second.enabled = false;
    }
    validateConfiguration();
}

const Configuration& ConfigurationService::getConfiguration() const {
    return configuration_;
}

Locale ConfigurationService::getLocale() const {
    return configuration_.locale.locale;
}


bool ConfigurationService::validateDeviceName(const String& deviceName) const {
    return BaseConfigurationValidation::deviceName(deviceName);
}

bool ConfigurationService::validateWifiSSID(const String& ssid) const {
    return BaseConfigurationValidation::wifiSSID(ssid);
}

bool ConfigurationService::validateWifiPassword(const String& password) const {
    return BaseConfigurationValidation::wifiPassword(password);
}

bool ConfigurationService::validateMqttServer(const String& server) const {
    if (server.isEmpty()) return true;
    if (server.length() > MaxMqttServerLength) return false;
    // reject whitespace-only strings
    for (size_t i = 0; i < server.length(); ++i) {
        if (!isspace(server[i])) return true;
    }
    return false;
}

bool ConfigurationService::validateMqttPort(uint16_t port) const {
    return port >= 1 && port <= 65535;
}

bool ConfigurationService::validateMqttUsername(const String& username) const {
    return username.length() <= MaxMqttUsernameLength;
}

bool ConfigurationService::validateMqttPassword(const String& password) const {
    return password.length() <= MaxMqttPasswordLength;
}

bool ConfigurationService::validateTimezone(const String& timezone) const {
    return BaseConfigurationValidation::timezone(timezone);
}

bool ConfigurationService::validateNtpServer(const String& server) const {
    return BaseConfigurationValidation::ntpServer(server);
}

bool ConfigurationService::validateHostname(const String& hostname) const {
    return BaseConfigurationValidation::hostname(hostname);
}

bool ConfigurationService::validateIPv4(const String& value, bool allowEmpty) const {
    return BaseConfigurationValidation::ipv4(value, allowEmpty);
}

bool ConfigurationService::validateNetworkConfiguration(const NetworkConfiguration& network) const {
    return BaseConfigurationValidation::networkConfiguration(network);
}

bool ConfigurationService::setPressureReduction(const PressureReductionConfiguration& reduction) {
    if (!validPressureReduction(reduction, configuration_.sensorSlots)
        || !persistString("pressureReduce", encodePressureReduction(reduction))) return false;
    configuration_.pressureReduction = reduction;
    return true;
}

bool ConfigurationService::setGeoPosition(const GeoPosition& position) {
    if (!validGeoPosition(position) || !persistString("geoPosition", encodeGeoPosition(position))) return false;
    configuration_.geoPosition = position;
    return true;
}


bool ConfigurationService::setMqttServer(const String& server) {
    if (!validateMqttServer(server)) {
        return false;
    }
    if (!persistString(KeyMqttServer, server)) {
        return false;
    }
    configuration_.mqtt.server = server;
    return true;
}

bool ConfigurationService::setMqttPort(uint16_t port) {
    if (!validateMqttPort(port)) {
        return false;
    }
    if (!persistUInt(KeyMqttPort, port)) {
        return false;
    }
    configuration_.mqtt.port = port;
    return true;
}

bool ConfigurationService::setMqttUsername(const String& username) {
    if (!validateMqttUsername(username)) {
        return false;
    }
    if (!persistString(KeyMqttUsername, username)) {
        return false;
    }
    configuration_.mqtt.username = username;
    return true;
}

bool ConfigurationService::setMqttPassword(const String& password) {
    if (!validateMqttPassword(password)) {
        return false;
    }
    if (!persistString(KeyMqttPassword, password)) {
        return false;
    }
    configuration_.mqtt.password = password;
    return true;
}


bool ConfigurationService::setPresentationUnit(MeasurementType type, PresentationUnit unit) {
    if (!supportsPresentationUnit(type, unit)) {
        return false;
    }

    const char* key = nullptr;
    PresentationUnit* configuredUnit = nullptr;
    switch (type) {
        case MeasurementType::Temperature:
            key = KeyTemperatureUnit;
            configuredUnit = &configuration_.presentation.temperature;
            break;
        case MeasurementType::AtmosphericPressure:
            key = KeyPressureUnit;
            configuredUnit = &configuration_.presentation.atmosphericPressure;
            break;
        case MeasurementType::SolarCellTemperature:
            key = KeySolarCellTemperatureUnit;
            configuredUnit = &configuration_.presentation.solarCellTemperature;
            break;
        case MeasurementType::RainDetectorFrequency:
            key = KeyRainFrequencyUnit;
            configuredUnit = &configuration_.presentation.rainDetectorFrequency;
            break;
        case MeasurementType::RainDetectorLevel:
            key = KeyRainDetectorLevelUnit;
            configuredUnit = &configuration_.presentation.rainDetectorLevel;
            break;
        default:
            return false;
    }

    if (!persistUInt(key, static_cast<uint32_t>(unit))) {
        return false;
    }
    *configuredUnit = unit;
    return true;
}

bool ConfigurationService::validateSensorSlot(const SensorSlotConfiguration& slot) const {
    if (!isValidSensorId(slot.slotId) || slot.slotId > MaxSensorSlotCount
        || slot.name.isEmpty() || slot.name.length() > MaxSensorSlotNameLength) {
        return false;
    }
    if (slot.probeSupply != ProbeSupply::Off && (slot.implementation != SensorImplementation::Ads1115
        || (slot.probeSupply != ProbeSupply::SlotA && slot.probeSupply != ProbeSupply::SlotB))) return false;
    const SensorImplementationMetadata* metadata =
        SensorImplementationRegistry::find(slot.implementation);
    if (metadata == nullptr) return false;
    if (slot.schedule.acquisitionMode != metadata->defaultSchedule.acquisitionMode) return false;
    if (slot.schedule.enabled != slot.enabled) return false;
    if (slot.schedule.acquisitionMode == AcquisitionMode::Periodic) {
        if (slot.schedule.sampleIntervalMs == 0
            || slot.schedule.sampleIntervalMs > 0x7FFFFFFFUL) return false;
    } else if (slot.schedule.acquisitionMode == AcquisitionMode::EventOnly) {
        if (slot.schedule.sampleIntervalMs != 0) return false;
    } else {
        return false;
    }
    if (slot.implementation == SensorImplementation::CisternVolume) {
        return slot.hardware.kind == HardwareResourceKind::None && slot.cistern.valid()
            && slot.cistern.source <= MaxSensorSlotCount && slot.cistern.source != slot.slotId;
    }
    if (slot.implementation == SensorImplementation::None) {
        return slot.hardware.kind == HardwareResourceKind::None;
    }
    if (metadata->interfaceKind == HardwareInterfaceKind::Simulation
        || metadata->interfaceKind == HardwareInterfaceKind::Calculated) {
        return slot.hardware.kind == HardwareResourceKind::None;
    }
    if (BoardCapabilities::current().validate(metadata->interfaceKind, slot.hardware,
            metadata->requiredGpioCapabilities)
        != HardwareResourceValidationResult::Valid) return false;
    if (slot.implementation == SensorImplementation::AM2302) {
        return slot.hardware.kind == HardwareResourceKind::GPIO
            && slot.implementationConfiguration.am2302.gpio.number == slot.hardware.gpio.number;
    }
    if (slot.implementation == SensorImplementation::SCT013)
        return slot.implementationConfiguration.sct013.valid() && slot.schedule.acquisitionMode == AcquisitionMode::Periodic
            && supportsSctPort(slot.hardware.gpio.number);
    if (slot.implementation == SensorImplementation::RainDetector) {
        return slot.hardware.kind == HardwareResourceKind::GPIO;
    }
    if (slot.implementation == SensorImplementation::RainGauge) {
        return slot.hardware.kind == HardwareResourceKind::GPIO
            && slot.implementationConfiguration.rainGauge.gpio.number == slot.hardware.gpio.number
            && std::isfinite(slot.implementationConfiguration.rainGauge.millimetersPerTip)
            && slot.implementationConfiguration.rainGauge.millimetersPerTip > 0.0F
            && slot.implementationConfiguration.rainGauge.millimetersPerTip <= 100.0F
            && slot.implementationConfiguration.rainGauge.debounceMs >= 1
            && slot.implementationConfiguration.rainGauge.debounceMs <= 5000;
    }
    if (slot.implementation == SensorImplementation::BME280) {
        return slot.hardware.kind == HardwareResourceKind::I2C
            && slot.implementationConfiguration.bme280.i2c.bus == slot.hardware.i2c.bus
            && slot.implementationConfiguration.bme280.i2c.address == slot.hardware.i2c.address
            && (slot.hardware.i2c.address == 0x76 || slot.hardware.i2c.address == 0x77);
    }
    if (slot.implementation == SensorImplementation::SHT4x) {
        return slot.hardware.kind == HardwareResourceKind::I2C
            && slot.implementationConfiguration.sht4x.i2c.bus == slot.hardware.i2c.bus
            && slot.implementationConfiguration.sht4x.i2c.address == slot.hardware.i2c.address
            && slot.hardware.i2c.address == 0x44;
    }
    if (slot.implementation == SensorImplementation::Ads1115) {
        const auto binding = slot.ads1115.module;
        return slot.hardware.kind == HardwareResourceKind::I2C
            && slot.hardware.i2c.address >= 0x48 && slot.hardware.i2c.address <= 0x4B
            && slot.ads1115.channel <= 3
            && (binding == Ads1115Module::Unbound || binding == Ads1115Module::SlotA || binding == Ads1115Module::SlotB)
            && (binding == Ads1115Module::Unbound || slot.probeSupply == ProbeSupply::Off
                || (binding == Ads1115Module::SlotA && slot.probeSupply == ProbeSupply::SlotA)
                || (binding == Ads1115Module::SlotB && slot.probeSupply == ProbeSupply::SlotB));
    }
    if (slot.implementation == SensorImplementation::SHTC3) {
        return slot.hardware.kind == HardwareResourceKind::I2C
            && slot.implementationConfiguration.shtc3.i2c.bus == slot.hardware.i2c.bus
            && slot.implementationConfiguration.shtc3.i2c.address == slot.hardware.i2c.address
            && slot.hardware.i2c.address == 0x70;
    }
    return true;
}

bool ConfigurationService::validateSensorSlots(const SensorSlotConfiguration* slots) const {
    bool adcDmaClaimed = false;
    for (size_t index = 0; index < MaxSensorSlotCount; ++index) {
        if (slots[index].enabled && slots[index].implementation == SensorImplementation::SCT013) {
            if (adcDmaClaimed) return false;
            adcDmaClaimed = true;
        }
        const auto& slot = slots[index];
        if (slot.slotId != index + 1 || !validateSensorSlot(slot)) return false;
        if (slot.implementation == SensorImplementation::CisternVolume
            && slots[slot.cistern.source - 1].implementation != SensorImplementation::Ads1115) return false;
    }
    return true;
}

bool ConfigurationService::validateActuatorSlot(
    const ActuatorSlotConfiguration& slot) const {
    if (!isValidActuatorId(slot.slotId) || slot.slotId > MaxActuatorSlotCount
        || slot.name.isEmpty() || slot.name.length() > MaxActuatorSlotNameLength) {
        return false;
    }
    if (validModuleActuatorReference(slot.moduleTarget)) {
        return slot.implementation == ActuatorImplementation::GpioOnOff
            && slot.hardware.kind == HardwareResourceKind::None;
    }
    const ActuatorImplementationMetadata* metadata =
        ActuatorImplementationRegistry::find(slot.implementation);
    if (metadata == nullptr) return false;
    if (slot.implementation == ActuatorImplementation::None) {
        return slot.hardware.kind == HardwareResourceKind::None;
    }
    if(slot.implementation==ActuatorImplementation::Dac7571 && !dac7571ResourceSupported(slot.hardware))return false;
    return BoardCapabilities::current().validate(
        metadata->interfaceKind,
        slot.hardware,
        metadata->requiredGpioCapabilities) == HardwareResourceValidationResult::Valid;
}

bool ConfigurationService::validateActuatorSlots(
    const ActuatorSlotConfiguration* slots) const {
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        if (slots[index].slotId != index + 1 || !validateActuatorSlot(slots[index])) {
            return false;
        }
        for (size_t other = 0; other < index; ++other) {
            if (sameModuleActuatorReference(slots[index].moduleTarget, slots[other].moduleTarget))
                return false;
        }
    }
    return true;
}

bool ConfigurationService::validateControllerSlot(
    const ControllerSlotConfiguration& slot,
    const SensorSlotConfiguration* sensorSlots,
    const ActuatorSlotConfiguration* actuatorSlots,
    const ValueConfiguration* values) const {
    if (!isValidControllerId(slot.slotId)
        || slot.slotId > MaxControllerSlotCount
        || slot.name.isEmpty()
        || slot.name.length() > MaxControllerSlotNameLength) {
        return false;
    }
    const ControllerImplementationMetadata* metadata =
        ControllerImplementationRegistry::find(slot.implementation);
    if (metadata == nullptr) return false;
    if (slot.implementation == ControllerImplementation::None) return true;
    if (!slot.enabled) return true;

    if (slot.implementation == ControllerImplementation::RainDetector) {
        const auto& rain = slot.implementationConfiguration.rainDetector;
        if (!rain.policy.valid() || !rain.dewConfigurationValid() || !sensorSlots || !isValidSensorId(rain.sourceSensorId)
            || rain.sourceSensorId > MaxSensorSlotCount) return false;
        if (rain.climateSensorId) {
            if (rain.climateSensorId>MaxSensorSlotCount) return false;
            const auto& climate=sensorSlots[rain.climateSensorId-1];
            const auto* metadata=SensorImplementationRegistry::find(climate.implementation);
            bool temperature=false,humidity=false;
            if (!climate.enabled || !metadata) return false;
            for (size_t i=0;i<metadata->measurementTypeCount;++i) {
                temperature |= metadata->measurementTypes[i]==MeasurementType::Temperature;
                humidity |= metadata->measurementTypes[i]==MeasurementType::RelativeHumidity;
            }
            if (!temperature || !humidity) return false;
        }
        const auto& source = sensorSlots[rain.sourceSensorId-1];
        if (!source.enabled || source.implementation != SensorImplementation::RainDetector) return false;
        const auto optionalSource = [&](const MeasurementSourceReference& reference, MeasurementType expected) {
            if (!reference.sensorId) return true;
            if (reference.sensorId>MaxSensorSlotCount || reference.measurementType!=expected) return false;
            const auto& slot=sensorSlots[reference.sensorId-1];
            const auto* meta=SensorImplementationRegistry::find(slot.implementation);
            if (!slot.enabled || !meta) return false;
            for (size_t i=0;i<meta->measurementTypeCount;++i) if (meta->measurementTypes[i]==expected) return true;
            return false;
        };
        if (!optionalSource(rain.temperatureSource,MeasurementType::Temperature)
            || !optionalSource(rain.humiditySource,MeasurementType::RelativeHumidity)) return false;
    } else if (slot.implementation == ControllerImplementation::Blink) {
        const BlinkControllerConfiguration& blink = slot.implementationConfiguration.blink;
        if (blink.onDurationMs == 0 || blink.onDurationMs > INT32_MAX
            || blink.offDurationMs == 0 || blink.offDurationMs > INT32_MAX) {
            return false;
        }
    } else if (slot.implementation == ControllerImplementation::Threshold) {
        const ThresholdControllerConfiguration& threshold =
            slot.implementationConfiguration.threshold;
        if (!std::isfinite(threshold.onThreshold)
            || !std::isfinite(threshold.offThreshold)
            || !validThresholdOrdering(threshold.direction,
                threshold.onThreshold, threshold.offThreshold)
            || threshold.maxMeasurementAgeMs == 0
            || threshold.maxMeasurementAgeMs > INT32_MAX) {
            return false;
        }
        if (sensorSlots == nullptr
            || !isValidSensorId(threshold.source.sensorId)
            || threshold.source.sensorId > MaxSensorSlotCount) {
            return false;
        }
        const SensorSlotConfiguration& source =
            sensorSlots[threshold.source.sensorId - 1];
        if (source.slotId != threshold.source.sensorId
            || !source.enabled
            || source.implementation == SensorImplementation::None) {
            return false;
        }
        const SensorImplementationMetadata* sensorMetadata =
            SensorImplementationRegistry::find(source.implementation);
        bool supportsType = false;
        if (sensorMetadata != nullptr) {
            for (size_t index = 0; index < sensorMetadata->measurementTypeCount; ++index) {
                if (sensorMetadata->measurementTypes[index]
                    == threshold.source.measurementType) {
                    supportsType = true;
                    break;
                }
            }
        }
        const MeasurementTypeMetadata& measurementMetadata =
            measurementTypeMetadata(threshold.source.measurementType);
        if (!supportsType
            || measurementMetadata.expectedValueKind != ValueKind::FloatingPoint
            || measurementMetadata.semantics != MeasurementSemantics::State) {
            return false;
        }
        if (threshold.decisionOnly) return true;
    } else if (slot.implementation == ControllerImplementation::Selector) {
        const auto& selector = slot.implementationConfiguration.selector;
        bool valid = false;
        for (const auto& value : (values ? *values : configuration_.values))
            if (validSelectorMapping(selector, value.definition)) valid = true;
        if (!valid) return false;
    } else {
        return false;
    }

    const ModuleActuatorReference* moduleTarget =
        configuredControllerModuleTarget(slot);
    if (moduleTarget != nullptr) return true;
    ActuatorId targetActuatorId = InvalidActuatorId;
    if (!configuredControllerTargetActuatorId(slot, targetActuatorId)) return false;
    if (!isValidActuatorId(targetActuatorId)
        || targetActuatorId > MaxActuatorSlotCount) {
        return false;
    }
    if (actuatorSlots == nullptr) return false;
    const ActuatorSlotConfiguration& target = actuatorSlots[targetActuatorId - 1];
    if (target.slotId != targetActuatorId
        || !target.enabled
        || target.implementation == ActuatorImplementation::None) {
        return false;
    }
    const ActuatorImplementationMetadata* actuatorMetadata =
        ActuatorImplementationRegistry::find(target.implementation);
    return actuatorMetadata != nullptr
        && hasActuatorCapability(
            actuatorMetadata->capabilities,
            metadata->requiredActuatorCapabilities);
}

bool ConfigurationService::validateControllerSlots(
    const ControllerSlotConfiguration* controllerSlots,
    const SensorSlotConfiguration* sensorSlots,
    const ActuatorSlotConfiguration* actuatorSlots,
    const ValueConfiguration* values) const {
    if (controllerSlots == nullptr || sensorSlots == nullptr || actuatorSlots == nullptr) {
        return false;
    }
    for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
        if (controllerSlots[index].slotId != index + 1
            || !validateControllerSlot(
                controllerSlots[index], sensorSlots, actuatorSlots, values)) {
            return false;
        }
    }
    for (size_t i = 0; i < MaxControllerSlotCount; ++i) {
        const auto& slot = controllerSlots[i];
        if (!slot.enabled || slot.implementation != ControllerImplementation::Selector) continue;
        const auto sourceId = slot.implementationConfiguration.selector.automaticControllerId;
        if (sourceId == 0 || sourceId > MaxControllerSlotCount || sourceId == slot.slotId) return false;
        const auto& source = controllerSlots[sourceId - 1];
        if (!source.enabled || source.implementation != ControllerImplementation::Threshold
            || !source.implementationConfiguration.threshold.decisionOnly) return false;
    }
    for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
        if (!controllerSlots[index].enabled) continue;
        for (size_t other = 0; other < index; ++other) {
            if (controllerSlots[index].implementation==ControllerImplementation::RainDetector
                && controllerSlots[other].enabled && controllerSlots[other].implementation==ControllerImplementation::RainDetector
                && controllerSlots[index].implementationConfiguration.rainDetector.sourceSensorId
                    ==controllerSlots[other].implementationConfiguration.rainDetector.sourceSensorId) return false;
            if (controllerSlots[other].enabled && controllerTargetsSameActuator(
                controllerSlots[index], controllerSlots[other], actuatorSlots, actuatorResolver_)) return false;
        }
    }
    return true;
}

bool ConfigurationService::validateHardwareOccupancy(
    const SensorSlotConfiguration* sensorSlots,
    const ActuatorSlotConfiguration* actuatorSlots,
    const DisplayConfiguration* display) const {
    HardwareResourceClaim claims[MaxSensorSlotCount + MaxActuatorSlotCount + 4];
    bool dacBroadcastClaimed[2]={false,false};
    size_t claimIndex = 0;
    for (size_t index = 0; index < MaxSensorSlotCount; ++index) {
        claims[claimIndex].active = sensorSlots[index].enabled
            && sensorSlots[index].implementation != SensorImplementation::None;
        claims[claimIndex].assignment = sensorSlots[index].hardware;
        ++claimIndex;
    }
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        claims[claimIndex].active = actuatorSlots[index].enabled
            && actuatorSlots[index].implementation != ActuatorImplementation::None;
        claims[claimIndex].assignment = actuatorSlots[index].hardware;
        ++claimIndex;
        if(actuatorSlots[index].enabled && actuatorSlots[index].implementation==ActuatorImplementation::Dac7571) {
            const auto bus=static_cast<unsigned>(actuatorSlots[index].hardware.i2c.bus);
            if(bus>1)return false;
            if(!dacBroadcastClaimed[bus]) {
                // The DAC ACKs 0x48 as well. A different device's writes there
                // could change the heater, so reserve that address per bus.
                claims[claimIndex++]={true,HardwareResourceAssignment::i2cResource(
                    I2CResource(static_cast<I2CBus>(bus),0x48))};
                dacBroadcastClaimed[bus]=true;
            }
        }
    }
    const auto& displays = display == nullptr ? configuration_.display : *display;
    for (size_t index = 0; index < 2; ++index) {
        const auto& hardware = displays.output(index);
        claims[claimIndex++] = HardwareResourceClaim(hardware.enabled,
            HardwareResourceAssignment::i2cResource(I2CResource(hardware.bus, hardware.address)));
    }
    if (moduleOwnsHardware_ && !loadingConfiguration_) {
        for (size_t index = 0; index < claimIndex; ++index)
            if (claims[index].active && moduleOwnsHardware_(claims[index].assignment)) return false;
    }
    return validateExclusiveHardwareResourceOccupancy(claims, claimIndex);
}

bool ConfigurationService::persistSensorSlot(const SensorSlotConfiguration& slot) {
    const SensorImplementationMetadata* metadata = SensorImplementationRegistry::find(slot.implementation);
    if (metadata == nullptr) return false;
    const SensorId id = slot.slotId;
    if (slot.implementation == SensorImplementation::SCT013) {
        const auto& c = slot.implementationConfiguration.sct013;
        if (!(persistFloat(sensorKey(id, "ratedA").c_str(), c.ratedA)
              && persistUInt(sensorKey(id, "ratedMv").c_str(), c.ratedMv)
              && persistFloat(sensorKey(id, "cal").c_str(), c.cal)
              && persistUInt(sensorKey(id, "filterHz").c_str(), c.filterHz)
              && persistUInt(sensorKey(id, "offMa").c_str(), c.offMa)
              && persistUInt(sensorKey(id, "onMa").c_str(), c.onMa))) return false;
    }
    if (slot.implementation == SensorImplementation::CisternVolume) {
        const auto& c = slot.cistern;
        if (!persistUInt(sensorKey(id, "cisSrc").c_str(), c.source)
            || !persistFloat(sensorKey(id, "cisEMv").c_str(), c.emptyMv)
            || !persistFloat(sensorKey(id, "cisFMv").c_str(), c.fullMv)
            || !persistFloat(sensorKey(id, "cisEL").c_str(), c.emptyLitres)
            || !persistFloat(sensorKey(id, "cisFL").c_str(), c.fullLitres)) return false;
    }
    if (slot.implementation == SensorImplementation::Ads1115
        && (!persistUInt(sensorKey(id, "adcChan").c_str(), slot.ads1115.channel)
            || !persistUInt(sensorKey(id, "adcMod").c_str(), static_cast<uint32_t>(slot.ads1115.module)))) return false;
    return persistUInt(sensorKey(id, "id").c_str(), id)
        && persistUInt(sensorKey(id, "en").c_str(), slot.enabled ? 1 : 0)
        && persistUInt(sensorKey(id,"diag").c_str(),slot.extendedDiagnostics ? 1 : 0)
        && persistUInt(sensorKey(id, "probe").c_str(), static_cast<uint32_t>(slot.probeSupply))
        && persistString(sensorKey(id, "name").c_str(), slot.name)
        && persistString(sensorKey(id, "impl").c_str(), metadata->stableId)
        && persistUInt(sensorKey(id, "mode").c_str(),
            slot.schedule.acquisitionMode == AcquisitionMode::Periodic ? 1 : 0)
        && persistUInt(sensorKey(id, "int").c_str(), slot.schedule.sampleIntervalMs)
        && persistUInt(sensorKey(id, "gpio").c_str(),
            slot.hardware.kind == HardwareResourceKind::GPIO ? slot.hardware.gpio.number : 0)
        && persistUInt(sensorKey(id, "i2caddr").c_str(),
            slot.hardware.kind == HardwareResourceKind::I2C ? slot.hardware.i2c.address : 0x76)
        && persistUInt(sensorKey(id, "i2cbus").c_str(),
            slot.hardware.kind == HardwareResourceKind::I2C
                ? static_cast<uint32_t>(slot.hardware.i2c.bus)
                : static_cast<uint32_t>(I2CBus::I2C0))
        && persistFloat(sensorKey(id, "rgmm").c_str(),
            slot.implementationConfiguration.rainGauge.millimetersPerTip)
        && persistUInt(sensorKey(id, "rgdeb").c_str(),
            slot.implementationConfiguration.rainGauge.debounceMs);
}

bool ConfigurationService::setSensorSlotConfiguration(const SensorSlotConfiguration& slot) {
    return saveSensorSlotWithStatus(slot).status == SensorSlotSaveStatus::Saved;
}

SensorSlotSaveOutcome ConfigurationService::saveSensorSlotWithStatus(
    const SensorSlotConfiguration& slot) {
    const SensorSlotSaveOutcome invalid{SensorSlotSaveStatus::InvalidConfiguration, InvalidControllerId};
    if (!isValidSensorId(slot.slotId) || slot.slotId > MaxSensorSlotCount) return invalid;
    SensorSlotConfiguration candidate[MaxSensorSlotCount];
    for (size_t index = 0; index < MaxSensorSlotCount; ++index) {
        candidate[index] = configuration_.sensorSlots[index];
    }
    candidate[slot.slotId - 1] = slot;
    if (!validPressureReduction(configuration_.pressureReduction, candidate)) {
        return {SensorSlotSaveStatus::PressureTemperatureSource, InvalidControllerId};
    }
    if (!validateSensorSlots(candidate)
        || !validateHardwareOccupancy(candidate, configuration_.actuatorSlots)) return invalid;
    if (!validateControllerSlots(
            configuration_.controllerSlots, candidate, configuration_.actuatorSlots)) {
        for (const auto& controller : configuration_.controllerSlots) {
            if (!validateControllerSlot(controller, candidate, configuration_.actuatorSlots)) {
                return {SensorSlotSaveStatus::ControllerDependency, controller.slotId};
            }
        }
        return invalid;
    }
    if (!persistSensorSlot(slot)) {
        return {SensorSlotSaveStatus::StorageFailure, InvalidControllerId};
    }
    configuration_.sensorSlots[slot.slotId - 1] = slot;
    return {SensorSlotSaveStatus::Saved, InvalidControllerId};
}

bool ConfigurationService::persistActuatorSlot(const ActuatorSlotConfiguration& slot) {
    const ActuatorImplementationMetadata* metadata =
        ActuatorImplementationRegistry::find(slot.implementation);
    if (metadata == nullptr) return false;
    const ActuatorId id = slot.slotId;
    return persistUInt(actuatorKey(id, "id").c_str(), id)
        && persistUInt(actuatorKey(id, "en").c_str(), slot.enabled ? 1 : 0)
        && persistUInt(actuatorKey(id,"diag").c_str(),slot.extendedDiagnostics ? 1 : 0)
        && persistString(actuatorKey(id, "name").c_str(), slot.name)
        && persistString(actuatorKey(id, "impl").c_str(), metadata->stableId)
        && persistUInt(actuatorKey(id, "mkind").c_str(),
            validModuleActuatorReference(slot.moduleTarget) ? 1 : 0)
        && persistString(actuatorKey(id, "muuid").c_str(),
            bytesHex(slot.moduleTarget.moduleInstanceFingerprint, 8))
        && persistString(actuatorKey(id, "mdev").c_str(),
            bytesHex(slot.moduleTarget.deviceIdHash, 4))
        && persistUInt(actuatorKey(id, "gpio").c_str(),
            slot.hardware.kind == HardwareResourceKind::GPIO ? slot.hardware.gpio.number : 0)
        && persistUInt(actuatorKey(id,"bus").c_str(),static_cast<unsigned>(slot.hardware.i2c.bus))
        && persistUInt(actuatorKey(id,"addr").c_str(),slot.hardware.i2c.address);
}

bool ConfigurationService::setActuatorSlotConfiguration(
    const ActuatorSlotConfiguration& slot) {
    if (!isValidActuatorId(slot.slotId) || slot.slotId > MaxActuatorSlotCount) return false;
    ActuatorSlotConfiguration candidate[MaxActuatorSlotCount];
    for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
        candidate[index] = configuration_.actuatorSlots[index];
    }
    candidate[slot.slotId - 1] = slot;
    if (!validateActuatorSlots(candidate)
        || !validateHardwareOccupancy(configuration_.sensorSlots, candidate)
        || !validateControllerSlots(
            configuration_.controllerSlots, configuration_.sensorSlots, candidate)
        || !persistActuatorSlot(slot)) return false;
    configuration_.actuatorSlots[slot.slotId - 1] = slot;
    return true;
}

bool ConfigurationService::persistControllerSlot(
    const ControllerSlotConfiguration& slot) {
    const ControllerImplementationMetadata* metadata =
        ControllerImplementationRegistry::find(slot.implementation);
    if (metadata == nullptr) return false;
    const ControllerId id = slot.slotId;
    const BlinkControllerConfiguration& blink = slot.implementationConfiguration.blink;
    const ThresholdControllerConfiguration& threshold =
        slot.implementationConfiguration.threshold;
    const auto persistModuleTarget = [this, id](
        const char* prefix, const ModuleActuatorReference& target) {
        const bool configured = validModuleActuatorReference(target);
        return persistUInt(controllerKey(id, (String(prefix) + "kind").c_str()).c_str(),
                configured ? 1 : 0)
            && persistString(controllerKey(id, (String(prefix) + "uuid").c_str()).c_str(),
                configured ? bytesHex(target.moduleInstanceFingerprint,
                    sizeof(target.moduleInstanceFingerprint)) : String())
            && persistString(controllerKey(id, (String(prefix) + "dev").c_str()).c_str(),
                configured ? bytesHex(target.deviceIdHash,
                    sizeof(target.deviceIdHash)) : String());
    };
    const auto& rain = slot.implementationConfiguration.rainDetector;
    if (slot.implementation == ControllerImplementation::RainDetector
        || slot.implementation == ControllerImplementation::None) {
        if (!persistUInt(controllerKey(id,"rclim").c_str(),rain.climateSensorId)
            || !persistFloat(controllerKey(id,"rdon").c_str(),rain.dewOnC)
            || !persistFloat(controllerKey(id,"rdoff").c_str(),rain.dewOffC)
            || !persistUInt(controllerKey(id,"rtemp").c_str(),rain.temperatureSource.sensorId)
            || !persistUInt(controllerKey(id,"rhum").c_str(),rain.humiditySource.sensorId)
            || !persistUInt(controllerKey(id,"rsrc").c_str(),rain.sourceSensorId)
            || !persistUInt(controllerKey(id,"ract").c_str(),rain.targetActuatorId)
            || !persistUInt(controllerKey(id,"redge").c_str(),rain.policy.edgeMs)
            || !persistUInt(controllerKey(id,"rdrop").c_str(),rain.policy.dropHz)
            || !persistUInt(controllerKey(id,"rrel").c_str(),rain.policy.dropPermille)
            || !persistUInt(controllerKey(id,"rend").c_str(),rain.policy.endSeconds)
            || !persistUInt(controllerKey(id,"rdry").c_str(),rain.policy.dryHz)
            || !persistUInt(controllerKey(id,"rhyst").c_str(),rain.policy.hysteresisHz)
            || !persistUInt(controllerKey(id,"rconf").c_str(),rain.policy.drySeconds)) return false;
    }
    return persistUInt(controllerKey(id, "id").c_str(), id)
        && persistUInt(controllerKey(id, "en").c_str(), slot.enabled ? 1 : 0)
        && persistUInt(controllerKey(id,"diag").c_str(),slot.extendedDiagnostics ? 1 : 0)
        && persistString(controllerKey(id, "name").c_str(), slot.name)
        && persistString(controllerKey(id, "impl").c_str(), metadata->stableId)
        && persistUInt(controllerKey(id, "act").c_str(), blink.targetActuatorId)
        && persistModuleTarget("m", slot.moduleTarget)
        && persistUInt(controllerKey(id, "onms").c_str(), blink.onDurationMs)
        && persistUInt(controllerKey(id, "offms").c_str(), blink.offDurationMs)
        && persistUInt(controllerKey(id, "src").c_str(), threshold.source.sensorId)
        && persistString(controllerKey(id, "type").c_str(),
            measurementTypeStableId(threshold.source.measurementType))
        && persistUInt(controllerKey(id, "tact").c_str(), threshold.targetActuatorId)
        && persistFloat(controllerKey(id, "on").c_str(), threshold.onThreshold)
        && persistFloat(controllerKey(id, "off").c_str(), threshold.offThreshold)
        && persistUInt(controllerKey(id, "tdir").c_str(),
            static_cast<uint32_t>(threshold.direction))
        && persistUInt(controllerKey(id, "age").c_str(),
            threshold.maxMeasurementAgeMs)
        && persistUInt(controllerKey(id, "decOnly").c_str(), threshold.decisionOnly ? 1 : 0)
        && persistUInt(controllerKey(id, "selmode").c_str(), slot.implementationConfiguration.selector.modeValueId)
        && persistUInt(controllerKey(id, "selsrc").c_str(), slot.implementationConfiguration.selector.automaticControllerId)
        && persistUInt(controllerKey(id, "selact").c_str(), slot.implementationConfiguration.selector.targetActuatorId)
        && persistString(controllerKey(id, "selauto").c_str(), slot.implementationConfiguration.selector.automaticCode)
        && persistString(controllerKey(id, "selon").c_str(), slot.implementationConfiguration.selector.onCode)
        && persistString(controllerKey(id, "seloff").c_str(), slot.implementationConfiguration.selector.offCode);
}

bool ConfigurationService::setControllerSlotConfiguration(
    const ControllerSlotConfiguration& slot) {
    if (!isValidControllerId(slot.slotId) || slot.slotId > MaxControllerSlotCount) {
        return false;
    }
    ControllerSlotConfiguration candidate[MaxControllerSlotCount];
    for (size_t index = 0; index < MaxControllerSlotCount; ++index) {
        candidate[index] = configuration_.controllerSlots[index];
    }
    candidate[slot.slotId - 1] = slot;
    if (!validateControllerSlots(
            candidate, configuration_.sensorSlots, configuration_.actuatorSlots)
        || !persistControllerSlot(slot)) {
        return false;
    }
    configuration_.controllerSlots[slot.slotId - 1] = slot;
    return true;
}

bool ConfigurationService::setNetworkLoggingConfiguration(const NetworkLoggingConfiguration& requested) {
    if(!validNetworkLogging(requested)||!persistString("udpLog",encodeNetworkLogging(requested)))return false;
    configuration_.networkLogging=requested;return true;
}

bool ConfigurationService::setDisplayConfiguration(const DisplayConfiguration& display) {
    String encoded;
    if (!encodeDisplayConfiguration(display, encoded)
        || !validateHardwareOccupancy(configuration_.sensorSlots, configuration_.actuatorSlots, &display)) return false;
    ensurePreferencesStarted();
    if (storage_.preferences().putBytes("display_page4", encoded.c_str(), encoded.length()) != encoded.length()) return false;
    configuration_.display = display;
    configuration_.display.configured = true;
    return true;
}

void ConfigurationService::loadValues() {
    if (!storage_.preferences().isKey("enum_values1")) return;
    const size_t length = storage_.preferences().getBytesLength("enum_values1");
    if (length == 0 || length > MaxValueRecordLength) return;
    std::vector<char> bytes(length + 1, 0);
    if (storage_.preferences().getBytes("enum_values1", bytes.data(), length) != length
        || strlen(bytes.data()) != length) return;
    ValueConfiguration loaded;
    if (decodeValueConfiguration(String(bytes.data()), loaded)) configuration_.values = loaded;
}

bool ConfigurationService::persistValues(const ValueConfiguration& values) {
    String encoded;
    if (!encodeValueConfiguration(values, encoded)) return false;
    ensurePreferencesStarted();
    if (storage_.preferences().putBytes("enum_values1", encoded.c_str(), encoded.length()) != encoded.length()) return false;
    configuration_.values = values;
    return true;
}

bool ConfigurationService::setEnumValueDefinitions(const std::vector<EnumValueConfiguration>& definitions) {
    if (definitions.size() > MaxEnumValueCount) return false;
    ValueConfiguration candidate;
    for (const auto& definition : definitions) {
        if (!validEnumValueConfiguration(definition)) return false;
        StoredEnumValue value;
        value.definition = definition;
        if (definition.restartPolicy == ValueRestartPolicy::RestoreLastValue) {
            for (const auto& old : configuration_.values) {
                if (old.definition.id != definition.id) continue;
                for (const auto& option : definition.options)
                    if (option.code == old.savedCode) value.savedCode = old.savedCode;
            }
        }
        candidate.push_back(value);
    }
    // Enabled Selectors must retain all configured mode choices.
    for (const auto& slot : configuration_.controllerSlots) {
        if (!slot.enabled || slot.implementation != ControllerImplementation::Selector) continue;
        bool found = false;
        for (const auto& value : candidate)
            if (validSelectorMapping(slot.implementationConfiguration.selector, value.definition)) found = true;
        if (!found) return false;
    }
    return persistValues(candidate);
}

bool ConfigurationService::saveEnumValueCode(ValueId id, const String& code) {
    if (code.length() == 0) return false;
    ValueConfiguration candidate = configuration_.values;
    for (auto& value : candidate) {
        if (value.definition.id != id) continue;
        if (value.definition.restartPolicy != ValueRestartPolicy::RestoreLastValue) return false;
        if (value.savedCode == code) return true;
        value.savedCode = code;
        return persistValues(candidate);
    }
    return false;
}

bool ConfigurationService::validateRestore(const Configuration& c) const {
    return validPressureReduction(c.pressureReduction, c.sensorSlots) && validGeoPosition(c.geoPosition) && validateDeviceName(c.device.name) && validateNetworkConfiguration(c.network)
        && validateMqttServer(c.mqtt.server) && validateMqttPort(c.mqtt.port)
        && validateMqttUsername(c.mqtt.username) && validateMqttPassword(c.mqtt.password)
        && validateTimezone(c.time.timezone) && validateNtpServer(c.time.ntpServer1)
        && validateNtpServer(c.time.ntpServer2)
        && static_cast<unsigned>(c.locale.locale) <= static_cast<unsigned>(Locale::EnglishUnitedStates)
        && supportsPresentationUnit(MeasurementType::Temperature, c.presentation.temperature)
        && supportsPresentationUnit(MeasurementType::AtmosphericPressure, c.presentation.atmosphericPressure)
        && supportsPresentationUnit(MeasurementType::SolarCellTemperature, c.presentation.solarCellTemperature)
        && supportsPresentationUnit(MeasurementType::RainDetectorFrequency, c.presentation.rainDetectorFrequency)
        && supportsPresentationUnit(MeasurementType::RainDetectorLevel, c.presentation.rainDetectorLevel)
        && validNetworkLogging(c.networkLogging) && validValueConfiguration(c.values) && validateDisplayConfiguration(c.display)
        && validateSensorSlots(c.sensorSlots) && validateActuatorSlots(c.actuatorSlots)
        && validateControllerSlots(c.controllerSlots, c.sensorSlots, c.actuatorSlots, &c.values)
        && validateHardwareOccupancy(c.sensorSlots, c.actuatorSlots, &c.display);
}


BaseSettingsService ConfigurationService::baseSettings() {
    return BaseSettingsService(storage_, configuration_.device, configuration_.network,
        configuration_.time, configuration_.locale, EnvNodeBaseDefaults);
}
void ConfigurationService::ensurePreferencesStarted() { storage_.begin(); }
bool ConfigurationService::persistString(const char* key, const String& value) { return storage_.persistString(key, value); }
bool ConfigurationService::persistUInt(const char* key, uint32_t value) { return storage_.persistUInt(key, value); }
bool ConfigurationService::persistFloat(const char* key, float value) { return storage_.persistFloat(key, value); }
bool ConfigurationService::setDeviceName(const String& deviceName) { return baseSettings().setDeviceName(deviceName); }
bool ConfigurationService::setNetworkConfiguration(
    const NetworkConfiguration& requestedNetwork,
    bool updatePassword) { return baseSettings().setNetworkConfiguration(requestedNetwork, updatePassword); }
bool ConfigurationService::setWifiSSID(const String& ssid) { return baseSettings().setWifiSSID(ssid); }
bool ConfigurationService::setWifiPassword(const String& password) { return baseSettings().setWifiPassword(password); }
bool ConfigurationService::setTimezone(const String& timezone) { return baseSettings().setTimezone(timezone); }
bool ConfigurationService::setNtpServer1(const String& server) { return baseSettings().setNtpServer1(server); }
bool ConfigurationService::setNtpServer2(const String& server) { return baseSettings().setNtpServer2(server); }
bool ConfigurationService::setLocale(Locale locale) { return baseSettings().setLocale(locale); }

bool ConfigurationService::restoreConfiguration(const Configuration& candidate) {
    if (logger_) logger_->info("Configuration restore validating candidate");
    if (!validateRestore(candidate)) return false;
    if (logger_) logger_->info("Configuration restore encoding snapshot");
    std::unique_ptr<uint8_t[]> encoded;
    size_t encodedSize = 0;
    if (!encodeConfigurationRecordBuffer(candidate, encoded, encodedSize)) {
        if (logger_) logger_->warn("Configuration restore snapshot encoding failed; previous configuration retained");
        return false;
    }
    if (logger_) logger_->infof("Configuration restore snapshot encoded bytes=%u", static_cast<unsigned>(encodedSize));
    if (!storage_.replaceSnapshot(encoded.get(), encodedSize, logger_)) return false;
    if (logger_) logger_->info("Configuration restore activating in-memory candidate");
    configuration_ = candidate;
    if (logger_) logger_->info("Configuration restore candidate activated");
    return true;
}
bool ConfigurationService::resetToDefaults() {
    if (!storage_.clearAll()) return false;
    initializeDefaults();
    return true;
}

} // namespace EnvNode
