// SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0
// See the repository root LICENSE.
#include "ConfigurationBackup.h"
#include "BoardProfile.h"
#include "JsonWriter.h"
#include <vector>
#include <memory>
#include <string>
#include <limits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace EnvNode {
namespace {
// Bounded, string-only JSON object. No recursive parsing or implicit numeric coercion.
class JsonObject {
public:
    explicit JsonObject(const String& input) : input_(input) {}
    bool parse() {
        // Count and validate first. Allocate exactly once rather than growing a
        // vector whose reallocation can abort an ESP32 with a fragmented heap.
        if (!parseFields(false)) return false;
        capacity_ = fieldCount_;
        fields_.reset(new (std::nothrow) Field[capacity_]);
        if (!fields_) return false;
        position_ = 0;
        fieldCount_ = 0;
        return parseFields(true);
    }
    bool get(const String& key, String& value) {
        const uint32_t wanted = hash(key);
        for (size_t index = 0; index < fieldCount_; ++index) {
            auto& field = fields_[index];
            if (field.used || field.hash != wanted) continue;
            position_ = field.keyPosition;
            String actual;
            if (!quoted(actual, 100) || actual != key) continue;
            position_ = field.valuePosition;
            value = String();
            if (!quoted(value, 30000)) return false;
            field.used = true; return true;
        }
        return false;
    }
    bool empty() const {
        for (size_t index = 0; index < fieldCount_; ++index) if (!fields_[index].used) return false;
        return true;
    }
private:
    bool parseFields(bool recordPositions) {
        if (!take('{')) return false;
        do {
            String key, value;
            const size_t keyPosition = position_;
            if (!quoted(key, 100) || !take(':')) return false;
            const size_t valuePosition = position_;
            if (!quoted(value, 30000) || fieldCount_ >= 1600) return false;
            if (recordPositions) {
                if (fieldCount_ >= capacity_) return false;
                fields_[fieldCount_] = {hash(key), keyPosition, valuePosition, false};
            }
            ++fieldCount_;
            space();
            if (position_ < input_.length() && input_[position_] == '}') {
                ++position_; space(); return position_ == input_.length();
            }
        } while (take(','));
        return false;
    }
    static bool validUtf8(const String& text) {
        for (size_t i = 0; i < text.length();) {
            uint32_t code = static_cast<uint8_t>(text[i++]);
            if (code < 0x80) continue;
            unsigned count; uint32_t minimum;
            if (code >= 0xc2 && code <= 0xdf) { count = 1; minimum = 0x80; code &= 0x1f; }
            else if (code >= 0xe0 && code <= 0xef) { count = 2; minimum = 0x800; code &= 0xf; }
            else if (code >= 0xf0 && code <= 0xf4) { count = 3; minimum = 0x10000; code &= 7; }
            else return false;
            if (count > text.length() - i) return false;
            while (count--) {
                uint8_t next = static_cast<uint8_t>(text[i++]);
                if ((next & 0xc0) != 0x80) return false;
                code = (code << 6) | (next & 0x3f);
            }
            if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff)) return false;
        }
        return true;
    }
    void space() { while (position_ < input_.length() &&
        (input_[position_] == ' ' || input_[position_] == '\n' || input_[position_] == '\r' || input_[position_] == '\t')) ++position_; }
    bool take(char c) { space(); if (position_ >= input_.length() || input_[position_] != c) return false; ++position_; return true; }
    bool hex(unsigned& value) {
        value = 0;
        for (int i = 0; i < 4; ++i) {
            if (position_ >= input_.length()) return false;
            char c = input_[position_++];
            int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (digit < 0) return false;
            value = value * 16 + digit;
        }
        return true;
    }
    bool quoted(String& value, size_t maximum) {
        if (!take('"')) return false;
        while (position_ < input_.length()) {
            unsigned char c = input_[position_++];
            if (c == '"') return validUtf8(value);
            if (c < 32) return false;
            if (c == '\\') {
                if (position_ >= input_.length()) return false;
                c = input_[position_++];
                switch (c) {
                    case '"': case '\\': case '/': value += static_cast<char>(c); break;
                    case 'n': value += '\n'; break;
                    case 'r': value += '\r'; break;
                    case 't': value += '\t'; break;
                    case 'b': value += '\b'; break;
                    case 'f': value += '\f'; break;
                    case 'u': {
                        unsigned code;
                        if (!hex(code) || code == 0) return false;
                        if (code >= 0xd800 && code <= 0xdbff) {
                            unsigned low;
                            if (position_ + 2 > input_.length() || input_[position_++] != '\\'
                                || input_[position_++] != 'u' || !hex(low) || low < 0xdc00 || low > 0xdfff) return false;
                            code = 0x10000 + ((code - 0xd800) << 10) + low - 0xdc00;
                        } else if (code >= 0xdc00 && code <= 0xdfff) return false;
                        if (code < 0x80) value += static_cast<char>(code);
                        else {
                            if (code >= 0x10000) value += static_cast<char>(0xf0 | (code >> 18));
                            if (code >= 0x800) value += static_cast<char>((code >= 0x10000 ? 0x80 : 0xe0) | ((code >> 12) & (code >= 0x10000 ? 0x3f : 0xf)));
                            value += static_cast<char>((code >= 0x800 ? 0x80 : 0xc0) | ((code >> 6) & (code >= 0x800 ? 0x3f : 0x1f)));
                            value += static_cast<char>(0x80 | (code & 0x3f));
                        }
                        break;
                    }
                    default: return false;
                }
            } else value += static_cast<char>(c);
            if (value.length() > maximum) return false;
        }
        return false;
    }
    static uint32_t hash(const String& text) {
        uint32_t result = 2166136261u;
        for (size_t i = 0; i < text.length(); ++i) result = (result ^ static_cast<uint8_t>(text[i])) * 16777619u;
        return result;
    }
    struct Field { uint32_t hash; size_t keyPosition; size_t valuePosition; bool used; };
    const String& input_;
    size_t position_ = 0;
    std::unique_ptr<Field[]> fields_;
    size_t fieldCount_ = 0;
    size_t capacity_ = 0;
};
// Keep the last chunk until the second pass has matched the declared length.
class BackupBuffer {
public:
    BackupBuffer(BackupSink& sink, BackupExportDiagnostics& diagnostics)
        : sink_(sink), d_(diagnostics), data_(new (std::nothrow) uint8_t[BackupChunkSize]) {}
    bool allocated() const { return data_ != nullptr; }
    size_t size() const { return d_.written + used_; }
    bool ok() const { return ok_; }
    void operator+=(char c) {
        if (!ok_) return;
        if (size() >= d_.required) { ok_ = false; d_.stage = "size-mismatch"; return; }
        if (used_ == BackupChunkSize && !flush()) return;
        data_[used_++] = static_cast<uint8_t>(c);
    }
    void operator+=(const char* text) {
        while (ok_ && *text) *this += *text++;
    }
    bool flush() {
        const size_t sent = sink_.write(data_.get(), used_);
        d_.written += sent;
        ++d_.chunks;
        if (sent != used_) { ok_ = false; d_.stage = "send"; }
        used_ = 0;
        return ok_;
    }
private:
    BackupSink& sink_;
    BackupExportDiagnostics& d_;
    std::unique_ptr<uint8_t[]> data_;
    size_t used_ = 0;
    bool ok_ = true;
};

class Fields {
public:
    Fields(uint8_t* output, size_t capacity) : compactOutput_(output), compactCapacity_(capacity), compactMode_(true) {}
    size_t compactSize() const { return compactPosition_; }
    Fields(BackupExportDiagnostics& diagnostics, String* output = nullptr)
        : output_(output), diagnostics_(&diagnostics) {}
    Fields(BackupExportDiagnostics& diagnostics, BackupBuffer& stream)
        : stream_(&stream), diagnostics_(&diagnostics) {}
    size_t jsonSize() const { return jsonPosition_ + 3; } // closing newline, brace, newline
    Fields(JsonObject& input) : input_(&input) {}
    Fields(std::vector<uint8_t>& output, bool) : recordOutput_(&output) {}
    Fields(const std::vector<uint8_t>& input) : recordInput_(&input) {}
    bool reading() const { return input_ != nullptr || recordInput_ != nullptr; }
    bool complete() const { return !recordInput_ || recordPosition_ == recordInput_->size(); }
    bool ok = true;
    void text(const String& key, String& value) {
        if (!ok) return;
        if (input_) { ok = input_->get(key, value); return; }
        if (compactMode_) {
            const size_t size = value.length();
            if (size > 30000 || strlen(value.c_str()) != size || compactPosition_ > MaxConfigurationBackupLength - 2 - size) { ok = false; return; }
            if (compactOutput_) {
                if (compactPosition_ + 2 + size > compactCapacity_) { ok = false; return; }
                compactOutput_[compactPosition_] = static_cast<uint8_t>(size);
                compactOutput_[compactPosition_ + 1] = static_cast<uint8_t>(size >> 8);
                memcpy(compactOutput_ + compactPosition_ + 2, value.c_str(), size);
            }
            compactPosition_ += 2 + size;
            return;
        }
        if (recordOutput_) {
            if (value.length() > 30000 || strlen(value.c_str()) != value.length()) { ok = false; return; }
            recordOutput_->push_back(static_cast<uint8_t>(value.length()));
            recordOutput_->push_back(static_cast<uint8_t>(value.length() >> 8));
            recordOutput_->insert(recordOutput_->end(), value.c_str(), value.c_str() + value.length());
            return;
        }
        if (recordInput_) {
            if (recordInput_->size() - recordPosition_ < 2) { ok = false; return; }
            size_t size = (*recordInput_)[recordPosition_] | ((*recordInput_)[recordPosition_ + 1] << 8);
            recordPosition_ += 2;
            if (size > 30000 || size > recordInput_->size() - recordPosition_) { ok = false; return; }
            std::string decoded(reinterpret_cast<const char*>(recordInput_->data() + recordPosition_), size);
            recordPosition_ += size;
            if (decoded.find('\0') != std::string::npos) { ok = false; return; }
            value = decoded.c_str(); return;
        }
        ++diagnostics_->field;
        const bool separator = jsonPosition_ > 2;
        jsonPosition_ += (separator ? 2 : 0) + jsonLength(key) + 2 + jsonLength(value);
        if (stream_) {
            if (separator) *stream_ += ",\n";
            writeJsonString(*stream_, key.c_str());
            *stream_ += ": ";
            writeJsonString(*stream_, value.c_str());
            ok = stream_->ok() && stream_->size() == jsonPosition_;
            return;
        }
        if (!output_) return; // JSON sizing pass
        if (separator) *output_ += ",\n";
        appendJsonString(*output_, key.c_str()); *output_ += ": "; appendJsonString(*output_, value.c_str());
        if (output_->length() != jsonPosition_) {
            ok = false;
            diagnostics_->written = output_->length();
            diagnostics_->stage = "append";
            if (diagnostics_->sample) diagnostics_->sample(*diagnostics_);
        }
    }
    template<class T> void number(const String& key, T& value, uint32_t maximum) {
        String textValue = String(static_cast<unsigned int>(value));
        text(key, textValue);
        if (!ok || !reading()) return;
        uint32_t parsed = 0;
        if (textValue.length() == 0 || textValue.length() > 10) { ok = false; return; }
        for (size_t i = 0; i < textValue.length(); ++i) {
            char c = textValue[i];
            if (c < '0' || c > '9' || parsed > maximum / 10
                || (parsed == maximum / 10 && static_cast<unsigned>(c - '0') > maximum % 10)) { ok = false; return; }
            parsed = parsed * 10 + c - '0';
        }
        value = static_cast<T>(parsed);
    }
    void boolean(const String& key, bool& value) { number(key, value, 1); }
    void floating(const String& key, float& value) {
        char buffer[32]; snprintf(buffer, sizeof(buffer), "%.9g", static_cast<double>(value));
        String encoded(buffer); text(key, encoded);
        if (!ok) return;
        char* end = nullptr; float parsed = strtof(encoded.c_str(), &end);
        if (end == encoded.c_str() || *end || !std::isfinite(parsed)) { ok = false; return; }
        if (reading()) value = parsed;
    }
    void bytes(const String& key, uint8_t* value, size_t size) {
        static const char digits[] = "0123456789abcdef";
        String encoded;
        for (size_t i = 0; i < size; ++i) { encoded += digits[value[i] >> 4]; encoded += digits[value[i] & 15]; }
        text(key, encoded);
        if (!ok || !reading()) return;
        if (encoded.length() != size * 2) { ok = false; return; }
        for (size_t i = 0; i < size * 2; ++i) {
            const char* digit = strchr(digits, encoded[i]);
            if (!digit) { ok = false; return; }
            if (i % 2 == 0) value[i / 2] = static_cast<uint8_t>((digit - digits) << 4);
            else value[i / 2] |= static_cast<uint8_t>(digit - digits);
        }
    }
    void target(const String& prefix, ModuleActuatorReference& value) {
        bytes(prefix + ".instance", value.moduleInstanceFingerprint, 8);
        bytes(prefix + ".device", value.deviceIdHash, 4);
        bool instance = false, device = false;
        for (auto b : value.moduleInstanceFingerprint) instance |= b != 0;
        for (auto b : value.deviceIdHash) device |= b != 0;
        if (instance != device) ok = false;
    }
    void hardware(const String& prefix, HardwareResourceAssignment& hardware) {
        number(prefix + ".kind", hardware.kind, 2);
        number(prefix + ".gpio", hardware.gpio.number, 255);
        number(prefix + ".bus", hardware.i2c.bus, 1);
        number(prefix + ".address", hardware.i2c.address, 127);
    }
private:
    static size_t jsonLength(const String& text) {
        size_t length = 2;
        for (size_t i = 0; i < text.length(); ++i) {
            const unsigned char c = text[i];
            length += c == '"' || c == '\\' || c == '\b' || c == '\f' || c == '\n' || c == '\r' || c == '\t'
                ? 2 : c < 32 ? 6 : 1;
        }
        return length;
    }
    uint8_t* compactOutput_ = nullptr;
    size_t compactCapacity_ = 0;
    size_t compactPosition_ = 0;
    bool compactMode_ = false;
    size_t jsonPosition_ = 2; // opening brace and newline
    BackupBuffer* stream_ = nullptr;
    BackupExportDiagnostics* diagnostics_ = nullptr;
    String* output_ = nullptr;
    JsonObject* input_ = nullptr;
    std::vector<uint8_t>* recordOutput_ = nullptr;
    const std::vector<uint8_t>* recordInput_ = nullptr;
    size_t recordPosition_ = 0;
};
void configurationFields(Fields& f, Configuration& c, bool passwords, const String& version) {
    const bool hasDewFields = version == "8" || version == "9" || version == "10" || (version == "11" || version == "12");
    // Reserved schema 4-7 fields are consumed for backwards compatibility only.
    // New exports cannot enable SD; selections are mirrored for old importers.
    bool legacyEnabled=false,legacySystemLog=!f.reading() && c.networkLogging.systemLog;
    bool legacySystemDiagnostics=!f.reading() && c.networkLogging.systemDiagnostics;
    unsigned legacySlot=0;
    if (f.reading()) {
        for (auto& slot:c.controllerSlots) {
            slot.implementationConfiguration.rainDetector.climateSensorId=0;
            slot.implementationConfiguration.rainDetector.dewOnC=2;
            slot.implementationConfiguration.rainDetector.dewOffC=4;
        }
        c.presentation.rainDetectorFrequency = PresentationUnit::Hertz;
        for(auto& slot:c.sensorSlots) slot.extendedDiagnostics=false;
        for(auto& slot:c.actuatorSlots) slot.extendedDiagnostics=false;
        for(auto& slot:c.controllerSlots) slot.extendedDiagnostics=false;
        c.networkLogging = NetworkLoggingConfiguration{}; c.geoPosition = GeoPosition{}; c.pressureReduction = PressureReductionConfiguration{}; }
    if (version == "2" || version == "3" || (version == "4" || version == "5" || version == "6" || (version == "7" || hasDewFields))) {
        f.boolean("geo.latitude.configured", c.geoPosition.latitude.configured);
        f.floating("geo.latitude.value", c.geoPosition.latitude.value);
        f.boolean("geo.longitude.configured", c.geoPosition.longitude.configured);
        f.floating("geo.longitude.value", c.geoPosition.longitude.value);
        f.boolean("geo.altitude.configured", c.geoPosition.altitude.configured);
        f.floating("geo.altitude.value", c.geoPosition.altitude.value);
        if (!validGeoPosition(c.geoPosition)) f.ok = false;
    }
    if (version == "3" || (version == "4" || version == "5" || version == "6" || (version == "7" || hasDewFields))) {
        f.number("pressure.temperatureSensorId", c.pressureReduction.temperatureSensorId, MaxSensorSlotCount);
        f.number("pressure.maxTemperatureAgeMs", c.pressureReduction.maxTemperatureAgeMs, INT32_MAX);
        if (c.pressureReduction.maxTemperatureAgeMs == 0) f.ok = false;
    }
    if(version=="4" || version=="5" || version=="6" || (version=="7" || hasDewFields)) {
        f.boolean("sd.enabled",legacyEnabled);
        f.number("sd.slot",legacySlot,1);
        f.boolean("sd.systemLog",legacySystemLog);
    }
    f.text("device.name", c.device.name);
    f.text("network.hostname", c.network.hostname);
    f.text("network.wifiSSID", c.network.wifiSSID);
    f.text("network.ipv4Address", c.network.ipv4Address);
    f.text("network.subnetMask", c.network.subnetMask);
    f.text("network.gateway", c.network.gateway);
    f.text("network.dns1", c.network.dns1);
    f.text("network.dns2", c.network.dns2);
    f.text("mqtt.server", c.mqtt.server);
    f.text("mqtt.username", c.mqtt.username);
    f.text("time.timezone", c.time.timezone);
    f.text("time.ntpServer1", c.time.ntpServer1);
    f.text("time.ntpServer2", c.time.ntpServer2);
    if (passwords) { f.text("network.wifiPassword", c.network.wifiPassword); f.text("mqtt.password", c.mqtt.password); }
    f.number("network.addressMode", c.network.addressMode, 1);
    f.number("mqtt.port", c.mqtt.port, 65535);
    f.number("locale.locale", c.locale.locale, 2);
    f.number("presentation.temperature", c.presentation.temperature, 255);
    f.number("presentation.atmosphericPressure", c.presentation.atmosphericPressure, 255);
    f.number("presentation.solarCellTemperature", c.presentation.solarCellTemperature, 255);
    f.number("presentation.rainDetectorLevel", c.presentation.rainDetectorLevel, 255);
    for (size_t i = 0; i < MaxSensorSlotCount; ++i) {
        auto& s = c.sensorSlots[i]; const String p = "sensor." + String(static_cast<unsigned int>(i + 1));
        f.number(p + ".id", s.slotId, MaxSensorSlotCount); f.boolean(p + ".enabled", s.enabled); f.text(p + ".name", s.name);
        const auto* metadata = SensorImplementationRegistry::find(s.implementation);
        String impl(metadata ? metadata->stableId : "invalid"); f.text(p + ".implementation", impl);
        metadata = SensorImplementationRegistry::findByStableId(impl.c_str());
        if (!metadata) { f.ok = false; return; } s.implementation = metadata->implementation;
        f.boolean(p + ".schedule.enabled", s.schedule.enabled);
        f.number(p + ".schedule.mode", s.schedule.acquisitionMode, 1);
        f.number(p + ".schedule.intervalMs", s.schedule.sampleIntervalMs, UINT32_MAX);
        f.hardware(p, s.hardware);
        auto& a = s.implementationConfiguration;
        f.number(p + ".am2302.gpio", a.am2302.gpio.number, 255);
        f.number(p + ".bme280.bus", a.bme280.i2c.bus, 1); f.number(p + ".bme280.address", a.bme280.i2c.address, 127);
        f.number(p + ".sht4x.bus", a.sht4x.i2c.bus, 1); f.number(p + ".sht4x.address", a.sht4x.i2c.address, 127);
        f.number(p + ".shtc3.bus", a.shtc3.i2c.bus, 1); f.number(p + ".shtc3.address", a.shtc3.i2c.address, 127);
        if (s.implementation == SensorImplementation::SCT013) {
            auto& ct = a.sct013;
            f.floating(p + ".ct.ratedA", ct.ratedA);
            f.floating(p + ".ct.cal", ct.cal);
            f.number(p + ".ct.ratedMv", ct.ratedMv, UINT32_MAX);
            f.number(p + ".ct.filterHz", ct.filterHz, UINT32_MAX);
            f.number(p + ".ct.offMa", ct.offMa, UINT32_MAX);
            f.number(p + ".ct.onMa", ct.onMa, UINT32_MAX);
        }
        f.number(p + ".rain.gpio", a.rainGauge.gpio.number, 255);
        f.floating(p + ".rain.mmPerTip", a.rainGauge.millimetersPerTip);
        f.number(p + ".rain.debounceMs", a.rainGauge.debounceMs, UINT32_MAX);
    }
    for (size_t i = 0; i < MaxActuatorSlotCount; ++i) {
        auto& s = c.actuatorSlots[i]; const String p = "actuator." + String(static_cast<unsigned int>(i + 1));
        f.number(p + ".id", s.slotId, MaxActuatorSlotCount); f.boolean(p + ".enabled", s.enabled); f.text(p + ".name", s.name);
        const auto* metadata = ActuatorImplementationRegistry::find(s.implementation);
        String impl(metadata ? metadata->stableId : "invalid"); f.text(p + ".implementation", impl);
        metadata = ActuatorImplementationRegistry::findByStableId(impl.c_str());
        if (!metadata) { f.ok = false; return; } s.implementation = metadata->implementation;
        f.hardware(p, s.hardware); f.target(p + ".target", s.moduleTarget);
    }
    for (size_t i = 0; i < MaxControllerSlotCount; ++i) {
        auto& s = c.controllerSlots[i]; const String p = "controller." + String(static_cast<unsigned int>(i + 1));
        f.number(p + ".id", s.slotId, MaxControllerSlotCount); f.boolean(p + ".enabled", s.enabled); f.text(p + ".name", s.name);
        const auto* metadata = ControllerImplementationRegistry::find(s.implementation);
        String impl(metadata ? metadata->stableId : "invalid"); f.text(p + ".implementation", impl);
        metadata = ControllerImplementationRegistry::findByStableId(impl.c_str());
        if (!metadata) { f.ok = false; return; } s.implementation = metadata->implementation;
        f.target(p + ".target", s.moduleTarget);
        if (s.implementation == ControllerImplementation::RainDetector) {
            auto& rain = s.implementationConfiguration.rainDetector;
            f.number(p+".rain.temperature",rain.temperatureSource.sensorId,MaxSensorSlotCount);
            f.number(p+".rain.humidity",rain.humiditySource.sensorId,MaxSensorSlotCount);
            rain.temperatureSource.measurementType=MeasurementType::Temperature;
            rain.humiditySource.measurementType=MeasurementType::RelativeHumidity;
            f.number(p+".rain.sensor",rain.sourceSensorId,MaxSensorSlotCount);
            f.number(p+".rain.actuator",rain.targetActuatorId,MaxActuatorSlotCount);
            f.number(p+".rain.edgeMs",rain.policy.edgeMs,100000);
            f.number(p+".rain.dropHz",rain.policy.dropHz,100000);
            f.number(p+".rain.dropPermille",rain.policy.dropPermille,100000);
            f.number(p+".rain.endSeconds",rain.policy.endSeconds,100000);
            f.number(p+".rain.dryHz",rain.policy.dryHz,100000);
            f.number(p+".rain.hysteresisHz",rain.policy.hysteresisHz,100000);
            f.number(p+".rain.drySeconds",rain.policy.drySeconds,100000);
        }
        auto& b = s.implementationConfiguration.blink;
        f.number(p + ".blink.actuator", b.targetActuatorId, MaxActuatorSlotCount);
        f.number(p + ".blink.onMs", b.onDurationMs, UINT32_MAX); f.number(p + ".blink.offMs", b.offDurationMs, UINT32_MAX);
        auto& t = s.implementationConfiguration.threshold;
        f.boolean(p + ".threshold.decisionOnly", t.decisionOnly);
        f.number(p + ".threshold.sensor", t.source.sensorId, MaxSensorSlotCount);
        String type(measurementTypeStableId(t.source.measurementType)); f.text(p + ".threshold.measurement", type);
        t.source.measurementType = measurementTypeFromStableId(type.c_str());
        if (type != measurementTypeStableId(t.source.measurementType)) f.ok = false;
        f.number(p + ".threshold.actuator", t.targetActuatorId, MaxActuatorSlotCount);
        f.floating(p + ".threshold.on", t.onThreshold); f.floating(p + ".threshold.off", t.offThreshold);
        if (version == "12") {
            f.floating(p + ".threshold.onStep", t.onThresholdOptions.step);
            f.floating(p + ".threshold.offStep", t.offThresholdOptions.step);
            if (!t.onThresholdOptions.valid() || !t.offThresholdOptions.valid()) f.ok = false;
        } else {
            t.onThresholdOptions = {};
            t.offThresholdOptions = {};
        }
        f.number(p + ".threshold.direction", t.direction, 1); f.number(p + ".threshold.maxAgeMs", t.maxMeasurementAgeMs, UINT32_MAX);
        auto& sel = s.implementationConfiguration.selector;
        f.number(p + ".selector.value", sel.modeValueId, 65535);
        f.number(p + ".selector.controller", sel.automaticControllerId, MaxControllerSlotCount);
        f.number(p + ".selector.actuator", sel.targetActuatorId, MaxActuatorSlotCount);
        f.text(p + ".selector.automatic", sel.automaticCode); f.text(p + ".selector.on", sel.onCode); f.text(p + ".selector.off", sel.offCode);
    }
    String display, values;
    if (!encodeDisplayConfiguration(c.display, display) || !encodeValueConfiguration(c.values, values)) { f.ok = false; return; }
    f.text("display.record", display); f.text("values.record", values);
    f.boolean("display.configured", c.display.configured);
    if (f.reading()) {
        const bool configured = c.display.configured;
        if (!decodeDisplayConfiguration(display, c.display) || !decodeValueConfiguration(values, c.values)) f.ok = false;
        c.display.configured = configured;
    }
    if(version=="5" || version=="6" || (version=="7" || hasDewFields)) {
        f.boolean("sd.systemDiagnostics",legacySystemDiagnostics);
        for(size_t i=0;i<MaxSensorSlotCount;++i) f.boolean("diagnostic.sensor."+String(static_cast<unsigned>(i+1)),c.sensorSlots[i].extendedDiagnostics);
        for(size_t i=0;i<MaxActuatorSlotCount;++i) f.boolean("diagnostic.actuator."+String(static_cast<unsigned>(i+1)),c.actuatorSlots[i].extendedDiagnostics);
        for(size_t i=0;i<MaxControllerSlotCount;++i) f.boolean("diagnostic.controller."+String(static_cast<unsigned>(i+1)),c.controllerSlots[i].extendedDiagnostics);
    }

    if (version == "6" || (version == "7" || hasDewFields)) f.number("presentation.rainDetectorFrequency", c.presentation.rainDetectorFrequency, 255);
    if((version=="7" || hasDewFields)) {
        f.boolean("logging.enabled",c.networkLogging.enabled);
        f.text("logging.address",c.networkLogging.address);
        f.number("logging.port",c.networkLogging.port,65535);
        f.boolean("logging.systemLog",c.networkLogging.systemLog);
        f.boolean("logging.systemDiagnostics",c.networkLogging.systemDiagnostics);
        if(!validNetworkLogging(c.networkLogging))f.ok=false;
    } else if(f.reading()) {
        c.networkLogging.systemLog=legacySystemLog;
        c.networkLogging.systemDiagnostics=legacySystemDiagnostics;
    }

    if (hasDewFields) {
        for (size_t i=0;i<MaxControllerSlotCount;++i) {
            auto& rain=c.controllerSlots[i].implementationConfiguration.rainDetector;
            const String p="controller."+String(static_cast<unsigned>(i+1))+".rain.dew";
            f.number(p+"Source",rain.climateSensorId,MaxSensorSlotCount);
            f.floating(p+"OnC",rain.dewOnC); f.floating(p+"OffC",rain.dewOffC);
            if (!rain.dewConfigurationValid()) f.ok=false;
        }
    }

    for (size_t i = 0; i < MaxSensorSlotCount; ++i) {
        auto& supply = c.sensorSlots[i].probeSupply;
        if (version == "9" || version == "10" || (version == "11" || version == "12")) {
            f.number("sensor." + String(static_cast<unsigned>(i + 1)) + ".probeSupply", supply, 2);
        } else if (f.reading()) {
            supply = ProbeSupply::Off;
        }
    }
    if (version == "10" || (version == "11" || version == "12")) {
        for (size_t i = 0; i < MaxSensorSlotCount; ++i) {
            auto& slot = c.sensorSlots[i];
            if (slot.implementation != SensorImplementation::CisternVolume) continue;
            const String key = "sensor." + String(static_cast<unsigned>(i + 1)) + ".cistern.";
            auto& cal = slot.cistern;
            f.number(key + "source", cal.source, MaxSensorSlotCount);
            f.floating(key + "emptyMv", cal.emptyMv);
            f.floating(key + "fullMv", cal.fullMv);
            f.floating(key + "emptyLitres", cal.emptyLitres);
            f.floating(key + "fullLitres", cal.fullLitres);
            if (!cal.valid()) f.ok = false;
        }
    }

    for (size_t i = 0; i < MaxSensorSlotCount; ++i) {
        auto& slot = c.sensorSlots[i];
        if ((version == "11" || version == "12") && slot.implementation == SensorImplementation::Ads1115) {
            const String key = "sensor." + String(static_cast<unsigned>(i + 1)) + ".ads1115.";
            f.number(key + "channel", slot.ads1115.channel, 3);
            f.number(key + "module", slot.ads1115.module, 2);
        } else if (f.reading()) {
            slot.ads1115 = {};
        }
    }

}
const char* backupVersion(const Configuration& configuration) {
    for (const auto& slot : configuration.controllerSlots) {
        const auto& t = slot.implementationConfiguration.threshold;
        if (t.onThresholdOptions.step != 0 || t.offThresholdOptions.step != 0) return "12";
    }
    bool hasProbeSupply = false;
    bool hasCistern = false;
    for (const auto& sensor : configuration.sensorSlots) {
        if (sensor.implementation == SensorImplementation::Ads1115
            && (sensor.ads1115.channel != 0 || sensor.ads1115.module != Ads1115Module::Unbound)) return "11";
        hasCistern = hasCistern || sensor.implementation == SensorImplementation::CisternVolume;
        hasProbeSupply = hasProbeSupply || sensor.probeSupply != ProbeSupply::Off;
    }
    return hasCistern ? "10" : hasProbeSupply ? "9" : "8";
}
void header(Fields& f, bool& passwords, String& firmware, String& version) {
    String format("EnvNode-configuration");
    String license("LicenseRef-EnvNode-Use-and-Redistribution-1.0; see LICENSE");
    unsigned int profile = static_cast<unsigned int>(currentBoardProfile().id);
    f.text("format", format); f.text("version", version); f.text("license", license);
    f.text("firmware", firmware); f.number("boardProfile", profile, 255); f.boolean("includesPasswords", passwords);
    if (format != "EnvNode-configuration" || (version != "1" && version != "2" && version != "3" && version != "4" && version != "5" && version != "6" && version != "7" && version != "8" && version != "9" && version != "10" && version != "11" && version != "12")
        || profile != static_cast<unsigned int>(currentBoardProfile().id)) f.ok = false;
}
}
static bool exportBackup(const Configuration& configuration, bool includePasswords,
    const char* firmwareVersion, String* output, BackupSink* sink, BackupExportDiagnostics& d) {
    auto sample = d.sample;
    d = BackupExportDiagnostics{};
    d.sample = sample;
    auto finish = [&](const char* stage, size_t written) {
        d.stage = stage;
        d.written = written;
        if (d.sample) d.sample(d);
    };
    std::unique_ptr<Configuration> copy(new (std::nothrow) Configuration(configuration));
    if (!copy) { finish("copy", 0); return false; }
    String firmware(firmwareVersion), version(backupVersion(configuration));
    Fields count(d);
    header(count, includePasswords, firmware, version);
    if (!count.ok) { finish("header", 0); return false; }
    configurationFields(count, *copy, includePasswords, version);
    if (!count.ok) { finish("count-fields", 0); return false; }
    d.required = count.jsonSize();
    if (d.required > MaxConfigurationBackupLength) { finish("size-limit", 0); return false; }

    d.field = 0;
    if (sink) {
        BackupBuffer buffer(*sink, d);
        if (!buffer.allocated()) { finish("buffer", 0); return false; }
        if (!sink->begin(d.required)) { finish("begin", 0); return false; }
        buffer += "{\n";
        Fields writer(d, buffer);
        header(writer, includePasswords, firmware, version);
        if (writer.ok) configurationFields(writer, *copy, includePasswords, version);
        if (!writer.ok) {
            finish(buffer.ok() ? "write-fields" : d.stage, d.written);
            return false;
        }
        buffer += "\n}\n";
        if (!buffer.ok() || buffer.size() != d.required) {
            finish(buffer.ok() ? "size-mismatch" : d.stage, d.written);
            return false;
        }
        const bool sent = buffer.flush();
        finish(sent ? "complete" : d.stage, d.written);
        return sent;
    }
    String result;
    // Arduino String reserves character capacity, excluding the terminating NUL.
    if (!result.reserve(d.required)) {
        d.reservation = "failed";
        finish("reserve", 0);
        return false;
    }
    d.reservation = "ok";
    result += "{\n";
    if (result.length() != 2) { finish("open", result.length()); return false; }
    Fields writer(d, &result);
    header(writer, includePasswords, firmware, version);
    if (writer.ok) configurationFields(writer, *copy, includePasswords, version);
    if (!writer.ok) {
        if (writer.jsonSize() == result.length() + 3) finish("write-fields", result.length());
        return false;
    }
    result += "\n}\n";
    if (result.length() != writer.jsonSize()) { finish("close", result.length()); return false; }
    if (result.length() != d.required) { finish("size-mismatch", result.length()); return false; }
    *output = std::move(result);
    const bool success = output->length() == d.required;
    finish(success ? "complete" : "transfer", output->length());
    return success;
}
bool streamConfigurationBackup(const Configuration& configuration, bool includePasswords,
    const char* firmwareVersion, BackupSink& sink, BackupExportDiagnostics& diagnostics) {
    return exportBackup(configuration, includePasswords, firmwareVersion, nullptr, &sink, diagnostics);
}
bool encodeConfigurationBackup(const Configuration& configuration, bool includePasswords,
    const char* firmwareVersion, String& output, BackupExportDiagnostics* diagnostics) {
    BackupExportDiagnostics local;
    return exportBackup(configuration, includePasswords, firmwareVersion, &output, nullptr,
        diagnostics ? *diagnostics : local);
}
bool decodeConfigurationBackupCandidate(const String& input, const Configuration& current,
    std::unique_ptr<Configuration>& candidate, bool& includesPasswords) {
    if (input.length() > MaxConfigurationBackupLength || strlen(input.c_str()) != input.length()) return false;
    JsonObject object(input);
    if (!object.parse()) return false;
    std::unique_ptr<Configuration> copy(new (std::nothrow) Configuration(current));
    if (!copy) return false;
    bool passwords = false; String firmware;
    Fields f(object); String version("8"); header(f, passwords, firmware, version); configurationFields(f, *copy, passwords, version);
    if (!f.ok || !object.empty()) return false;
    candidate = std::move(copy); includesPasswords = passwords; return true;
}
bool decodeConfigurationBackup(const String& input, const Configuration& current,
    Configuration& candidate, bool& includesPasswords) {
    std::unique_ptr<Configuration> decoded;
    bool passwords = false;
    if (!decodeConfigurationBackupCandidate(input, current, decoded, passwords)) return false;
    candidate = *decoded;
    includesPasswords = passwords;
    return true;
}
bool encodeConfigurationRecordBuffer(const Configuration& configuration,
    std::unique_ptr<uint8_t[]>& output, size_t& size) {
    std::unique_ptr<Configuration> copy(new (std::nothrow) Configuration(configuration));
    if (!copy) return false;
    bool passwords = true; String firmware, version(backupVersion(configuration));
    Fields count(nullptr, 0);
    header(count, passwords, firmware, version); configurationFields(count, *copy, true, version);
    if (!count.ok) return false;
    const size_t required = count.compactSize();
    std::unique_ptr<uint8_t[]> buffer(new (std::nothrow) uint8_t[required]);
    if (!buffer) return false;
    Fields writer(buffer.get(), required);
    header(writer, passwords, firmware, version); configurationFields(writer, *copy, true, version);
    if (!writer.ok || writer.compactSize() != required) return false;
    output = std::move(buffer); size = required; return true;
}
bool encodeConfigurationRecord(const Configuration& configuration, std::vector<uint8_t>& output) {
    std::unique_ptr<Configuration> copy(new (std::nothrow) Configuration(configuration));
    if (!copy) return false;
    std::vector<uint8_t> result;
    Fields f(result, true); bool passwords = true; String firmware;
    String version(backupVersion(configuration)); header(f, passwords, firmware, version); configurationFields(f, *copy, true, version);
    if (!f.ok || result.size() > MaxConfigurationBackupLength) return false;
    output.swap(result); return true;
}
bool decodeConfigurationRecord(const std::vector<uint8_t>& input, const Configuration& current,
    Configuration& candidate) {
    if (input.size() > MaxConfigurationBackupLength) return false;
    std::unique_ptr<Configuration> copy(new (std::nothrow) Configuration(current));
    if (!copy) return false;
    Fields f(input); bool passwords = true; String firmware;
    String version("8"); header(f, passwords, firmware, version); configurationFields(f, *copy, passwords, version);
    if (!f.ok || !f.complete() || !passwords) return false;
    candidate = *copy; return true;
}

}
