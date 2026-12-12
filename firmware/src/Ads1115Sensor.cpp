// EnvNode: see repository LICENSE.
#include "Ads1115Sensor.h"
namespace EnvNode {
bool Ads1115Sensor::readRegister(uint8_t reg, uint16_t& value) {
    TwoWire* wire = buses_.wire(resource_.bus);
    if (!wire) return false;
    wire->beginTransmission(resource_.address);
    const bool wrote = wire->write(reg) == 1;
    if (wire->endTransmission(false) != 0 || !wrote) return false;
    if (wire->requestFrom(resource_.address, static_cast<uint8_t>(2)) != 2
        || wire->available() != 2) return false;
    const int high = wire->read(), low = wire->read();
    if (high < 0 || low < 0) return false;
    value = static_cast<uint16_t>((high << 8) | low); return true;
}
bool Ads1115Sensor::startConversion() {
    TwoWire* wire = buses_.wire(resource_.bus);
    if (!wire) return false;
    const uint16_t config = configuration();
    const uint8_t bytes[] = {1, static_cast<uint8_t>((config | 0x8000) >> 8),
        static_cast<uint8_t>(config)};
    wire->beginTransmission(resource_.address);
    const bool wrote = wire->write(bytes, sizeof(bytes)) == sizeof(bytes);
    if (wire->endTransmission() != 0 || !wrote) return false;
    lastConfig_ = 0; pending_ = true; startedMs_ = clock_.nowMs(); return true;
}
void Ads1115Sensor::begin() {
    pending_ = false;
    state_ = resource_.address >= 0x48 && resource_.address <= 0x4B
        && buses_.wire(resource_.bus) ? SensorState::Ready : SensorState::Failed;
}
SensorOperationResult Ads1115Sensor::sample(IMeasurementSink& output) {
    if (state_ == SensorState::Failed || state_ == SensorState::Unknown)
        return SensorOperationResult::NoData;
    if (channel_ > 3) return finish(output, "module_channel_unavailable");
    if (pending_) return SensorOperationResult::NoData;
    if (!startConversion()) return finish(output, "write_failed");
    return SensorOperationResult::NoData;
}
SensorOperationResult Ads1115Sensor::service(IMeasurementSink& output) {
    if (!pending_) return SensorOperationResult::NoData;
    const uint32_t elapsed = static_cast<uint32_t>(clock_.nowMs() - startedMs_);
    if (elapsed < 10) return SensorOperationResult::NoData;
    uint16_t config = 0, conversion = 0;
    if (!readRegister(1, config)) return finish(output, "config_read_failed");
    lastConfig_ = config;
    if ((config & 0x7FFF) != configuration()) return finish(output, "config_mismatch");
    if (!(config & 0x8000)) return elapsed >= 100
        ? finish(output, "conversion_timeout") : SensorOperationResult::NoData;
    if (!readRegister(0, conversion)) return finish(output, "conversion_read_failed");
    const int32_t signedValue = conversion >= 0x8000 ? static_cast<int32_t>(conversion) - 65536 : conversion;
    return finish(output, conversion == 0x7FFF || conversion == 0x8000 ? "saturated" : "none",
        static_cast<int16_t>(signedValue));
}
SensorOperationResult Ads1115Sensor::finish(IMeasurementSink& output, const char* fault, int16_t raw) {
    pending_ = false;
    const bool valid = fault[0] == 'n';
    state_ = valid ? SensorState::Ready : SensorState::Degraded;
    const float voltage = raw * 0.000125F;
    Measurement value; value.type = MeasurementType::InputVoltage;
    value.valid = valid; value.quality = valid ? MeasurementQuality::Good : MeasurementQuality::Degraded;
    if (valid) value.value = MeasurementValue::floatingPoint(voltage);
    output.emit(value);
    const DiagnosticSource source(DiagnosticSourceKind::Sensor, id_);
    if (diagnostics_.enabled(source)) {
        DiagnosticEvent event("ads1115_sample");
        event.integer("bus", static_cast<uint8_t>(resource_.bus));
        event.integer("address", resource_.address);
        event.integer("raw", raw); event.integer("config", lastConfig_);
        if (valid) event.number("voltage_v", voltage);
        event.text("fault", fault);
        (void)diagnostics_.record(source, event);
    }
    return valid ? SensorOperationResult::Completed : SensorOperationResult::HardwareFailure;
}
}
