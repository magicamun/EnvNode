#pragma once

#include <Arduino.h>
#include <cmath>

#include "HardwareResources.h"
#include "Sct013Settings.h"
#include "SensorId.h"
#include "SensorImplementationRegistry.h"
#include "SensorSchedule.h"

namespace EnvNode {

struct SimulatedTemperatureConfiguration {};
struct SimulatedHumidityConfiguration {};
struct SimulatedPressureConfiguration {};

struct AM2302Configuration {
    explicit AM2302Configuration(GpioResource dataGpio = GpioResource())
        : gpio(dataGpio) {
    }

    GpioResource gpio;
};

struct BME280Configuration {
    explicit BME280Configuration(I2CResource i2cResource = I2CResource())
        : i2c(i2cResource) {
    }

    I2CResource i2c;
};

struct SHT4xConfiguration {
    explicit SHT4xConfiguration(I2CResource i2cResource = I2CResource(I2CBus::I2C0, 0x44))
        : i2c(i2cResource) {
    }

    I2CResource i2c;
};

struct SHTC3Configuration {
    explicit SHTC3Configuration(I2CResource i2cResource = I2CResource(I2CBus::I2C0, 0x70))
        : i2c(i2cResource) {
    }

    I2CResource i2c;
};

struct RainGaugeConfiguration {
    RainGaugeConfiguration(
        GpioResource inputGpio = GpioResource(),
        float rainfallMillimetersPerTip = 0.2794F,
        uint32_t softwareDebounceMs = 50)
        : gpio(inputGpio)
        , millimetersPerTip(rainfallMillimetersPerTip)
        , debounceMs(softwareDebounceMs) {
    }

    GpioResource gpio;
    float millimetersPerTip;
    uint32_t debounceMs;
};

struct SensorImplementationConfiguration {
    SimulatedTemperatureConfiguration simulatedTemperature;
    SimulatedHumidityConfiguration simulatedHumidity;
    SimulatedPressureConfiguration simulatedPressure;
    AM2302Configuration am2302;
    BME280Configuration bme280;
    SHT4xConfiguration sht4x;
    SHTC3Configuration shtc3;
    RainGaugeConfiguration rainGauge;
    Sct013Settings sct013;
};

enum class ProbeSupply : uint8_t { Off, SlotA, SlotB };

struct CisternCalibration {
    // Rev. 0.8 has a 150 ohm shunt and a 3.3 V ADC supply.
    static constexpr float MinimumSignalMv = 300.0F;
    static constexpr float MaximumSignalMv = 3300.0F;
    SensorId source = InvalidSensorId;
    float emptyMv = 0.0F;
    float fullMv = 0.0F;
    float emptyLitres = 0.0F;
    float fullLitres = 0.0F;

    bool valid() const {
        return isValidSensorId(source) && emptyMv >= MinimumSignalMv && fullMv <= MaximumSignalMv
            && emptyMv < fullMv && emptyLitres >= 0.0F && emptyLitres < fullLitres
            && std::isfinite(fullLitres);
    }
    bool operator==(const CisternCalibration& other) const {
        return source == other.source && emptyMv == other.emptyMv && fullMv == other.fullMv
            && emptyLitres == other.emptyLitres && fullLitres == other.fullLitres;
    }
};

enum class Ads1115Module : uint8_t { Unbound, SlotA, SlotB };

struct Ads1115Configuration {
    uint8_t channel = 0;
    Ads1115Module module = Ads1115Module::Unbound;

    bool operator==(const Ads1115Configuration& other) const {
        return channel == other.channel && module == other.module;
    }
};

struct SensorSlotConfiguration {
    SensorId slotId = InvalidSensorId;
    bool enabled = false;
    bool extendedDiagnostics = false;
    String name;
    SensorImplementation implementation = SensorImplementation::None;
    SensorSchedule schedule;
    ProbeSupply probeSupply = ProbeSupply::Off;
    Ads1115Configuration ads1115;
    CisternCalibration cistern;
    HardwareResourceAssignment hardware;
    SensorImplementationConfiguration implementationConfiguration;

    Ads1115Module ads1115Module() const {
        if (ads1115.module != Ads1115Module::Unbound) return ads1115.module;
        // A powered Hydro slot saved by an older build already identifies its module.
        if (probeSupply == ProbeSupply::SlotA) return Ads1115Module::SlotA;
        if (probeSupply == ProbeSupply::SlotB) return Ads1115Module::SlotB;
        return Ads1115Module::Unbound;
    }
};

constexpr size_t MaxSensorSlotCount = 16;
constexpr size_t MaxSensorSlotNameLength = 32;

} // namespace EnvNode
