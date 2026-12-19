#include "BoardProfile.h"
#include "SensorFactory.h"

#include <new>

#include "SensorImplementationRegistry.h"

namespace EnvNode {

SensorFactory::SensorFactory(IMonotonicClock& monotonicClock,
    I2CBusManager& i2cBusManager, ILogger& logger,
    const IConfigurationService* configuration, const ITimeService* time,
    const IMeasurementResolver* measurements, const ModuleDiscoveryService* modules)
    : monotonicClock_(monotonicClock)
    , i2cBusManager_(i2cBusManager)
    , logger_(logger), configuration_(configuration), time_(time), measurements_(measurements), modules_(modules) {
    for (size_t index = 0; index < MaxSensorSlotCount; ++index) {
        constructed_[index] = SensorImplementation::None;
    }
}

SensorFactory::~SensorFactory() {
    destroyAll();
}

ISensor* SensorFactory::create(
    size_t storageIndex,
    const SensorSlotConfiguration& slot,
    SensorFactoryResult& result) {
    if (storageIndex >= MaxSensorSlotCount) {
        result = SensorFactoryResult::InvalidStorageIndex;
        return nullptr;
    }
    if (constructed_[storageIndex] != SensorImplementation::None) {
        result = SensorFactoryResult::StorageOccupied;
        return nullptr;
    }
    if (!slot.enabled || slot.implementation == SensorImplementation::None) {
        result = SensorFactoryResult::NoRuntimeSensor;
        return nullptr;
    }
    const SensorImplementationMetadata* metadata =
        SensorImplementationRegistry::find(slot.implementation);
    if (metadata == nullptr) {
        result = SensorFactoryResult::UnknownImplementation;
        return nullptr;
    }
    if (!sensorDriverAvailable(slot.implementation)) {
        logger_.warnf("Sensor slot %u (%s) skipped: driver unavailable",
            static_cast<unsigned>(slot.slotId), metadata->stableId);
        result = SensorFactoryResult::DriverUnavailable;
        return nullptr;
    }
    if (BoardCapabilities::current().validate(metadata->interfaceKind, slot.hardware,
            metadata->requiredGpioCapabilities)
        != HardwareResourceValidationResult::Valid) {
        result = SensorFactoryResult::InvalidResource;
        return nullptr;
    }
    if ((slot.implementation == SensorImplementation::AM2302
            || slot.implementation == SensorImplementation::RainGauge)
        && (slot.hardware.kind != HardwareResourceKind::GPIO
            || (slot.implementation == SensorImplementation::AM2302
                ? slot.implementationConfiguration.am2302.gpio.number
                : slot.implementationConfiguration.rainGauge.gpio.number) != slot.hardware.gpio.number)) {
        result = SensorFactoryResult::InvalidResource;
        return nullptr;
    }
    if ((slot.implementation == SensorImplementation::BME280
            || slot.implementation == SensorImplementation::SHT4x
            || slot.implementation == SensorImplementation::SHTC3)
        && (slot.hardware.kind != HardwareResourceKind::I2C
            || (slot.implementation == SensorImplementation::BME280
                    ? slot.implementationConfiguration.bme280.i2c.bus
                    : slot.implementation == SensorImplementation::SHT4x
                        ? slot.implementationConfiguration.sht4x.i2c.bus
                        : slot.implementationConfiguration.shtc3.i2c.bus) != slot.hardware.i2c.bus
            || (slot.implementation == SensorImplementation::BME280
                    ? slot.implementationConfiguration.bme280.i2c.address
                    : slot.implementation == SensorImplementation::SHT4x
                        ? slot.implementationConfiguration.sht4x.i2c.address
                        : slot.implementationConfiguration.shtc3.i2c.address) != slot.hardware.i2c.address)) {
        result = SensorFactoryResult::InvalidResource;
        return nullptr;
    }

    // Reserve bounded storage only after the scheduler has started.
    if (!storage_) storage_.reset(new (std::nothrow) SensorStorage[MaxSensorSlotCount]);
    if (!storage_) { result = SensorFactoryResult::StorageUnavailable; return nullptr; }
    void* target = &storage_[storageIndex];
    ISensor* sensor = nullptr;
    switch (slot.implementation) {
        case SensorImplementation::CisternVolume: {
            const auto& calibration = slot.cistern;
            if (!measurements_ || !configuration_ || !calibration.valid() || calibration.source > MaxSensorSlotCount) {
                result = SensorFactoryResult::InvalidResource;
                return nullptr;
            }
            const auto& source = configuration_->getConfiguration().sensorSlots[calibration.source - 1];
            if (source.implementation != SensorImplementation::Ads1115) {
                result = SensorFactoryResult::InvalidResource;
                return nullptr;
            }
            sensor = new (target) CisternVolumeSensor(slot.slotId, calibration, *measurements_,
                monotonicClock_, source.schedule.sampleIntervalMs);
            break;
        }
        case SensorImplementation::SolarPosition:
            if (!configuration_ || !time_) { result = SensorFactoryResult::InvalidResource; return nullptr; }
            sensor = new (target) SolarPositionSensor(slot.slotId, *configuration_, *time_);
            break;
        case SensorImplementation::SimulatedTemperature:
            sensor = new (target) SimulatedTemperatureSensor(slot.slotId, monotonicClock_);
            break;
        case SensorImplementation::SimulatedHumidity:
            sensor = new (target) SimulatedHumiditySensor(slot.slotId, monotonicClock_);
            break;
        case SensorImplementation::SimulatedPressure:
            sensor = new (target) SimulatedPressureSensor(slot.slotId, monotonicClock_);
            break;
        case SensorImplementation::AM2302:
            sensor = new (target) AM2302Sensor(
                slot.slotId,
                slot.implementationConfiguration.am2302.gpio.number,
                monotonicClock_,
                logger_);
            break;
#if ENVNODE_SCT_MODE != ENVNODE_SCT_OFF
        case SensorImplementation::SCT013: {
            if (!slot.implementationConfiguration.sct013.valid() ||
                !supportsSctPort(slot.hardware.gpio.number)) {
                result = SensorFactoryResult::InvalidResource; return nullptr;
            }
            sensor = &(new (target) SctInstance(slot,monotonicClock_))->sensor;
            break;
        }
#endif
#if ENVNODE_RAIN_FREQUENCY_AVAILABLE
        case SensorImplementation::RainDetector: {
            auto* instance = new (target) RainDetectorInstance(slot.slotId, slot.hardware.gpio.number, monotonicClock_);
            sensor = &instance->sensor;
            break;
        }
#endif
        case SensorImplementation::RainGauge:
            sensor = new (target) RainGaugeSensor(
                slot.slotId,
                slot.implementationConfiguration.rainGauge,
                logger_);
            break;
        case SensorImplementation::BME280:
            sensor = new (target) BME280Sensor(
                slot.slotId,
                slot.implementationConfiguration.bme280.i2c,
                i2cBusManager_,
                logger_);
            break;
        case SensorImplementation::SHT4x:
            sensor = new (target) SHT4xSensor(
                slot.slotId, slot.implementationConfiguration.sht4x.i2c,
                i2cBusManager_, logger_);
            break;
        case SensorImplementation::Ads1115: {
            if (slot.hardware.i2c.address < 0x48 || slot.hardware.i2c.address > 0x4B) {
                result = SensorFactoryResult::InvalidResource; return nullptr;
            }
            const auto binding = slot.ads1115Module();
            uint8_t channel = slot.ads1115.channel;
            if (binding != Ads1115Module::Unbound) {
                const auto physicalSlot = binding == Ads1115Module::SlotA ? ModuleSlot::A : ModuleSlot::B;
                if (!modules_ || !modules_->ads1115Channel(physicalSlot, channel))
                    channel = DescriptorDevice::NoAds1115Channel;
            }
            sensor = new (target) Ads1115Sensor(slot.slotId, slot.hardware.i2c, i2cBusManager_,
                monotonicClock_, diagnosticRecorder(), channel);
            break;
        }
        case SensorImplementation::SHTC3:
            sensor = new (target) SHTC3Sensor(
                slot.slotId, slot.implementationConfiguration.shtc3.i2c,
                i2cBusManager_, logger_);
            break;
        case SensorImplementation::None:
        default:
            result = SensorFactoryResult::UnknownImplementation;
            return nullptr;
    }
    constructed_[storageIndex] = slot.implementation;
    result = SensorFactoryResult::Created;
    return sensor;
}

void SensorFactory::destroy(size_t storageIndex) {
    if (!storage_) return;
    void* target = &storage_[storageIndex];
    switch (constructed_[storageIndex]) {
        case SensorImplementation::SolarPosition:
            static_cast<SolarPositionSensor*>(target)->~SolarPositionSensor();
            break;
        case SensorImplementation::CisternVolume:
            static_cast<CisternVolumeSensor*>(target)->~CisternVolumeSensor();
            break;
        case SensorImplementation::SimulatedTemperature:
            static_cast<SimulatedTemperatureSensor*>(target)->~SimulatedTemperatureSensor();
            break;
        case SensorImplementation::SimulatedHumidity:
            static_cast<SimulatedHumiditySensor*>(target)->~SimulatedHumiditySensor();
            break;
        case SensorImplementation::SimulatedPressure:
            static_cast<SimulatedPressureSensor*>(target)->~SimulatedPressureSensor();
            break;
        case SensorImplementation::AM2302:
            static_cast<AM2302Sensor*>(target)->~AM2302Sensor();
            break;
#if ENVNODE_SCT_MODE != ENVNODE_SCT_OFF
        case SensorImplementation::SCT013:
            static_cast<SctInstance*>(target)->~SctInstance();
            break;
#endif
#if ENVNODE_RAIN_FREQUENCY_AVAILABLE
        case SensorImplementation::RainDetector:
            static_cast<RainDetectorInstance*>(target)->~RainDetectorInstance();
            break;
#endif
        case SensorImplementation::RainGauge:
            static_cast<RainGaugeSensor*>(target)->~RainGaugeSensor();
            break;
        case SensorImplementation::BME280:
            static_cast<BME280Sensor*>(target)->~BME280Sensor();
            break;
        case SensorImplementation::SHT4x:
            static_cast<SHT4xSensor*>(target)->~SHT4xSensor();
            break;
        case SensorImplementation::Ads1115:
            static_cast<Ads1115Sensor*>(target)->~Ads1115Sensor();
            break;
        case SensorImplementation::SHTC3:
            static_cast<SHTC3Sensor*>(target)->~SHTC3Sensor();
            break;
        case SensorImplementation::None:
        default:
            return;
    }
    constructed_[storageIndex] = SensorImplementation::None;
}

void SensorFactory::destroyAll() {
    for (size_t index = 0; index < MaxSensorSlotCount; ++index) destroy(index);
}

} // namespace EnvNode
