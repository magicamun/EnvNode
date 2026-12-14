// EnvNode: see repository LICENSE.
#include <unity.h>
#include "Ads1115Sensor.h"
#include "CisternVolumeSensor.h"
#include "MeasurementSnapshotCache.h"
#include "MqttTopic.h"
#include "ConfigurationService.h"
#include "ConfigurationBackup.h"
#include "AnalogHydroPressureDescriptor.h"
#include "HardwareDescriptorCodec.h"
#include "ModuleDeviceInventory.h"
#include "ModuleSafeOutputs.h"
#include "ModuleDescriptorProvisioningService.h"
#include <cstring>
#include "HardwareDescriptorCompatibility.h"
#include <vector>
using namespace EnvNode;
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*,size_t n) {return n;}
void pinMode(unsigned char,int) {}
void digitalWrite(unsigned char,int) {}
struct Clock : IMonotonicClock {uint32_t now=0; uint32_t nowMs() const override {return now;}};
struct Bus : II2CBusProvider {TwoWire wires[2]; TwoWire* wire(I2CBus b) override {return static_cast<unsigned>(b)<2?&wires[static_cast<unsigned>(b)]:nullptr;}};
struct Sink : IMeasurementSink {std::vector<Measurement> values; void emit(const Measurement& m) override {values.push_back(m);}};
struct Recorder : IDiagnosticRecorder {unsigned records=0; DiagnosticEvent last{"none"}; bool enabled(DiagnosticSource) const override {return true;} DiagnosticRecordResult record(DiagnosticSource,const DiagnosticEvent& e) override {last=e;++records;return DiagnosticRecordResult::Accepted;}};
void test_all_routes_single_shot_and_voltage() {
    for (unsigned bus=0;bus<2;++bus) for(unsigned address=0x48;address<=0x4B;++address) {
        Clock clock;Bus buses;Sink sink;Recorder recorder;
        Ads1115Sensor sensor(1,I2CResource(static_cast<I2CBus>(bus),address),buses,clock,recorder);
        sensor.begin();sensor.sample(sink);
        auto& wire=buses.wires[bus];
        TEST_ASSERT_EQUAL_UINT8(address,wire.transmissions[0].address);
        TEST_ASSERT_EQUAL_UINT8(1,wire.transmissions[0].bytes[0]);
        TEST_ASSERT_EQUAL_UINT8(0xC3,wire.transmissions[0].bytes[1]);
        TEST_ASSERT_EQUAL_UINT8(0x83,wire.transmissions[0].bytes[2]);
        sensor.service(sink);TEST_ASSERT_EQUAL_UINT(0,wire.requests);
        wire.scriptedReads.push_back({0xC3,0x83});wire.scriptedReads.push_back({0x12,0xC0});
        clock.now=10;sensor.service(sink);
        TEST_ASSERT_EQUAL_UINT(1,sink.values.size());TEST_ASSERT_TRUE(sink.values[0].valid);
        TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(MeasurementType::InputVoltage),static_cast<unsigned>(sink.values[0].type));
        TEST_ASSERT_EQUAL_UINT(1,recorder.records);
        TEST_ASSERT_EQUAL_INT(4800,recorder.last.field(2).integer);
        TEST_ASSERT_FLOAT_WITHIN(0.000001,0.6,recorder.last.field(4).number);
        TEST_ASSERT_EQUAL_STRING("none",recorder.last.field(5).text);
    }
}
void test_each_single_ended_mux_channel() {
    for (uint8_t channel = 0; channel < 4; ++channel) {
        Clock clock;
        Bus buses;
        Sink sink;
        Recorder recorder;
        Ads1115Sensor sensor(5, I2CResource(I2CBus::I2C1, 0x4A), buses, clock, recorder, channel);
        sensor.begin();
        sensor.sample(sink);
        auto& wire = buses.wires[1];
        const uint8_t high = static_cast<uint8_t>(0xC3 + (channel << 4));
        TEST_ASSERT_EQUAL_UINT8(high, wire.transmissions[0].bytes[1]);
        wire.scriptedReads.push_back({high, 0x83});
        wire.scriptedReads.push_back({0x12, 0xC0});
        clock.now = 10;
        sensor.service(sink);
        TEST_ASSERT_TRUE(sink.values.back().valid);
        TEST_ASSERT_EQUAL_UINT(high * 256U + 0x83U, recorder.last.field(3).integer);
    }
    Clock clock;
    Bus buses;
    Sink sink;
    Recorder recorder;
    Ads1115Sensor unavailable(5, I2CResource(I2CBus::I2C1, 0x4A), buses, clock, recorder,
        DescriptorDevice::NoAds1115Channel);
    unavailable.begin();
    unavailable.sample(sink);
    TEST_ASSERT_FALSE(sink.values.back().valid);
    TEST_ASSERT_TRUE(buses.wires[1].transmissions.empty());
}

void test_faults_and_recovery() {
    Clock clock;Bus buses;Sink sink;Recorder recorder;auto& wire=buses.wires[0];
    Ads1115Sensor sensor(1,I2CResource(I2CBus::I2C0,0x48),buses,clock,recorder);sensor.begin();
    wire.defaultResult=2;sensor.sample(sink);TEST_ASSERT_FALSE(sink.values.back().valid);
    wire.defaultResult=0;sensor.sample(sink);clock.now=10;
    wire.scriptedReads.push_back({0x43,0x83});sensor.service(sink);TEST_ASSERT_EQUAL_UINT(1,sink.values.size());
    clock.now=100;wire.scriptedReads.push_back({0x43,0x83});sensor.service(sink);
    TEST_ASSERT_EQUAL_STRING("conversion_timeout",recorder.last.field(4).text);
    sensor.sample(sink);clock.now=110;wire.scriptedReads.push_back({0xC3,0x83});wire.scriptedReads.push_back({0xFF,0xFF});sensor.service(sink);
    TEST_ASSERT_TRUE(sink.values.back().valid);TEST_ASSERT_EQUAL_INT(-1,recorder.last.field(2).integer);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(SensorState::Ready),static_cast<unsigned>(sensor.state()));
    sensor.sample(sink);clock.now=120;wire.scriptedReads.push_back({0xC3});sensor.service(sink);
    TEST_ASSERT_FALSE(sink.values.back().valid);
    sensor.sample(sink);clock.now=130;wire.scriptedReads.push_back({0xC1,0x83});sensor.service(sink);
    TEST_ASSERT_FALSE(sink.values.back().valid);
    sensor.sample(sink);clock.now=140;wire.scriptedReads.push_back({0xC3,0x83});wire.scriptedReads.push_back({0x7F,0xFF});sensor.service(sink);
    TEST_ASSERT_FALSE(sink.values.back().valid);
}
void test_configuration_routes_persist_and_reject_invalid_address() {
    ConfigurationService service;service.loadConfiguration();service.resetToDefaults();
    auto slot=service.getConfiguration().sensorSlots[4];slot.enabled=true;slot.name="ADC";
    slot.implementation=SensorImplementation::Ads1115;slot.schedule=SensorSchedule::periodic(1000);
    for(unsigned bus=0;bus<2;++bus)for(unsigned address=0x48;address<=0x4B;++address){
        slot.hardware=HardwareResourceAssignment::i2cResource(I2CResource(static_cast<I2CBus>(bus),address));
        TEST_ASSERT_TRUE(service.setSensorSlotConfiguration(slot));
        ConfigurationService loaded;loaded.loadConfiguration();auto saved=loaded.getConfiguration().sensorSlots[4];
        TEST_ASSERT_EQUAL_UINT(address,saved.hardware.i2c.address);TEST_ASSERT_EQUAL_UINT(bus,static_cast<unsigned>(saved.hardware.i2c.bus));
        TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(SensorImplementation::Ads1115),static_cast<unsigned>(saved.implementation));
    }
    String backup;TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(),false,"0.8.7",backup));
    Configuration candidate;bool passwords=false;
    TEST_ASSERT_TRUE(decodeConfigurationBackup(backup,service.getConfiguration(),candidate,passwords));
    TEST_ASSERT_EQUAL_UINT(0x4B,candidate.sensorSlots[4].hardware.i2c.address);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(SensorImplementation::Ads1115),static_cast<unsigned>(candidate.sensorSlots[4].implementation));
    slot.probeSupply = ProbeSupply::SlotA;
    TEST_ASSERT_TRUE(service.setSensorSlotConfiguration(slot));
    ConfigurationService reloaded;
    reloaded.loadConfiguration();
    TEST_ASSERT_EQUAL(ProbeSupply::SlotA, reloaded.getConfiguration().sensorSlots[4].probeSupply);
    TEST_ASSERT_TRUE(decodeConfigurationBackup(backup, reloaded.getConfiguration(), candidate, passwords));
    TEST_ASSERT_EQUAL(ProbeSupply::Off, candidate.sensorSlots[4].probeSupply);
    TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(), false, "0.8.15", backup));
    TEST_ASSERT_TRUE(decodeConfigurationBackup(backup, service.getConfiguration(), candidate, passwords));
    TEST_ASSERT_EQUAL(ProbeSupply::SlotA, candidate.sensorSlots[4].probeSupply);
    std::vector<uint8_t> record;
    TEST_ASSERT_TRUE(encodeConfigurationRecord(service.getConfiguration(), record));
    TEST_ASSERT_TRUE(decodeConfigurationRecord(record, Configuration(), candidate));
    TEST_ASSERT_EQUAL(ProbeSupply::SlotA, candidate.sensorSlots[4].probeSupply);
    slot.ads1115.channel = 3;
    TEST_ASSERT_TRUE(service.setSensorSlotConfiguration(slot));
    ConfigurationService withChannel;
    withChannel.loadConfiguration();
    TEST_ASSERT_EQUAL_UINT8(3, withChannel.getConfiguration().sensorSlots[4].ads1115.channel);
    TEST_ASSERT_TRUE(decodeConfigurationBackup(backup, withChannel.getConfiguration(), candidate, passwords));
    TEST_ASSERT_EQUAL_UINT8(0, candidate.sensorSlots[4].ads1115.channel);
    slot.ads1115.module = Ads1115Module::SlotB;
    TEST_ASSERT_FALSE(service.setSensorSlotConfiguration(slot)); // Supply is on A.
    slot.ads1115.module = Ads1115Module::SlotA;
    TEST_ASSERT_TRUE(service.setSensorSlotConfiguration(slot));
    TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(), false, "0.8.15", backup));
    TEST_ASSERT_TRUE(decodeConfigurationBackup(backup, service.getConfiguration(), candidate, passwords));
    TEST_ASSERT_TRUE(slot.ads1115 == candidate.sensorSlots[4].ads1115);
    TEST_ASSERT_TRUE(encodeConfigurationRecord(service.getConfiguration(), record));
    TEST_ASSERT_TRUE(decodeConfigurationRecord(record, Configuration(), candidate));
    TEST_ASSERT_TRUE(slot.ads1115 == candidate.sensorSlots[4].ads1115);
    slot.hardware.i2c.address=0x47;TEST_ASSERT_FALSE(service.setSensorSlotConfiguration(slot));
    slot.hardware.i2c.address=0x4C;TEST_ASSERT_FALSE(service.setSensorSlotConfiguration(slot));
}
void test_descriptor_identity_reserves_enable_not_adc_route() {
    uint8_t payload[1536];size_t size=0;ModuleManufacturingData data;data.instanceId[0]=1;
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(CompactCborStatus::Success),static_cast<unsigned>(AnalogHydroPressureDescriptor::encode(data,payload,sizeof(payload),size)));
    HardwareDescriptor descriptor;
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(HardwareDescriptorDecodeStatus::Valid),static_cast<unsigned>(HardwareDescriptorCodec::decode(payload,size,HardwareDescriptorObjectKind::Module,descriptor)));
    TEST_ASSERT_TRUE(descriptor.typeId.equals("org.envnode.module.analog-hydro-pressure"));
    TEST_ASSERT_EQUAL_UINT8(6,descriptor.hardwareRevision.minor);TEST_ASSERT_EQUAL_UINT(1,descriptor.deviceCount);
    TEST_ASSERT_TRUE(descriptor.requirements[0].resource.equals("AUX_GPIO2"));
    for(size_t i=0;i<descriptor.requirementCount;++i)TEST_ASSERT_FALSE(descriptor.requirements[i].hasI2cAddress);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(HardwareDescriptorCompatibilityStatus::Compatible),static_cast<unsigned>(evaluateModuleDescriptorCompatibility(descriptor,{0,8,7},currentBoardProfile(),ModuleSlot::A).status));
}
struct MemoryStorage : IIdentityStorage {
    uint8_t data[4096]; MemoryStorage() {std::memset(data,0xFF,sizeof(data));}
    bool read(uint16_t a,uint8_t* out,size_t n) override {if(a+n>sizeof(data))return false;std::memcpy(out,data+a,n);return true;}
    bool write(uint16_t a,const uint8_t* in,size_t n) override {if(a+n>sizeof(data))return false;std::memcpy(data+a,in,n);return true;}
};
static std::vector<uint8_t> safePins;
void test_provisioning_holds_only_module_enable_low() {
    MemoryStorage a,b;HardwareDescriptorStore sa(a),sb(b);ModuleDiscoveryService discovery(sa,sb);
    ModuleDescriptorProvisioningService service(sa,sb,discovery,[](const ModuleDiscoveryService& d){
        applyModuleSafeOutputs(d,currentBoardProfile(),[](GpioResource p){safePins.push_back(p.number);});
    });
    safePins.clear();uint8_t payload[1536];size_t size=0;ModuleManufacturingData m;m.instanceId[0]=1;
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(CompactCborStatus::Success),static_cast<unsigned>(AnalogHydroPressureDescriptor::encode(m,payload,sizeof(payload),size)));
    auto rejected=service.provision(ModuleSlot::A,payload,size,false);
    TEST_ASSERT_EQUAL_UINT(0,safePins.size());
    auto result=service.provision(ModuleSlot::A,payload,size,true);
    TEST_ASSERT_EQUAL_UINT(static_cast<unsigned>(ModuleDescriptorProvisioningStatus::Success),static_cast<unsigned>(result.status));
    TEST_ASSERT_EQUAL_UINT(1,safePins.size());
    TEST_ASSERT_EQUAL_UINT(boardModuleSlot(currentBoardProfile(),ModuleSlot::A)->auxGpio2.number,safePins[0]);
    TEST_ASSERT_TRUE(discovery.ownsHardware(HardwareResourceAssignment::gpioResource(GpioResource(safePins[0]))));
    uint8_t channel = 0xFF;
    TEST_ASSERT_TRUE(discovery.ads1115Channel(ModuleSlot::A, channel));
    TEST_ASSERT_EQUAL_UINT8(0, channel);
    TEST_ASSERT_FALSE(discovery.ads1115Channel(ModuleSlot::B, channel));
    TEST_ASSERT_FALSE(discovery.ownsHardware(HardwareResourceAssignment::i2cResource(I2CResource(I2CBus::I2C1,0x49))));
    auto* module=const_cast<ModuleDiscoveryResult*>(discovery.result(ModuleSlot::A));
    module->descriptor.devices[0].safeLevelHigh=true;safePins.clear();
    applyModuleSafeOutputs(discovery,currentBoardProfile(),[](GpioResource p){safePins.push_back(p.number);});
    TEST_ASSERT_EQUAL_UINT(0,safePins.size());

}
void test_cistern_volume_overflow_rest_volume_and_sensor_fault() {
    Clock clock;
    clock.now = 100;
    MeasurementSnapshotCache measurements;
    CisternCalibration calibration;
    calibration.source = 5;
    calibration.emptyMv = 600;
    calibration.fullMv = 2000;
    calibration.emptyLitres = 200;
    calibration.fullLitres = 5000;
    CisternVolumeSensor sensor(6, calibration, measurements, clock, 1000);
    Sink sink;
    Measurement voltage;
    voltage.source = 5;
    voltage.type = MeasurementType::InputVoltage;
    voltage.valid = true;
    voltage.quality = MeasurementQuality::Good;
    auto sample = [&](float volts) {
        voltage.value = MeasurementValue::floatingPoint(volts);
        measurements.observe(voltage, clock.now);
        sink.values.clear();
        sensor.sample(sink);
        TEST_ASSERT_EQUAL_UINT(2, sink.values.size());
        TEST_ASSERT_EQUAL(MeasurementType::TankVolume, sink.values[0].type);
        TEST_ASSERT_EQUAL(MeasurementType::TankFillPercent, sink.values[1].type);
    };
    float value = 0;
    sample(2.07F);
    TEST_ASSERT_TRUE(sink.values[0].valid && sink.values[1].valid);
    TEST_ASSERT_TRUE(sink.values[0].value.tryGetFloatingPoint(value));
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 5240, value);
    TEST_ASSERT_TRUE(sink.values[1].value.tryGetFloatingPoint(value));
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 104.8F, value);
    sample(0.6F);
    TEST_ASSERT_TRUE(sink.values[0].value.tryGetFloatingPoint(value));
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 200, value);
    sample(0.5F);
    TEST_ASSERT_TRUE(sink.values[0].value.tryGetFloatingPoint(value));
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 200, value);
    TEST_ASSERT_TRUE(sink.values[1].value.tryGetFloatingPoint(value));
    TEST_ASSERT_FLOAT_WITHIN(0.01F, 4, value);
    sample(0.0F);
    TEST_ASSERT_FALSE(sink.values[0].valid || sink.values[1].valid);
    TEST_ASSERT_EQUAL(ValueKind::None, sink.values[0].value.kind());
    sample(3.4F);
    TEST_ASSERT_FALSE(sink.values[0].valid || sink.values[1].valid);
    sample(2.0F);
    TEST_ASSERT_TRUE(sink.values[0].valid);
    clock.now += 3001;
    sink.values.clear();
    sensor.sample(sink);
    TEST_ASSERT_FALSE(sink.values[0].valid || sink.values[1].valid);
    TEST_ASSERT_EQUAL_STRING("tank_volume", mqttMeasurementTypeTopic(MeasurementType::TankVolume));
    TEST_ASSERT_EQUAL_STRING("tank_fill_percent", mqttMeasurementTypeTopic(MeasurementType::TankFillPercent));
}

void test_cistern_slot_configuration_and_backup() {
    ConfigurationService service;
    service.loadConfiguration();
    service.resetToDefaults();
    auto source = service.getConfiguration().sensorSlots[4];
    source.enabled = true;
    source.name = "ADC";
    source.implementation = SensorImplementation::Ads1115;
    source.schedule = SensorSchedule::periodic(1000);
    source.hardware = HardwareResourceAssignment::i2cResource(I2CResource(I2CBus::I2C1, 0x4A));
    TEST_ASSERT_TRUE(service.setSensorSlotConfiguration(source));

    auto slot = service.getConfiguration().sensorSlots[5];
    slot.enabled = true;
    slot.name = "Cistern";
    slot.implementation = SensorImplementation::CisternVolume;
    slot.schedule = SensorSchedule::periodic(1000);
    slot.cistern.source = 4;
    slot.cistern.emptyMv = 600;
    slot.cistern.fullMv = 1990;
    slot.cistern.emptyLitres = 200;
    slot.cistern.fullLitres = 5000;
    TEST_ASSERT_FALSE(service.setSensorSlotConfiguration(slot));
    slot.cistern.source = 5;
    slot.cistern.emptyMv = 20;
    TEST_ASSERT_FALSE(service.setSensorSlotConfiguration(slot));
    slot.cistern.emptyMv = 600;
    TEST_ASSERT_TRUE(service.setSensorSlotConfiguration(slot));

    auto controller = service.getConfiguration().controllerSlots[0];
    controller.name = "Cistern thresholds";
    controller.implementation = ControllerImplementation::Threshold;
    controller.enabled = true;
    auto& threshold = controller.implementationConfiguration.threshold;
    threshold.decisionOnly = true;
    threshold.source = {slot.slotId, MeasurementType::TankVolume};
    threshold.onThreshold = 500.0F;
    threshold.offThreshold = 300.0F;
    TEST_ASSERT_TRUE(service.setControllerSlotConfiguration(controller));

    ConfigurationService reloaded;
    reloaded.loadConfiguration();
    TEST_ASSERT_TRUE(slot.cistern == reloaded.getConfiguration().sensorSlots[5].cistern);
    String backup;
    Configuration restored;
    bool passwords = false;
    TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(), false, "0.8.15", backup));
    TEST_ASSERT_TRUE(decodeConfigurationBackup(backup, restored, restored, passwords));
    TEST_ASSERT_TRUE(slot.cistern == restored.sensorSlots[5].cistern);
    std::vector<uint8_t> record;
    TEST_ASSERT_TRUE(encodeConfigurationRecord(service.getConfiguration(), record));
    TEST_ASSERT_TRUE(decodeConfigurationRecord(record, Configuration(), restored));
    TEST_ASSERT_TRUE(slot.cistern == restored.sensorSlots[5].cistern);

    slot.cistern.fullMv = slot.cistern.emptyMv;
    TEST_ASSERT_FALSE(service.setSensorSlotConfiguration(slot));
}
int main(int,char**) {UNITY_BEGIN();RUN_TEST(test_provisioning_holds_only_module_enable_low);RUN_TEST(test_all_routes_single_shot_and_voltage);RUN_TEST(test_each_single_ended_mux_channel);RUN_TEST(test_faults_and_recovery);RUN_TEST(test_configuration_routes_persist_and_reject_invalid_address);RUN_TEST(test_descriptor_identity_reserves_enable_not_adc_route);RUN_TEST(test_cistern_volume_overflow_rest_volume_and_sensor_fault);RUN_TEST(test_cistern_slot_configuration_and_backup);return UNITY_END();}
