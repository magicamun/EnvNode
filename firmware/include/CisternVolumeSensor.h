// EnvNode: see repository LICENSE.
#pragma once
#include "IMeasurementResolver.h"
#include "IMonotonicClock.h"
#include "ISensor.h"
#include "SensorSlotConfiguration.h"

namespace EnvNode {

class CisternVolumeSensor final : public ISensor {
public:
    CisternVolumeSensor(SensorId id, const CisternCalibration& calibration,
        const IMeasurementResolver& measurements, const IMonotonicClock& clock,
        uint32_t sourceIntervalMs)
        : id_(id), calibration_(calibration), measurements_(measurements),
          clock_(clock), sourceIntervalMs_(sourceIntervalMs) {}
    SensorId id() const override { return id_; }
    const char* type() const override { return "CisternVolume"; }
    SensorProvenance provenance() const override { return SensorProvenance::Calculated; }
    SensorState state() const override { return state_; }
    bool supports(MeasurementType type) const override {
        return type == MeasurementType::TankVolume || type == MeasurementType::TankFillPercent;
    }
    void begin() override { state_ = SensorState::Ready; }
    SensorOperationResult service(IMeasurementSink&) override { return SensorOperationResult::NoData; }
    SensorOperationResult sample(IMeasurementSink& output) override;

private:
    SensorId id_;
    CisternCalibration calibration_;
    const IMeasurementResolver& measurements_;
    const IMonotonicClock& clock_;
    uint32_t sourceIntervalMs_;
    SensorState state_ = SensorState::Unknown;
};

} // namespace EnvNode
