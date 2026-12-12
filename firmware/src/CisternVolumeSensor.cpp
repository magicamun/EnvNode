// EnvNode: see repository LICENSE.
#include "CisternVolumeSensor.h"
#include <algorithm>
#include <cmath>

namespace EnvNode {

SensorOperationResult CisternVolumeSensor::sample(IMeasurementSink& output) {
    MeasurementSnapshot source;
    float volts = 0.0F;
    const auto maximumAge = std::min<uint64_t>(3ULL * sourceIntervalMs_, 0x7FFFFFFFULL);
    bool valid = calibration_.valid()
        && measurements_.latest({calibration_.source, MeasurementType::InputVoltage}, source)
        && static_cast<uint32_t>(clock_.nowMs() - source.acceptedMonotonicMs) <= maximumAge
        && source.measurement.valid
        && source.measurement.value.tryGetFloatingPoint(volts);
    const float millivolts = volts * 1000.0F;
    valid = valid && millivolts >= CisternCalibration::MinimumSignalMv
        && millivolts <= CisternCalibration::MaximumSignalMv;
    float litres = 0.0F;
    float percent = 0.0F;
    if (valid) {
        const float fraction = (std::max(millivolts, calibration_.emptyMv) - calibration_.emptyMv)
            / (calibration_.fullMv - calibration_.emptyMv);
        litres = calibration_.emptyLitres + fraction * (calibration_.fullLitres - calibration_.emptyLitres);
        percent = (litres / calibration_.fullLitres) * 100.0F;
        valid = std::isfinite(litres) && std::isfinite(percent);
    }

    state_ = valid ? SensorState::Ready : SensorState::Degraded;
    Measurement measurement;
    measurement.valid = valid;
    measurement.quality = valid ? MeasurementQuality::Good : MeasurementQuality::Degraded;
    measurement.type = MeasurementType::TankVolume;
    if (valid) measurement.value = MeasurementValue::floatingPoint(litres);
    output.emit(measurement);
    measurement.type = MeasurementType::TankFillPercent;
    if (valid) measurement.value = MeasurementValue::floatingPoint(percent);
    output.emit(measurement);
    return SensorOperationResult::Completed;
}

} // namespace EnvNode
