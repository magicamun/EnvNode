#include "SensorImplementationRegistry.h"

#include <cstring>

namespace EnvNode {
namespace {

constexpr size_t ImplementationCount = static_cast<size_t>(SensorImplementation::CisternVolume) + 1;

const SensorImplementationMetadata* implementations() {
    static const SensorImplementationMetadata registeredImplementations[ImplementationCount] = {
        {SensorImplementation::None, "none", "None",
            SensorProvenance::Simulated, {MeasurementType::Unknown, MeasurementType::Unknown, MeasurementType::Unknown}, 0,
            HardwareInterfaceKind::Simulation, GpioCapability::None, "No runtime sensor", SensorSchedule::eventOnly(false),
            "No implementation-specific configuration"},
        {SensorImplementation::SimulatedTemperature, "simulated_temperature", "Simulated Temperature",
            SensorProvenance::Simulated, {MeasurementType::Temperature, MeasurementType::Unknown, MeasurementType::Unknown}, 1,
            HardwareInterfaceKind::Simulation, GpioCapability::None, "Firmware simulation", SensorSchedule::periodic(5000),
            "No implementation-specific configuration"},
        {SensorImplementation::SimulatedHumidity, "simulated_humidity", "Simulated Humidity",
            SensorProvenance::Simulated, {MeasurementType::RelativeHumidity, MeasurementType::Unknown, MeasurementType::Unknown}, 1,
            HardwareInterfaceKind::Simulation, GpioCapability::None, "Firmware simulation", SensorSchedule::periodic(5000),
            "No implementation-specific configuration"},
        {SensorImplementation::SimulatedPressure, "simulated_pressure", "Simulated Pressure",
            SensorProvenance::Simulated, {MeasurementType::AtmosphericPressure, MeasurementType::Temperature, MeasurementType::SeaLevelPressure}, 3,
            HardwareInterfaceKind::Simulation, GpioCapability::None, "Firmware simulation", SensorSchedule::periodic(10000),
            "No implementation-specific configuration"},
        {SensorImplementation::AM2302, "am2302", "AM2302 / DHT22",
            SensorProvenance::Physical, {MeasurementType::Temperature, MeasurementType::RelativeHumidity, MeasurementType::DewPoint, MeasurementType::AbsoluteHumidity}, 4,
            HardwareInterfaceKind::GPIO, GpioCapability::DigitalInput | GpioCapability::DigitalOutput | GpioCapability::InternalPullup, "Custom single-wire protocol", SensorSchedule::periodic(5000),
            "AM2302Configuration: GPIO resource"},
        {SensorImplementation::RainGauge, "rain_gauge", "Rain Gauge",
            SensorProvenance::Physical, {MeasurementType::RainGaugeTip, MeasurementType::RainfallIncrement, MeasurementType::Unknown}, 2,
            HardwareInterfaceKind::GPIO, GpioCapability::DigitalInput | GpioCapability::Interrupt | GpioCapability::InternalPullup, "Digital interrupt", SensorSchedule::eventOnly(true),
            "RainGaugeConfiguration: GPIO, millimetres per tip, debounce"},
        {SensorImplementation::BME280, "bme280", "BME280",
            SensorProvenance::Physical, {MeasurementType::Temperature, MeasurementType::RelativeHumidity, MeasurementType::AtmosphericPressure, MeasurementType::SeaLevelPressure, MeasurementType::DewPoint, MeasurementType::AbsoluteHumidity}, 6,
            HardwareInterfaceKind::I2C, GpioCapability::None, "I2C", SensorSchedule::periodic(5000),
            "BME280Configuration: I2C bus and address"},
        {SensorImplementation::SHT4x, "sht4x", "SHT4x",
            SensorProvenance::Physical, {MeasurementType::Temperature, MeasurementType::RelativeHumidity, MeasurementType::DewPoint, MeasurementType::AbsoluteHumidity}, 4,
            HardwareInterfaceKind::I2C, GpioCapability::None, "I2C", SensorSchedule::periodic(5000),
            "SHT4xConfiguration: I2C bus and address"},
        {SensorImplementation::SHTC3, "shtc3", "SHTC3",
            SensorProvenance::Physical, {MeasurementType::Temperature, MeasurementType::RelativeHumidity, MeasurementType::DewPoint, MeasurementType::AbsoluteHumidity}, 4,
            HardwareInterfaceKind::I2C, GpioCapability::None, "I2C", SensorSchedule::periodic(5000),
            "SHTC3Configuration: I2C bus and fixed address 0x70"},
        {SensorImplementation::SolarPosition, "solar_position", "Solar Position",
            SensorProvenance::Calculated, {MeasurementType::SolarAzimuth, MeasurementType::SolarElevation}, 2,
            HardwareInterfaceKind::Calculated, GpioCapability::None, "Location and UTC", SensorSchedule::periodic(60000),
            "Uses configured latitude/longitude and synchronized UTC; no hardware"},
        {SensorImplementation::RainDetector, "rain_detector", "RainDetector (frequency)",
            SensorProvenance::Physical, {MeasurementType::RainDetectorFrequency}, 1,
            HardwareInterfaceKind::GPIO, GpioCapability::DigitalInput, "PCNT frequency input", SensorSchedule::periodic(5000),
            "GPIO frequency input; 250-ms local acquisition independent of publication interval"},
        {SensorImplementation::SCT013, "sct013", "SCT013 AC RMS",
            SensorProvenance::Physical, {MeasurementType::ElectricCurrent}, 1,
            HardwareInterfaceKind::ADC, GpioCapability::AnalogInput | GpioCapability::SctInput, "ADC1 voltage output SCT013Head",
            SensorSchedule::periodic(5000), "Rated current and voltage, calibration, filter and gate"},
        {SensorImplementation::Ads1115, "ads1115", "ADS1115",
            SensorProvenance::Physical, {MeasurementType::InputVoltage}, 1,
            HardwareInterfaceKind::I2C, GpioCapability::None, "AIN0–AIN3 to GND, +/-4.096 V, 128 SPS",
            SensorSchedule::periodic(1000), "I2C bus, address 0x48-0x4B, channel or module profile, optional probe supply"},
        {SensorImplementation::CisternVolume, "cistern_volume", "Cistern volume",
            SensorProvenance::Calculated, {MeasurementType::TankVolume, MeasurementType::TankFillPercent}, 2,
            HardwareInterfaceKind::Calculated, GpioCapability::None, "Linear calibration from ADS1115 input voltage",
            SensorSchedule::periodic(1000), "ADS1115 sensor slot, empty/full voltage and volume"},
    };
    return registeredImplementations;
}

} // namespace

size_t SensorImplementationRegistry::count() {
    return ImplementationCount;
}

const SensorImplementationMetadata* SensorImplementationRegistry::at(size_t index) {
    return index < count() ? &implementations()[index] : nullptr;
}

const SensorImplementationMetadata* SensorImplementationRegistry::find(
    SensorImplementation implementation) {
    const SensorImplementationMetadata* registeredImplementations = implementations();
    for (size_t index = 0; index < count(); ++index) {
        if (registeredImplementations[index].implementation == implementation) {
            return &registeredImplementations[index];
        }
    }
    return nullptr;
}

const SensorImplementationMetadata* SensorImplementationRegistry::findByStableId(
    const char* stableId) {
    if (stableId == nullptr) return nullptr;
    const SensorImplementationMetadata* registeredImplementations = implementations();
    for (size_t index = 0; index < count(); ++index) {
        if (strcmp(registeredImplementations[index].stableId, stableId) == 0) {
            return &registeredImplementations[index];
        }
    }
    return nullptr;
}

} // namespace EnvNode
