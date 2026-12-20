#include <Arduino.h>
#include <unity.h>

#include <cstring>
#include <string>
#include <vector>

#include "ActuatorRuntime.h"
#include "SeaLevelPressureSensor.h"
#include "SolarPositionSensor.h"
#include "HumidityDerivedSensor.h"
#include "HomeAssistantDiscoveryPublisher.h"

using namespace EnvNode;

HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*, size_t length) { return length; }
void pinMode(unsigned char, int) {}
void digitalWrite(unsigned char, int) {}

namespace {

class TestLogger : public ILogger {
public:
    void begin(unsigned long) override {}
    void println(const char*) override {}
    void printf(const char*, ...) override {}
};

class TestConfigurationService : public IConfigurationService {
public:
    Configuration configuration;
    void loadConfiguration() override {}
    const Configuration& getConfiguration() const override { return configuration; }
    Locale getLocale() const override { return configuration.locale.locale; }
    bool setDeviceName(const String&) override { return false; }
    bool setNetworkConfiguration(const NetworkConfiguration&, bool) override { return false; }
    bool setWifiSSID(const String&) override { return false; }
    bool setWifiPassword(const String&) override { return false; }
    bool setMqttServer(const String&) override { return false; }
    bool setMqttPort(uint16_t) override { return false; }
    bool setMqttUsername(const String&) override { return false; }
    bool setMqttPassword(const String&) override { return false; }
    bool setTimezone(const String&) override { return false; }
    bool setNtpServer1(const String&) override { return false; }
    bool setNtpServer2(const String&) override { return false; }
    bool setLocale(Locale) override { return false; }
    bool setPresentationUnit(MeasurementType, PresentationUnit) override { return false; }
    bool setSensorSlotConfiguration(const SensorSlotConfiguration&) override { return false; }
    bool setActuatorSlotConfiguration(const ActuatorSlotConfiguration&) override { return false; }
    bool setControllerSlotConfiguration(const ControllerSlotConfiguration&) override { return false; }
    bool setDisplayConfiguration(const DisplayConfiguration&) override { return false; }
    bool setEnumValueDefinitions(const std::vector<EnumValueConfiguration>&) override { return false; }
    bool saveEnumValueCode(ValueId, const String&) override { return false; }
    bool resetToDefaults() override { return false; }
};

struct PublishedMessage {
    std::string topic;
    std::string payload;
    bool retained;
};

class TestMqttService : public IMqttService {
public:
    std::vector<PublishedMessage> messages;
    void begin() override {}
    void loop() override {}
    bool connected() const override { return true; }
    bool publish(const char* topic, const char* payload, bool retained) override {
        messages.push_back({topic, payload, retained});
        return true;
    }
    bool subscribe(const char*) override { return true; }
    void setMessageHandler(IMqttMessageHandler*) override {}
};

class TestTimeService : public ITimeService {
public:
    void begin() override {}
    void loop() override {}
    bool synchronized() const override { return false; }
    time_t now() const override { return 0; }
    bool localCivilTime(tm&) const override { return false; }
    String iso8601Utc() const override { return String(); }
    String iso8601Local() const override { return String(); }
    String iso8601Local(time_t) const override { return String(); }
    uint32_t epoch() const override { return 0; }
};

class TestClock : public IMonotonicClock {
public:
    uint32_t nowMs() const override { return 0; }
};

class TestMeasurementSink : public IMeasurementSink {
public:
    void emit(const Measurement&) override {}
};

class TestMeasurementObserver : public IMeasurementObserver {
public:
    void observe(const Measurement&, uint32_t) override {}
    void clear() override {}
};

struct Fixture {
    TestLogger logger;
    TestConfigurationService configuration;
    TestMqttService mqtt;
    TestTimeService time;
    TestClock clock;
    TestMeasurementSink sink;
    TestMeasurementObserver observer;
    SensorManager sensors;
    ActuatorFactory factory;
    ActuatorRuntime actuators;
    HomeAssistantDiscoveryPublisher publisher;

    Fixture()
        : sensors(time, clock, sink, observer)
        , factory(logger)
        , actuators(factory, logger)
        , publisher(logger, configuration, mqtt, sensors, actuators) {
        configuration.configuration.device.name = "Weather Station";
        for (size_t index = 0; index < MaxActuatorSlotCount; ++index) {
            ActuatorSlotConfiguration& slot = configuration.configuration.actuatorSlots[index];
            slot.slotId = static_cast<ActuatorId>(index + 1);
            slot.name = String("Actuator Slot ") + String(static_cast<unsigned int>(index + 1));
        }
    }

    void configure(
        size_t index,
        const char* name,
        ActuatorImplementation implementation,
        uint8_t gpio) {
        ActuatorSlotConfiguration& slot = configuration.configuration.actuatorSlots[index];
        slot.enabled = true;
        slot.name = name;
        slot.implementation = implementation;
        slot.hardware = HardwareResourceAssignment::gpioResource(GpioResource(gpio));
    }

    const std::string& publish() {
        TEST_ASSERT_TRUE(actuators.rebuild(configuration.configuration.actuatorSlots));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(DiscoveryRepublishResult::Published),
            static_cast<int>(publisher.republish()));
        return mqtt.messages.back().payload;
    }
};

void assertContains(const std::string& text, const char* expected) {
    TEST_ASSERT_NOT_NULL(strstr(text.c_str(), expected));
}

void test_on_off_actuator_is_discovered_as_switch() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    fixture.configure(0, "Irrigation Valve", ActuatorImplementation::GpioOnOff, 16);

    const std::string& payload = fixture.publish();

    assertContains(payload, "\"weatherstation_001122334455_actuator_1\":{\"p\":\"switch\"");
    assertContains(payload, "\"name\":\"Irrigation Valve\"");
    assertContains(payload, "\"command_topic\":\"envnode/Weather_Station/actuator/1/cmd/on_off\"");
    assertContains(payload, "\"state_topic\":\"envnode/Weather_Station/actuator/1/status/on_off\"");
    TEST_ASSERT_NULL(strstr(payload.c_str(), "brightness_command_topic"));
    TEST_ASSERT_EQUAL_UINT32(1, fixture.publisher.lastEntityCount());
}

void test_level_actuator_is_one_light_with_zero_to_one_hundred_brightness() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    fixture.configure(2, "Ventilation", ActuatorImplementation::GpioPwm, 17);

    const std::string& payload = fixture.publish();

    assertContains(payload, "\"weatherstation_001122334455_actuator_3\":{\"p\":\"light\"");
    assertContains(payload, "\"payload_on\":\"ON\",\"payload_off\":\"OFF\"");
    assertContains(payload, "\"on_command_type\":\"first\"");
    assertContains(payload, "\"brightness_command_topic\":\"envnode/Weather_Station/actuator/3/cmd/level\"");
    assertContains(payload, "\"brightness_state_topic\":\"envnode/Weather_Station/actuator/3/status/level\"");
    assertContains(payload, "\"brightness_scale\":100");
    TEST_ASSERT_EQUAL_UINT32(1, fixture.publisher.lastEntityCount());
}

void test_disabled_actuator_is_removed_from_discovery() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    fixture.configure(0, "Valve", ActuatorImplementation::GpioOnOff, 16);
    fixture.publish();
    fixture.mqtt.messages.clear();

    fixture.configuration.configuration.actuatorSlots[0].enabled = false;
    const std::string& payload = fixture.publish();

    TEST_ASSERT_NULL(strstr(payload.c_str(), "_actuator_1"));
    TEST_ASSERT_EQUAL_UINT32(2, fixture.mqtt.messages.size());
    assertContains(
        fixture.mqtt.messages[0].payload,
        "\"weatherstation_001122334455_actuator_1\":{\"p\":\"switch\"}");
    TEST_ASSERT_EQUAL_UINT32(0, fixture.publisher.lastEntityCount());
}

void test_platform_change_publishes_old_platform_tombstone_then_new_entity() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    fixture.configure(0, "Output", ActuatorImplementation::GpioOnOff, 16);
    fixture.publish();
    fixture.mqtt.messages.clear();

    fixture.configure(0, "Output", ActuatorImplementation::GpioPwm, 16);
    fixture.publish();

    TEST_ASSERT_EQUAL_UINT32(2, fixture.mqtt.messages.size());
    assertContains(
        fixture.mqtt.messages[0].payload,
        "\"weatherstation_001122334455_actuator_1\":{\"p\":\"switch\"}");
    assertContains(
        fixture.mqtt.messages[1].payload,
        "\"weatherstation_001122334455_actuator_1\":{\"p\":\"light\"");
}

class Barometer : public ISensor {
public:
    SensorId id() const override { return 3; }
    const char* type() const override { return "test"; }
    SensorProvenance provenance() const override { return SensorProvenance::Simulated; }
    SensorState state() const override { return SensorState::Ready; }
    bool supports(MeasurementType type) const override { return type == MeasurementType::AtmosphericPressure; }
    void begin() override {}
    SensorOperationResult service(IMeasurementSink&) override { return SensorOperationResult::NoData; }
    SensorOperationResult sample(IMeasurementSink&) override { return SensorOperationResult::NoData; }
};
void test_barometer_discovery_contains_separate_derived_pressure() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    fixture.configuration.configuration.presentation.atmosphericPressure = PresentationUnit::Hectopascal;
    Barometer sensor; SeaLevelPressureSensor composition;
    composition.bind(sensor, fixture.configuration.configuration.geoPosition);
    TEST_ASSERT_EQUAL(static_cast<int>(SensorRegistrationResult::Registered),
        static_cast<int>(fixture.sensors.registerSensor(composition, SensorSchedule::periodic(1000))));
    const std::string& payload = fixture.publish();
    assertContains(payload, "_sensor_3_atmospheric_pressure");
    assertContains(payload, "_sensor_3_sea_level_pressure");
    assertContains(payload, "Sea-level Pressure (derived)");
    assertContains(payload, "value_json.value if value_json.valid else none");
    assertContains(payload, "\"unit_of_measurement\":\"hPa\"");
    TEST_ASSERT_EQUAL_UINT32(2, fixture.publisher.lastEntityCount());
}

class Thermohygrometer : public Barometer {
public:
    bool supports(MeasurementType type) const override {
        return type == MeasurementType::Temperature || type == MeasurementType::RelativeHumidity;
    }
};
void test_humidity_derived_discovery_and_presentation() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    fixture.configuration.configuration.presentation.temperature = PresentationUnit::DegreeFahrenheit;
    Thermohygrometer sensor; HumidityDerivedSensor composition; composition.bind(sensor);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SensorRegistrationResult::Registered),
        static_cast<int>(fixture.sensors.registerSensor(composition, SensorSchedule::periodic(1000))));
    const std::string payload = fixture.publish();
    assertContains(payload, "_sensor_3_dew_point");
    assertContains(payload, "_sensor_3_absolute_humidity");
    assertContains(payload, "g/m\xC2\xB3");
    assertContains(payload, "\xC2\xB0" "F");
    TEST_ASSERT_EQUAL_UINT32(4,fixture.publisher.lastEntityCount());
}
void test_solar_discovery_last_bit_and_removal() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    SolarPositionSensor solar(16, fixture.configuration, fixture.time);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SensorRegistrationResult::Registered),
        static_cast<int>(fixture.sensors.registerSensor(solar, SensorSchedule::periodic(60000))));
    const std::string payload = fixture.publish();
    assertContains(payload, "_sensor_16_solar_azimuth");
    assertContains(payload, "_sensor_16_solar_elevation");
    assertContains(payload, "value_json.value if value_json.valid else none");
    TEST_ASSERT_EQUAL_UINT32(2,fixture.publisher.lastEntityCount());
    fixture.sensors.clear(); fixture.mqtt.messages.clear(); fixture.publish();
    TEST_ASSERT_EQUAL_UINT32(2,fixture.mqtt.messages.size());
    assertContains(fixture.mqtt.messages[0].payload, "_sensor_16_solar_elevation\":{\"p\":\"sensor\"}");
    TEST_ASSERT_EQUAL_UINT32(0,fixture.publisher.lastEntityCount());
}

void test_threshold_parameters_are_discovered_as_confirmed_numbers() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    auto& controller = fixture.configuration.configuration.controllerSlots[0];
    controller.enabled = true;
    controller.name = "Cistern hysteresis";
    controller.implementation = ControllerImplementation::Threshold;
    auto& threshold = controller.implementationConfiguration.threshold;
    threshold.decisionOnly = true;
    threshold.source = {7, MeasurementType::TankVolume};
    assertContains(fixture.publish(), "\"min\":0,\"max\":1000000000,\"step\":0.1,");
    threshold.onThresholdOptions.step = 0.5F;
    threshold.offThresholdOptions.step = 0.25F;
    const std::string fractional = fixture.publish();
    assertContains(fractional, "\"step\":0.5,");
    assertContains(fractional, "\"step\":0.25,");
    threshold.onThresholdOptions.step = threshold.offThresholdOptions.step = 25;
    const std::string payload = fixture.publish();
    const std::string number = "\"min\":0,\"max\":1000000000,\"step\":25,\"unit_of_measurement\":\"L\"";
    assertContains(payload, number.c_str());
    TEST_ASSERT_TRUE(payload.find(number, payload.find(number) + 1) != std::string::npos);
    assertContains(payload, "_controller_1_on_threshold\":{\"p\":\"number\"");
    assertContains(payload, "_controller_1_off_threshold\":{\"p\":\"number\"");
    assertContains(payload, "\"command_topic\":\"envnode/Weather_Station/controller/1/cmd/parameter/on_threshold\"");
    assertContains(payload, "\"state_topic\":\"envnode/Weather_Station/controller/1/parameter/on_threshold\"");
    assertContains(payload, "\"command_topic\":\"envnode/Weather_Station/controller/1/cmd/parameter/off_threshold\"");
    assertContains(payload, "\"state_topic\":\"envnode/Weather_Station/controller/1/parameter/off_threshold\"");
    assertContains(payload, "\"retain\":false,\"mode\":\"box\"");
    assertContains(payload, "\"unit_of_measurement\":\"L\"");
    assertContains(payload, "_controller_1_threshold_direction\":{\"p\":\"select\"");
    assertContains(payload, "\"options\":[\"on_above\",\"on_below\"]");
    assertContains(payload, "_controller_1_max_measurement_age_ms");
    assertContains(payload, "value_json.decision");
    assertContains(payload, "value_json.reason");
    TEST_ASSERT_EQUAL_UINT32(6, fixture.publisher.lastEntityCount());

    fixture.mqtt.messages.clear();
    controller.enabled = false;
    fixture.publish();
    TEST_ASSERT_EQUAL_UINT32(2, fixture.mqtt.messages.size());
    assertContains(fixture.mqtt.messages[0].payload, "_controller_1_on_threshold\":{\"p\":\"number\"}");
    assertContains(fixture.mqtt.messages[0].payload, "_controller_1_off_threshold\":{\"p\":\"number\"}");
    TEST_ASSERT_EQUAL_UINT32(0, fixture.publisher.lastEntityCount());
}

void test_system_uses_display_reader_and_large_discovery() {
    struct System : IPropertyReader {
        bool describe(const PropertyReference& ref, PropertyDescription& out) const override {
            out = {};
            out.displayName = ref.propertyKey;
            return ref.componentKind == PropertyComponentKind::System && ref.componentId == 1;
        }
        PropertyReadResult read(const PropertyReference& ref, PropertySnapshot& out) const override {
            out = {};
            if (strcmp(ref.propertyKey, "hostname")) return PropertyReadResult::NoValue;
            out.value = PropertyValue::text("Test node");
            out.valid = true;
            return PropertyReadResult::Available;
        }
    } system;
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    for (size_t i = 0; i < 4; ++i) {
        auto& slot = fixture.configuration.configuration.controllerSlots[i];
        slot.enabled = true;
        slot.name = "Rain";
        slot.implementation = ControllerImplementation::RainDetector;
    }
    HomeAssistantDiscoveryPublisher publisher(fixture.logger, fixture.configuration,
        fixture.mqtt, fixture.sensors, fixture.actuators, &system);
    publisher.loop();
    TEST_ASSERT_TRUE(fixture.mqtt.messages.size() >= 2);
    const auto& state = fixture.mqtt.messages.front();
    TEST_ASSERT_FALSE(state.retained);
    TEST_ASSERT_EQUAL_STRING("envnode/Weather_Station/system/1/status", state.topic.c_str());
    assertContains(state.payload, "\"hostname\":\"Test node\"");
    assertContains(state.payload, "\"date\":null");
    TEST_ASSERT_TRUE(state.payload.find("\"time\":") == std::string::npos);
    TEST_ASSERT_TRUE(state.payload.find("\"datetime\":") == std::string::npos);
    const auto& discovery = fixture.mqtt.messages.back().payload;
    assertContains(discovery, "value_json.hostname");
    assertContains(discovery, "value_json.date }}");
    TEST_ASSERT_TRUE(discovery.find("_system_time") == std::string::npos);
    TEST_ASSERT_TRUE(discovery.find("_system_datetime") == std::string::npos);
    assertContains(discovery, "_controller_4_rain_end_detected");
    TEST_ASSERT_TRUE(discovery.size() > 16384);
    TEST_ASSERT_EQUAL_UINT32(81, publisher.lastEntityCount());
}

void test_controller_type_change_removes_previous_inputs() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    auto& slot = fixture.configuration.configuration.controllerSlots[0];
    slot.enabled = true;
    slot.name = "Test";
    slot.implementation = ControllerImplementation::RainDetector;
    const auto rain = fixture.publish();
    assertContains(rain, "cmd/parameter/edge_ms");
    assertContains(rain, "\"command_template\":\"{{ value | int }}\"");
    assertContains(rain, "\"min\":250,\"max\":2000");
    assertContains(rain, "value_json.rain_end_detected");
    TEST_ASSERT_EQUAL_UINT32(18, fixture.publisher.lastEntityCount());
    fixture.mqtt.messages.clear();
    slot.implementation = ControllerImplementation::Blink;
    fixture.publish();
    TEST_ASSERT_EQUAL_UINT32(2, fixture.mqtt.messages.size());
    assertContains(fixture.mqtt.messages.front().payload, "_controller_1_edge_ms\":{\"p\":\"number\"}");
    assertContains(fixture.mqtt.messages.back().payload, "cmd/parameter/on_duration_ms");
    assertContains(fixture.mqtt.messages.back().payload, "cmd/parameter/off_duration_ms");
    TEST_ASSERT_EQUAL_UINT32(3, fixture.publisher.lastEntityCount());
}

void test_enum_value_discovery_uses_labels_and_protocol_codes() {
    Fixture fixture;
    fixture.actuators.initialize(fixture.configuration.configuration.actuatorSlots);
    StoredEnumValue value;
    value.definition.id = 42;
    value.definition.name = "Modus";
    value.definition.defaultCode = "auto";
    value.definition.options = {{"auto", "Automatik"}, {"hauswasser", "Hauswasser"}, {"zisterne", "Zisterne"}};
    fixture.configuration.configuration.values.push_back(value);
    const std::string payload = fixture.publish();
    assertContains(payload, R"(_value_42":{"p":"select")");
    assertContains(payload, R"("command_topic":"envnode/Weather_Station/value/42/cmd/state")");
    assertContains(payload, R"("state_topic":"envnode/Weather_Station/value/42/status/state")");
    assertContains(payload, R"("options":["Automatik","Hauswasser","Zisterne"])");
    assertContains(payload, R"(\"Automatik\":\"auto\")");
    assertContains(payload, R"(\"auto\":\"Automatik\")");
    TEST_ASSERT_EQUAL_UINT32(1, fixture.publisher.lastEntityCount());

    fixture.configuration.configuration.values.clear();
    fixture.mqtt.messages.clear();
    fixture.publish();
    TEST_ASSERT_EQUAL_UINT32(2, fixture.mqtt.messages.size());
    assertContains(fixture.mqtt.messages[0].payload, R"(_value_42":{"p":"select"})");
    TEST_ASSERT_EQUAL_UINT32(0, fixture.publisher.lastEntityCount());
}

} // namespace

void setUp() {}
void tearDown() {}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_system_uses_display_reader_and_large_discovery);
    RUN_TEST(test_controller_type_change_removes_previous_inputs);
    RUN_TEST(test_threshold_parameters_are_discovered_as_confirmed_numbers);
    RUN_TEST(test_enum_value_discovery_uses_labels_and_protocol_codes);
    RUN_TEST(test_humidity_derived_discovery_and_presentation);
    RUN_TEST(test_solar_discovery_last_bit_and_removal);
    RUN_TEST(test_barometer_discovery_contains_separate_derived_pressure);
    RUN_TEST(test_on_off_actuator_is_discovered_as_switch);
    RUN_TEST(test_level_actuator_is_one_light_with_zero_to_one_hundred_brightness);
    RUN_TEST(test_disabled_actuator_is_removed_from_discovery);
    RUN_TEST(test_platform_change_publishes_old_platform_tombstone_then_new_entity);
    return UNITY_END();
}
