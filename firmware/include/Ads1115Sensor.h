// EnvNode: see repository LICENSE.
#pragma once
#include "ISensor.h"
#include "II2CBusProvider.h"
#include "HardwareResources.h"
#include "IMonotonicClock.h"
#include "IDiagnosticRecorder.h"
namespace EnvNode {
// Single-ended AIN0 to AIN3, +/-4.096 V PGA, 128 SPS, comparator disabled.
// No GPIO/boost control and no pressure calibration in this sensor.
class Ads1115Sensor : public ISensor {
public:
    Ads1115Sensor(SensorId id, I2CResource resource, II2CBusProvider& buses,
        IMonotonicClock& clock, IDiagnosticRecorder& diagnostics = diagnosticRecorder(), uint8_t channel = 0)
        : id_(id), resource_(resource), buses_(buses), clock_(clock), diagnostics_(diagnostics), channel_(channel) {}
    SensorId id() const override { return id_; }
    const char* type() const override { return "ADS1115"; }
    SensorProvenance provenance() const override { return SensorProvenance::Physical; }
    SensorState state() const override { return state_; }
    bool supports(MeasurementType type) const override { return type == MeasurementType::InputVoltage; }
    void begin() override;
    SensorOperationResult service(IMeasurementSink&) override;
    SensorOperationResult sample(IMeasurementSink&) override;
private:
    bool readRegister(uint8_t reg, uint16_t& value);
    bool startConversion();
    SensorOperationResult finish(IMeasurementSink&, const char* fault, int16_t raw = 0);
    uint16_t configuration() const {
        return static_cast<uint16_t>(0x0383 | ((4U + channel_) << 12));
    }
    SensorId id_; I2CResource resource_; II2CBusProvider& buses_;
    IMonotonicClock& clock_; IDiagnosticRecorder& diagnostics_;
    uint8_t channel_;
    SensorState state_ = SensorState::Unknown;
    bool pending_ = false; uint32_t startedMs_ = 0; uint16_t lastConfig_ = 0;
};
}
