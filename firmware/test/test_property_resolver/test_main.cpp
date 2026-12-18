#include "ControllerPropertyReader.h"
#include <unity.h>
#include <cstring>
#include "PropertyResolver.h"
#include "DisplayPageFormatter.h"
#include "ConfigurationService.h"
#include "ValuePropertyReader.h"
#include "PropertyWebView.h"
#include "PropertyTextFormatter.h"
#include "SensorManager.h"
#include "MeasurementSnapshotCache.h"
#include "ActuatorRuntime.h"
#include "ControllerRuntime.h"

using namespace EnvNode;

HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*, size_t length) { return length; }
unsigned gpioWrites = 0;
void pinMode(unsigned char, int) {}
void digitalWrite(unsigned char, int) { ++gpioWrites; }

class Clock : public IMonotonicClock {
public: uint32_t nowMs() const override { return 0; }
};
class Time : public ITimeService {
public:
    void begin() override {}
    void loop() override {}
    bool synchronized() const override { return true; }
    time_t now() const override { return 1; }
    bool localCivilTime(tm&) const override { return false; }
    String iso8601Utc() const override { return ""; }
    String iso8601Local() const override { return ""; }
    String iso8601Local(time_t) const override { return ""; }
    uint32_t epoch() const override { return 1; }
};
class Sink : public IMeasurementSink {
public: void emit(const Measurement&) override {}
};
class Log : public ILogger {
public:
    void begin(unsigned long) override {}
    void println(const char*) override {}
    void printf(const char*, ...) override {}
};
class Sensor : public ISensor {
public:
    SensorId id() const override { return 1; }
    const char* type() const override { return "test"; }
    SensorProvenance provenance() const override { return SensorProvenance::Simulated; }
    SensorState state() const override { return SensorState::Ready; }
    bool supports(MeasurementType type) const override { return type == MeasurementType::Temperature; }
    void begin() override {}
    SensorOperationResult service(IMeasurementSink&) override { return SensorOperationResult::NoData; }
    SensorOperationResult sample(IMeasurementSink&) override { return SensorOperationResult::NoData; }
};

struct Fixture {
    Clock clock;
    Time time;
    Log log;
    Sink sink;
    Sensor sensor;
    MeasurementSnapshotCache measurements;
    SensorManager sensors{time, clock, sink, measurements};
    ActuatorFactory actuatorFactory{log};
    ActuatorRuntime actuators{actuatorFactory, log};
    ControllerFactory controllerFactory{measurements, actuators, clock, log};
    ControllerRuntime controllers{controllerFactory, log};
    PropertyResolver resolver{sensors, measurements, actuators, controllers};
    ActuatorSlotConfiguration actuatorSlots[MaxActuatorSlotCount];
    ControllerSlotConfiguration controllerSlots[MaxControllerSlotCount];

    Fixture() {
        sensors.registerSensor(sensor, SensorSchedule::periodic(1000));
        for (size_t i = 0; i < MaxActuatorSlotCount; ++i) {
            actuatorSlots[i].slotId = i + 1;
            actuatorSlots[i].name = "Unused";
        }
        actuatorSlots[0].enabled = true;
        actuatorSlots[0].implementation = ActuatorImplementation::GpioOnOff;
        actuatorSlots[0].hardware = HardwareResourceAssignment::gpioResource(GpioResource(16));
        actuators.initialize(actuatorSlots);
        for (size_t i = 0; i < MaxControllerSlotCount; ++i) {
            controllerSlots[i].slotId = i + 1;
            controllerSlots[i].name = "Unused";
        }
        controllerSlots[0].enabled = true;
        controllerSlots[0].implementation = ControllerImplementation::Threshold;
        auto& config = controllerSlots[0].implementationConfiguration.threshold;
        config.source = MeasurementSourceReference(1, MeasurementType::Temperature);
        config.targetActuatorId = 1;
        config.direction = ThresholdDirection::OnAbove;
        config.onThreshold = 25;
        config.offThreshold = 20;
        config.maxMeasurementAgeMs = 1000;
        controllers.initialize(controllerSlots);
    }
    void sample(float number, bool valid = true) {
        Measurement measurement;
        measurement.source = 1;
        measurement.type = MeasurementType::Temperature;
        measurement.timestamp = 1;
        measurement.valid = valid;
        measurement.value = valid ? MeasurementValue::floatingPoint(number) : MeasurementValue::none();
        measurements.observe(measurement, 0);
    }
};

const PropertyReference Temperature(PropertyComponentKind::Sensor, 1, "temperature");
const PropertyReference Output(PropertyComponentKind::Actuator, 1, "state");
const PropertyReference Reason(PropertyComponentKind::Controller, 1, "reason");

void test_routes_all_categories_with_same_id_and_preserves_types() {
    Fixture f;
    const IPropertyReader& reader = f.resolver;
    PropertySnapshot value;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::NoValue), static_cast<int>(reader.read(Temperature, value)));
    f.sample(26);
    f.controllers.loop();
    const unsigned writes = gpioWrites;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::Available), static_cast<int>(reader.read(Temperature, value)));
    float number = 0;
    TEST_ASSERT_TRUE(value.value.tryGetFloatingPoint(number));
    TEST_ASSERT_FLOAT_WITHIN(0.001F, 26, number);
    TEST_ASSERT_TRUE(value.hasTimestamp);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::Available), static_cast<int>(reader.read(Output, value)));
    bool on = false;
    TEST_ASSERT_TRUE(value.value.tryGetBoolean(on));
    TEST_ASSERT_TRUE(on);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::Available), static_cast<int>(reader.read(Reason, value)));
    const PropertyEnumOption* option = nullptr;
    TEST_ASSERT_TRUE(value.value.tryGetEnumeration(option));
    TEST_ASSERT_EQUAL_STRING("on_threshold", option->stableCode);
    const PropertyReference refs[] = {Temperature, Output, Reason};
    for (const auto& ref : refs) {
        PropertyDescription description;
        TEST_ASSERT_TRUE(reader.describe(ref, description));
        TEST_ASSERT_EQUAL_STRING(ref.propertyKey, description.stableKey);
        TEST_ASSERT_NOT_NULL(strstr(buildPropertyDiagnosticHtml(reader, ref, 100).c_str(), ref.propertyKey));
    }
    TEST_ASSERT_EQUAL_STRING("Temperature: 26.0 C", formatPropertyText(reader, Temperature, "Temperature: %.1f C").text);
    TEST_ASSERT_EQUAL_STRING("Valve: On", formatPropertyText(reader, Output, "Valve: %s").text);
    TEST_ASSERT_EQUAL_STRING("Reason: On threshold reached", formatPropertyText(reader, Reason, "Reason: %s").text);
    TEST_ASSERT_EQUAL_UINT32(writes, gpioWrites);
    f.sample(0, false);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::Available), static_cast<int>(reader.read(Temperature, value)));
    TEST_ASSERT_FALSE(value.valid);
}

void test_unknown_reference_resets_previous_output() {
    Fixture f;
    const PropertyReference unknown[] = {
        {PropertyComponentKind::Unknown, 1, "state"},
        {PropertyComponentKind::Sensor, 2, "temperature"},
        {PropertyComponentKind::Actuator, 2, "state"},
        {PropertyComponentKind::Controller, 2, "reason"},
        {PropertyComponentKind::Sensor, 1, nullptr},
        {PropertyComponentKind::Actuator, 1, "reason"},
        {PropertyComponentKind::Controller, 1, "state"},
        {PropertyComponentKind::Sensor, 0, "temperature"},
    };
    for (const auto& ref : unknown) {
        PropertyDescription description;
        f.resolver.describe(Reason, description);
        TEST_ASSERT_FALSE(f.resolver.describe(ref, description));
        TEST_ASSERT_EQUAL_STRING("", description.stableKey);
        TEST_ASSERT_EQUAL_UINT32(0, description.enumOptionCount);
        PropertySnapshot value;
        f.resolver.read(Reason, value);
        TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::UnknownReference), static_cast<int>(f.resolver.read(ref, value)));
        TEST_ASSERT_FALSE(value.valid);
        TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyValueKind::None), static_cast<int>(value.value.kind()));
    }
}

void test_same_resolver_survives_removal_and_replacement() {
    Fixture f;
    PropertySnapshot value;
    f.sample(26);
    f.controllers.loop();
    f.sensors.clear();
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::UnknownReference), static_cast<int>(f.resolver.read(Temperature, value)));
    Sensor replacement;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SensorRegistrationResult::Registered),
        static_cast<int>(f.sensors.registerSensor(replacement, SensorSchedule::periodic(1000))));
    f.sample(19);
    f.resolver.read(Temperature, value);
    float number = 0;
    TEST_ASSERT_TRUE(value.value.tryGetFloatingPoint(number));
    TEST_ASSERT_FLOAT_WITHIN(0.001F, 19, number);

    f.actuatorSlots[0].enabled = false;
    TEST_ASSERT_TRUE(f.actuators.rebuild(f.actuatorSlots));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::UnknownReference), static_cast<int>(f.resolver.read(Output, value)));
    f.actuatorSlots[0].enabled = true;
    TEST_ASSERT_TRUE(f.actuators.rebuild(f.actuatorSlots));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::Available), static_cast<int>(f.resolver.read(Output, value)));
    bool on = true;
    TEST_ASSERT_TRUE(value.value.tryGetBoolean(on));
    TEST_ASSERT_FALSE(on);

    f.controllerSlots[0].enabled = false;
    TEST_ASSERT_TRUE(f.controllers.rebuild(f.controllerSlots));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::UnknownReference), static_cast<int>(f.resolver.read(Reason, value)));
    f.controllerSlots[0].enabled = true;
    TEST_ASSERT_TRUE(f.controllers.rebuild(f.controllerSlots));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::Available), static_cast<int>(f.resolver.read(Reason, value)));
    const PropertyEnumOption* option = nullptr;
    TEST_ASSERT_TRUE(value.value.tryGetEnumeration(option));
    TEST_ASSERT_EQUAL_STRING("off_threshold", option->stableCode);
    // A different implementation in the same slot must not keep its old reason binding.
    f.controllerSlots[0].implementation = ControllerImplementation::Blink;
    auto& blink = f.controllerSlots[0].implementationConfiguration.blink;
    blink.targetActuatorId = 1;
    blink.onDurationMs = 100;
    blink.offDurationMs = 100;
    TEST_ASSERT_TRUE(f.controllers.rebuild(f.controllerSlots));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(PropertyReadResult::UnknownReference), static_cast<int>(f.resolver.read(Reason, value)));
    // Drop the borrowed local sensor before its lifetime ends.
    f.sensors.clear();
}

void test_routes_configurable_values_and_resolves_deletion_live() {
    Fixture f;
    Preferences().clear();
    ConfigurationService cfg; cfg.loadConfiguration();
    ValueRuntime runtime(cfg); runtime.begin();
    EnumValueConfiguration definition; definition.id = 1; definition.name = "Mode";
    definition.options = {{"auto", "Automatic"}, {"manual", "Manual"}}; definition.defaultCode = "auto";
    TEST_ASSERT_TRUE(runtime.saveDefinition(definition, true));
    ValuePropertyReader values(runtime);
    PropertyResolver resolver(f.sensors, f.measurements, f.actuators, f.controllers, nullptr, &values);
    const PropertyReference ref(PropertyComponentKind::Value, 1, "state");
    PropertyDescription description; PropertySnapshot snapshot;
    TEST_ASSERT_TRUE(resolver.describe(ref, description));
    TEST_ASSERT_TRUE(resolver.read(ref, snapshot) == PropertyReadResult::Available);
    const PropertyEnumOption* option = nullptr;
    TEST_ASSERT_TRUE(snapshot.value.tryGetEnumeration(option));
    TEST_ASSERT_EQUAL_STRING("auto", option->stableCode);
    runtime.remove(1);
    TEST_ASSERT_FALSE(resolver.describe(ref, description));
    TEST_ASSERT_TRUE(resolver.read(ref, snapshot) == PropertyReadResult::UnknownReference);
}


void test_rain_controller_properties_are_typed_and_status_survives_invalid_input() {
    ControllerRuntimeInfo info; info.id=2; info.implementation=ControllerImplementation::RainDetector;
    info.running=true; info.rainDetector.rain=RainDetectorRainState::Active;
    info.rainDetector.heating=true; info.rainDetector.valid=false; info.rainWettingCount=42;
    RainDetectorPropertyReader reader(info);
    PropertySnapshot value; bool flag=false; uint32_t count=0;
    PropertyReference ref(PropertyComponentKind::Controller,2,"rain");
    const PropertyEnumOption* state=nullptr;
    TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::Available);
    TEST_ASSERT_TRUE(value.valid); TEST_ASSERT_TRUE(value.value.tryGetEnumeration(state));
    TEST_ASSERT_EQUAL_STRING("active",state->stableCode);
    ref.propertyKey="valid"; TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::Available);
    TEST_ASSERT_TRUE(value.value.tryGetBoolean(flag)); TEST_ASSERT_FALSE(flag);
    ref.propertyKey="heater_percent"; TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::Available);
    TEST_ASSERT_TRUE(value.value.tryGetUnsignedInteger(count)); TEST_ASSERT_EQUAL_UINT32(100,count);
    ref.propertyKey="wetting_count";
    TEST_ASSERT_EQUAL_STRING("[ 42]",formatPropertyText(reader,ref,"[%3u]").text);
    info.rainDetector.rain=RainDetectorRainState::EndEstimated;
    ref.propertyKey="rain"; TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::Available);
    TEST_ASSERT_TRUE(value.value.tryGetEnumeration(state)); TEST_ASSERT_EQUAL_STRING("end_estimated",state->stableCode);
    ref.componentId=3; TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::UnknownReference); TEST_ASSERT_FALSE(value.valid);
}

void test_rain_controller_values_route_through_shared_resolver() {
    Fixture f;
    ControllerFactory factory(f.measurements,f.actuators,f.clock,f.log,nullptr,&f.sensors);
    ControllerRuntime controllers(factory,f.log);
    f.controllerSlots[0].implementation=ControllerImplementation::RainDetector;
    f.controllerSlots[0].implementationConfiguration.rainDetector.sourceSensorId=1;
    f.controllerSlots[0].implementationConfiguration.rainDetector.targetActuatorId=1;
    TEST_ASSERT_TRUE(controllers.initialize(f.controllerSlots));
    PropertyResolver resolver(f.sensors,f.measurements,f.actuators,controllers);
    PropertyReference reference(PropertyComponentKind::Controller,1,"running");
    PropertySnapshot value; bool running=false;
    TEST_ASSERT_TRUE(resolver.read(reference,value)==PropertyReadResult::Available);
    TEST_ASSERT_TRUE(value.value.tryGetBoolean(running)); TEST_ASSERT_TRUE(running);
    controllers.stopController(1);
    TEST_ASSERT_TRUE(resolver.read(reference,value)==PropertyReadResult::Available);
    TEST_ASSERT_TRUE(value.value.tryGetBoolean(running)); TEST_ASSERT_FALSE(running);
}

void test_rain_timestamp_properties_use_text_and_no_value_before_event_or_sync() {
    ControllerRuntimeInfo info; info.id=1; info.implementation=ControllerImplementation::RainDetector;
    RainDetectorPropertyReader reader(info);
    PropertyReference ref(PropertyComponentKind::Controller,1,"rain_start");
    PropertyDescription description; PropertySnapshot value;
    TEST_ASSERT_TRUE(reader.describe(ref,description)); TEST_ASSERT_TRUE(description.valueKind==PropertyValueKind::Text);
    TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::NoValue);
    info.rainStart.occurred=true;
    TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::NoValue);
    info.rainStart.hasTimestamp=true; info.rainStart.timestamp=1800000000;
    TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::Available);
    TEST_ASSERT_TRUE(value.hasTimestamp); TEST_ASSERT_EQUAL(1800000000,value.timestamp);
    const char* text=nullptr; TEST_ASSERT_TRUE(value.value.tryGetText(text)); TEST_ASSERT_EQUAL_UINT(19,strlen(text));
    TEST_ASSERT_EQUAL_STRING(text,formatPropertyText(reader,ref,"%s").text);
    ref.propertyKey="rain_end"; TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::NoValue);
    info.rainEnd=info.rainStart; info.rainEnd.timestamp+=10;
    TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::Available); TEST_ASSERT_EQUAL(1800000010,value.timestamp);
    ref.propertyKey="rain_end_detected"; info.rainEndDetected=info.rainEnd; info.rainEndDetected.timestamp+=60;
    TEST_ASSERT_TRUE(reader.read(ref,value)==PropertyReadResult::Available); TEST_ASSERT_EQUAL(1800000070,value.timestamp);
}
void test_selector_display_tracks_mode_decision_and_output_independently() {
    Fixture f;
    Preferences().clear();
    ConfigurationService cfg; cfg.loadConfiguration();
    ValueRuntime modes(cfg); modes.begin();
    EnumValueConfiguration def;
    def.id = 1; def.name = "Mode"; def.defaultCode = "auto";
    def.options = {{"auto", "Automatic"}, {"cistern", "Zisterne"}, {"mains", "Hauswasser"}};
    TEST_ASSERT_TRUE(modes.saveDefinition(def, true));
    ValuePropertyReader values(modes);
    ControllerFactory factory(f.measurements, f.actuators, f.clock, f.log, &modes);
    ControllerRuntime controllers(factory, f.log);
    auto& threshold = f.controllerSlots[0].implementationConfiguration.threshold;
    threshold.decisionOnly = true; threshold.targetActuatorId = 0;
    auto& slot = f.controllerSlots[1];
    slot.enabled = true; slot.name = "Selector"; slot.implementation = ControllerImplementation::Selector;
    auto& config = slot.implementationConfiguration.selector;
    config.modeValueId = 1; config.automaticControllerId = 1; config.targetActuatorId = 1;
    config.automaticCode = "auto"; config.onCode = "cistern"; config.offCode = "mains";
    TEST_ASSERT_TRUE(controllers.initialize(f.controllerSlots));
    PropertyResolver resolver(f.sensors, f.measurements, f.actuators, controllers, nullptr, &values);
    const auto kind = PropertyComponentKind::Controller;
    PropertyDescription description;
    size_t count;
    const auto keys = SelectorPropertyReader::keys(count);
    TEST_ASSERT_EQUAL_UINT(5, count);
    for (size_t i = 0; i < count; ++i) {
        TEST_ASSERT_TRUE(resolver.describe({kind, 2, keys[i]}, description));
        TEST_ASSERT_EQUAL_STRING(keys[i], description.stableKey);
    }
    TEST_ASSERT_FALSE(resolver.describe({kind, 2, "reason"}, description));
    TEST_ASSERT_FALSE(resolver.describe({kind, 1, "mode"}, description));
    TEST_ASSERT_TRUE(resolver.describe({kind, 2, "mode"}, description));
    TEST_ASSERT_EQUAL_UINT(3, description.enumOptionCount);
    TEST_ASSERT_EQUAL_STRING("cistern", description.enumOptions[1].stableCode);
    TEST_ASSERT_EQUAL_STRING("Zisterne", description.enumOptions[1].displayText);
    DisplayPage page;
    page.formats[0] = "%s %s";
    page.sources[0][0] = "controller/2/mode";
    page.sources[0][1] = "controller/2/decision";
    DisplayEnumTranslation label;
    label.code = "auto"; label.text = "AUTO"; page.enumTranslations.push_back(label);
    label.source = 1; label.code = "on"; label.text = "EIN"; page.enumTranslations.push_back(label);
    page.formats[1] = "%s %s %s";
    page.sources[1][0] = "controller/2/running";
    page.sources[1][1] = "controller/2/target_available";
    page.sources[1][2] = "controller/2/pending";
    for (size_t i = 0; i < 3; ++i) { page.labels[1][i].trueText = "1"; page.labels[1][i].falseText = "0"; }
    TEST_ASSERT_EQUAL_STRING("AUTO Unknown", formatDisplayLine(resolver, page, 0).value.text);
    f.sample(27); controllers.loop();
    const auto writes = gpioWrites;
    TEST_ASSERT_EQUAL_STRING("AUTO EIN", formatDisplayLine(resolver, page, 0).value.text);
    TEST_ASSERT_EQUAL_STRING("1 1 0", formatDisplayLine(resolver, page, 1).value.text);
    TEST_ASSERT_EQUAL_UINT(writes, gpioWrites);
    TEST_ASSERT_TRUE(modes.set(1, "mains") == ValueCommandResult::Changed);
    controllers.loop();
    TEST_ASSERT_EQUAL_STRING("Hauswasser Off", formatDisplayLine(resolver, page, 0).value.text);
    f.actuatorSlots[0].enabled = false;
    TEST_ASSERT_TRUE(f.actuators.rebuild(f.actuatorSlots));
    TEST_ASSERT_TRUE(modes.set(1, "cistern") == ValueCommandResult::Changed);
    controllers.loop();
    TEST_ASSERT_EQUAL_STRING("Zisterne EIN", formatDisplayLine(resolver, page, 0).value.text);
    TEST_ASSERT_EQUAL_STRING("1 0 1", formatDisplayLine(resolver, page, 1).value.text);
    controllers.stopController(2);
    TEST_ASSERT_EQUAL_STRING("0 0 0", formatDisplayLine(resolver, page, 1).value.text);
    TEST_ASSERT_EQUAL_STRING("Zisterne Unknown", formatDisplayLine(resolver, page, 0).value.text);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_selector_display_tracks_mode_decision_and_output_independently);
    RUN_TEST(test_rain_timestamp_properties_use_text_and_no_value_before_event_or_sync);
    RUN_TEST(test_rain_controller_properties_are_typed_and_status_survives_invalid_input);
    RUN_TEST(test_rain_controller_values_route_through_shared_resolver);
    RUN_TEST(test_routes_configurable_values_and_resolves_deletion_live);
    RUN_TEST(test_routes_all_categories_with_same_id_and_preserves_types);
    RUN_TEST(test_unknown_reference_resets_previous_output);
    RUN_TEST(test_same_resolver_survives_removal_and_replacement);
    return UNITY_END();
}
