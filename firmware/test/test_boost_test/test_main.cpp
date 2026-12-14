// EnvNode: see repository LICENSE.
#include <unity.h>
#include <cstring>
#include <vector>
#include "BoostTestController.h"
#include "BoostTestWebRoutes.h"
#include "AnalogHydroPressureDescriptor.h"
#include "DuoRelayDescriptor.h"
#include "ModuleDescriptorProvisioningService.h"
using namespace EnvNode;
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*,size_t n){return n;}
void pinMode(unsigned char,int) {}
void digitalWrite(unsigned char,int) {}
struct Clock : IMonotonicClock {uint32_t now=0;uint32_t nowMs() const override{return now;}};
struct Log : ILogger {void begin(unsigned long) override{} void println(const char*) override{} void printf(const char*,...) override{}};
struct Storage : IIdentityStorage {
    uint8_t bytes[4096];Storage(){std::memset(bytes,0xFF,sizeof(bytes));}
    bool read(uint16_t a,uint8_t* out,size_t n) override{if(a+n>4096)return false;std::memcpy(out,bytes+a,n);return true;}
    bool write(uint16_t a,const uint8_t* in,size_t n) override{if(a+n>4096)return false;std::memcpy(bytes+a,in,n);return true;}
};
struct Write {uint8_t pin;bool high;};
static std::vector<Write> writes;static bool outputWorks=true;
bool output(GpioResource pin,bool high){writes.push_back({pin.number,high});return outputWorks;}
struct Pages : IWebPagePresenter {
    String body;int status=0;
    Locale webLocale() const override{return Locale::GermanGermany;}
    void sendPage(const char*,const char*,const String& content,int code,bool) override{body=content;status=code;}
};
struct Fixture {
    Storage a,b;HardwareDescriptorStore sa{a},sb{b};ModuleDiscoveryService modules{sa,sb};
    Clock clock;Log log;BoostTestController controller{modules,clock,log,output,output};
    ModuleDescriptorProvisioningService provisioning{sa,sb,modules};
    WebServer server{80};Pages pages;BoostTestWebRoutes routes{server,pages,controller};
    Fixture(){writes.clear();outputWorks=true;routes.registerRoutes(server);}
    void provision(ModuleSlot slot=ModuleSlot::A,bool hydro=true,uint8_t instance=1,
        AnalogHydroPressureDescriptor::Revision revision=AnalogHydroPressureDescriptor::Revision::Rev06){
        uint8_t payload[1536];size_t size=0;ModuleManufacturingData m;m.instanceId[0]=instance;
        auto encoded=hydro?AnalogHydroPressureDescriptor::encode(m,payload,sizeof(payload),size,revision):DuoRelayDescriptor::encode(m,payload,sizeof(payload),size);
        TEST_ASSERT_EQUAL(CompactCborStatus::Success,encoded);
        TEST_ASSERT_EQUAL(ModuleDescriptorProvisioningStatus::Success,provisioning.provision(slot,payload,size,true).status);
    }
    String token(ModuleSlot slot=ModuleSlot::A){char text[33];TEST_ASSERT_TRUE(controller.identity(slot,text));return String(text);}
};
void test_off_by_default_and_reject_wrong_module_slot_or_token(){
    Fixture f;TEST_ASSERT_FALSE(f.controller.active());TEST_ASSERT_EQUAL_UINT(0,writes.size());
    TEST_ASSERT_FALSE(f.controller.start(ModuleSlot::A,"bad"));
    f.provision(ModuleSlot::A,false);char token[33];TEST_ASSERT_FALSE(f.controller.identity(ModuleSlot::A,token));
    f.provision();TEST_ASSERT_FALSE(f.controller.start(ModuleSlot::B,f.token().c_str()));
    TEST_ASSERT_FALSE(f.controller.start(ModuleSlot::A,"stale"));TEST_ASSERT_EQUAL_UINT(0,writes.size());
}
void test_bounded_run_no_extension_and_explicit_off(){
    Fixture f;f.provision();auto token=f.token();
    TEST_ASSERT_TRUE(f.controller.start(ModuleSlot::A,token.c_str()));
    TEST_ASSERT_TRUE(writes.back().high);
    TEST_ASSERT_EQUAL_UINT(boardModuleSlot(currentBoardProfile(),ModuleSlot::A)->auxGpio2.number,writes.back().pin);
    f.clock.now=15000;TEST_ASSERT_FALSE(f.controller.start(ModuleSlot::A,token.c_str()));
    TEST_ASSERT_EQUAL_UINT(15000,f.controller.remainingMs());
    f.clock.now=29999;f.controller.service();TEST_ASSERT_TRUE(f.controller.active());
    f.clock.now=30000;f.controller.service();TEST_ASSERT_FALSE(f.controller.active());TEST_ASSERT_FALSE(writes.back().high);
    TEST_ASSERT_TRUE(f.controller.start(ModuleSlot::A,token.c_str()));f.controller.stop();
    TEST_ASSERT_FALSE(f.controller.active());TEST_ASSERT_FALSE(writes.back().high);
}
void test_slot_b_wraparound_output_failure_and_identity_change(){
    Fixture f;f.provision(ModuleSlot::B,true,1,AnalogHydroPressureDescriptor::Revision::Rev08);auto token=f.token(ModuleSlot::B);f.clock.now=UINT32_MAX-100;
    TEST_ASSERT_TRUE(f.controller.start(ModuleSlot::B,token.c_str()));
    TEST_ASSERT_EQUAL_UINT(boardModuleSlot(currentBoardProfile(),ModuleSlot::B)->auxGpio2.number,writes.back().pin);
    f.clock.now+=30000;f.controller.service();TEST_ASSERT_FALSE(f.controller.active());TEST_ASSERT_FALSE(writes.back().high);
    outputWorks=false;TEST_ASSERT_FALSE(f.controller.start(ModuleSlot::B,token.c_str()));TEST_ASSERT_FALSE(writes.back().high);
    outputWorks=true;TEST_ASSERT_TRUE(f.controller.start(ModuleSlot::B,token.c_str()));
    f.provision(ModuleSlot::B, true, 2, AnalogHydroPressureDescriptor::Revision::Rev08);
    TEST_ASSERT_EQUAL_STRING(token.c_str(), f.token(ModuleSlot::B).c_str());

    // Reprovisioning preserves the EEPROM identity; a replacement module has a new one.
    std::memset(f.b.bytes, 0xFF, sizeof(f.b.bytes));
    f.provision(ModuleSlot::B, true, 2, AnalogHydroPressureDescriptor::Revision::Rev08);
    f.controller.service();
    TEST_ASSERT_FALSE(f.controller.active());
    TEST_ASSERT_FALSE(writes.back().high);
}
void test_http_get_never_enables_post_is_validated_and_off_works(){
    Fixture f;f.provision();auto token=f.token();
    TEST_ASSERT_TRUE(f.server.request("/diagnostics/boost",HTTP_GET));
    TEST_ASSERT_NOT_NULL(strstr(f.pages.body.c_str(),"30 Sekunden"));TEST_ASSERT_FALSE(f.controller.active());
    TEST_ASSERT_FALSE(f.server.request("/diagnostics/boost/on",HTTP_GET));
    f.server.arguments={{"slot","C"},{"instance",token}};f.server.request("/diagnostics/boost/on",HTTP_POST);
    TEST_ASSERT_EQUAL(409,f.pages.status);TEST_ASSERT_FALSE(f.controller.active());
    f.server.arguments={{"slot","A"},{"instance","old"}};f.server.request("/diagnostics/boost/on",HTTP_POST);
    TEST_ASSERT_EQUAL(409,f.pages.status);TEST_ASSERT_FALSE(f.controller.active());
    f.server.arguments={{"slot","A"},{"instance",token}};f.server.request("/diagnostics/boost/on",HTTP_POST);
    TEST_ASSERT_EQUAL(200,f.pages.status);TEST_ASSERT_TRUE(f.controller.active());
    TEST_ASSERT_NOT_NULL(strstr(f.pages.body.c_str()," disabled"));
    f.server.arguments.clear();f.server.request("/diagnostics/boost/off",HTTP_POST);
    TEST_ASSERT_EQUAL(200,f.pages.status);TEST_ASSERT_FALSE(f.controller.active());TEST_ASSERT_FALSE(writes.back().high);
}
void test_continuous_supply_requires_enabled_ads1115_and_rev08() {
    Fixture f;
    SensorSlotConfiguration sensors[MaxSensorSlotCount];
    auto& sensor = sensors[4];
    sensor.implementation = SensorImplementation::Ads1115;
    sensor.probeSupply = ProbeSupply::SlotA;
    f.provision();
    sensor.enabled = true;
    f.controller.updateContinuousSupply(sensors);
    TEST_ASSERT_EQUAL_UINT(0, writes.size()); // Rev. 0.6 remains bench-only.

    f.provision(ModuleSlot::A, true, 2, AnalogHydroPressureDescriptor::Revision::Rev08);
    uint8_t channel = 0xFF;
    TEST_ASSERT_TRUE(f.modules.ads1115Channel(ModuleSlot::A, channel));
    TEST_ASSERT_EQUAL_UINT8(0, channel);
    sensor.enabled = false;
    f.controller.updateContinuousSupply(sensors);
    TEST_ASSERT_EQUAL_UINT(0, writes.size());
    sensor.enabled = true;
    f.controller.updateContinuousSupply(sensors);
    TEST_ASSERT_TRUE(f.controller.continuousActive(ModuleSlot::A));
    TEST_ASSERT_EQUAL_UINT(boardModuleSlot(currentBoardProfile(), ModuleSlot::A)->auxGpio2.number, writes.back().pin);
    TEST_ASSERT_TRUE(writes.back().high);
    TEST_ASSERT_FALSE(f.controller.start(ModuleSlot::A, f.token().c_str()));
    f.clock.now += 60000;
    f.controller.service();
    f.controller.updateContinuousSupply(sensors);
    TEST_ASSERT_EQUAL_UINT(1, writes.size());

    sensor.enabled = false;
    f.controller.updateContinuousSupply(sensors);
    TEST_ASSERT_FALSE(f.controller.continuousActive(ModuleSlot::A));
    TEST_ASSERT_FALSE(writes.back().high);
}
int main(int,char**){UNITY_BEGIN();RUN_TEST(test_off_by_default_and_reject_wrong_module_slot_or_token);RUN_TEST(test_bounded_run_no_extension_and_explicit_off);RUN_TEST(test_slot_b_wraparound_output_failure_and_identity_change);RUN_TEST(test_http_get_never_enables_post_is_validated_and_off_works);RUN_TEST(test_continuous_supply_requires_enabled_ads1115_and_rev08);return UNITY_END();}
