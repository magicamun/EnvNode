// EnvNode-owned: see repository LICENSE.
#include <unity.h>
#include "Dac7571Actuator.h"
#include "ActuatorRuntime.h"
#include "ConfigurationService.h"
#include "ConfigurationBackup.h"
#include "IDiagnosticRecorder.h"
#include "ConfigurationTestStorage.h"
using namespace EnvNode;
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*,size_t n){return n;}
void pinMode(unsigned char,int){}
void digitalWrite(unsigned char,int){}
class Log:public ILogger{public:void begin(unsigned long)override{}void println(const char*)override{}void printf(const char*,...)override{}};
class Buses:public II2CBusProvider{public:TwoWire wire0,wire1;bool available=true;TwoWire* wire(I2CBus bus)override{return available?(bus==I2CBus::I2C0?&wire0:&wire1):nullptr;}};
class Recorder:public IDiagnosticRecorder{public:bool valid=true;unsigned calls=0;bool enabled(DiagnosticSource)const override{return true;}DiagnosticRecordResult record(DiagnosticSource,const DiagnosticEvent& event)override{valid=valid&&event.valid();++calls;return DiagnosticRecordResult::Accepted;}};
Log logger;
auto hw(I2CBus bus=I2CBus::I2C0,uint8_t address=0x4c)->HardwareResourceAssignment{return HardwareResourceAssignment::i2cResource(I2CResource(bus,address));}
ActuatorLevel level(unsigned n){ActuatorLevel l;TEST_ASSERT_TRUE(ActuatorLevel::tryCreate(n,l));return l;}
void setUp(){clearConfigurationTestStorage();installDiagnosticRecorder(nullptr);}
void tearDown(){installDiagnosticRecorder(nullptr);}
void test_zero_boot_protocol_levels_shutdown_and_diagnostics(){
 Buses b;Recorder recorder;installDiagnosticRecorder(&recorder);Dac7571Actuator a(hw(),b,logger,1);
 TEST_ASSERT_EQUAL(ActuatorOperationResult::Completed,a.begin());
 TEST_ASSERT_EQUAL(1,b.wire0.transmissions.size());
 TEST_ASSERT_EQUAL_HEX8(0x4c,b.wire0.transmissions[0].address);
 TEST_ASSERT_EQUAL(2,b.wire0.transmissions[0].bytes.size());TEST_ASSERT_EQUAL(0,b.wire0.transmissions[0].bytes[0]);TEST_ASSERT_EQUAL(0,b.wire0.transmissions[0].bytes[1]);
 TEST_ASSERT_EQUAL(ActuatorOperationResult::Completed,a.setLevel(level(50)));
 TEST_ASSERT_EQUAL_HEX8(0x08,b.wire0.transmissions.back().bytes[0]);TEST_ASSERT_EQUAL_HEX8(0,b.wire0.transmissions.back().bytes[1]);
 const auto count=b.wire0.transmissions.size();a.setLevel(level(50));TEST_ASSERT_EQUAL(count,b.wire0.transmissions.size());
 TEST_ASSERT_EQUAL(ActuatorOperationResult::Completed,a.setState(OnOffState::On));TEST_ASSERT_EQUAL_HEX8(0x0f,b.wire0.transmissions.back().bytes[0]);TEST_ASSERT_EQUAL_HEX8(0xff,b.wire0.transmissions.back().bytes[1]);
 TEST_ASSERT_EQUAL(ActuatorOperationResult::Completed,a.shutdown());TEST_ASSERT_EQUAL(0,b.wire0.transmissions.back().bytes[0]);TEST_ASSERT_EQUAL(0,b.wire0.transmissions.back().bytes[1]);TEST_ASSERT_FALSE(a.initialized());TEST_ASSERT_TRUE(recorder.valid);TEST_ASSERT_EQUAL(4,recorder.calls);
}
void test_i2c_failures_never_claim_success_or_off_and_zero_can_be_retried(){
 Buses b;Dac7571Actuator a(hw(I2CBus::I2C1,0x4d),b,logger);
 b.wire1.defaultResult=2;TEST_ASSERT_EQUAL(ActuatorOperationResult::HardwareFailure,a.begin());TEST_ASSERT_FALSE(a.initialized());
 b.wire1.defaultResult=0;TEST_ASSERT_EQUAL(ActuatorOperationResult::Completed,a.begin());a.setLevel(level(25));
 b.wire1.defaultResult=2;TEST_ASSERT_EQUAL(ActuatorOperationResult::HardwareFailure,a.shutdown());TEST_ASSERT_EQUAL(25,a.level().percent());TEST_ASSERT_TRUE(a.initialized());
 b.wire1.defaultResult=0;const auto failedCount=b.wire1.transmissions.size();
 TEST_ASSERT_EQUAL(ActuatorOperationResult::Completed,a.setLevel(level(25)));TEST_ASSERT_EQUAL(failedCount+1,b.wire1.transmissions.size());
 TEST_ASSERT_EQUAL(ActuatorOperationResult::Completed,a.shutdown());TEST_ASSERT_EQUAL(0,a.level().percent());
 TEST_ASSERT_EQUAL(0,b.wire0.transmissions.size());
 b.available=false;TEST_ASSERT_EQUAL(ActuatorOperationResult::HardwareFailure,a.begin());
 b.available=true;b.wire1.writeLimit=1;TEST_ASSERT_EQUAL(ActuatorOperationResult::HardwareFailure,a.begin());
}
void test_broadcast_and_unrelated_addresses_are_rejected_without_writes(){
 Buses b;
 for(auto address:{0x48,0x49,0x50}){Dac7571Actuator a(hw(I2CBus::I2C0,address),b,logger);TEST_ASSERT_EQUAL(ActuatorOperationResult::InvalidHardwareResource,a.begin());}
 TEST_ASSERT_EQUAL(0,b.wire0.transmissions.size());
}
void test_i2c_actuator_persists_bus_address_and_rebuilds_off(){
 ConfigurationService config;config.loadConfiguration();config.resetToDefaults();
 auto slot=config.getConfiguration().actuatorSlots[0];slot.enabled=true;slot.name="DAC current setpoint";slot.implementation=ActuatorImplementation::Dac7571;slot.hardware=hw(I2CBus::I2C1,0x4d);
 TEST_ASSERT_TRUE(config.setActuatorSlotConfiguration(slot));
 ConfigurationService loaded;loaded.loadConfiguration();const auto& saved=loaded.getConfiguration().actuatorSlots[0];
 TEST_ASSERT_EQUAL(ActuatorImplementation::Dac7571,saved.implementation);TEST_ASSERT_EQUAL(HardwareResourceKind::I2C,saved.hardware.kind);TEST_ASSERT_EQUAL(I2CBus::I2C1,saved.hardware.i2c.bus);TEST_ASSERT_EQUAL_HEX8(0x4d,saved.hardware.i2c.address);
 String backup;Configuration candidate;bool passwords=false;
 TEST_ASSERT_TRUE(encodeConfigurationBackup(loaded.getConfiguration(),false,"test",backup));
 TEST_ASSERT_TRUE(decodeConfigurationBackup(backup,loaded.getConfiguration(),candidate,passwords));
 TEST_ASSERT_EQUAL(ActuatorImplementation::Dac7571,candidate.actuatorSlots[0].implementation);
 TEST_ASSERT_EQUAL_HEX8(0x4d,candidate.actuatorSlots[0].hardware.i2c.address);
 TEST_ASSERT_EQUAL(I2CBus::I2C1,candidate.actuatorSlots[0].hardware.i2c.bus);
 Buses b;ActuatorFactory factory(logger,&b);ActuatorRuntime runtime(factory,logger);runtime.initialize(loaded.getConfiguration().actuatorSlots);
 TEST_ASSERT_EQUAL(ActuatorOperationResult::Completed,runtime.levelActuator(1)->setLevel(level(50)));
 TEST_ASSERT_TRUE(runtime.rebuild(loaded.getConfiguration().actuatorSlots));TEST_ASSERT_EQUAL(0,runtime.levelActuator(1)->level().percent());
 slot.hardware=hw(I2CBus::I2C1,0x48);TEST_ASSERT_FALSE(config.setActuatorSlotConfiguration(slot));
}
void test_broadcast_alias_conflicts_with_other_users_but_two_dacs_can_share_bus(){
 ConfigurationService config;config.loadConfiguration();config.resetToDefaults();
 auto slot=config.getConfiguration().actuatorSlots[0];slot.enabled=true;slot.name="DAC";slot.implementation=ActuatorImplementation::Dac7571;slot.hardware=hw();
 TEST_ASSERT_TRUE(config.setActuatorSlotConfiguration(slot));
 auto second=slot;second.slotId=2;second.hardware=hw(I2CBus::I2C0,0x4d);TEST_ASSERT_TRUE(config.setActuatorSlotConfiguration(second));
 config.setModuleHardwareResolver([](const HardwareResourceAssignment& h){
  return h.kind==HardwareResourceKind::I2C && h.i2c.bus==I2CBus::I2C0 && h.i2c.address==0x48;
 });
 TEST_ASSERT_FALSE(config.setActuatorSlotConfiguration(slot));
 // The same peripheral on a different bus does not conflict.
 slot.hardware=hw(I2CBus::I2C1);second.enabled=false;
 config.setModuleHardwareResolver({});TEST_ASSERT_TRUE(config.setActuatorSlotConfiguration(second));
 TEST_ASSERT_TRUE(config.setActuatorSlotConfiguration(slot));
 config.setModuleHardwareResolver([](const HardwareResourceAssignment& h){
  return h.kind==HardwareResourceKind::I2C && h.i2c.bus==I2CBus::I2C0 && h.i2c.address==0x48;
 });
 TEST_ASSERT_TRUE(config.setActuatorSlotConfiguration(slot));
}
int main(int,char**){UNITY_BEGIN();RUN_TEST(test_zero_boot_protocol_levels_shutdown_and_diagnostics);RUN_TEST(test_i2c_failures_never_claim_success_or_off_and_zero_can_be_retried);RUN_TEST(test_broadcast_and_unrelated_addresses_are_rejected_without_writes);RUN_TEST(test_i2c_actuator_persists_bus_address_and_rebuilds_off);RUN_TEST(test_broadcast_alias_conflicts_with_other_users_but_two_dacs_can_share_bus);return UNITY_END();}
