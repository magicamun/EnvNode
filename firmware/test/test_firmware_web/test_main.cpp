// EnvNode: see repository LICENSE.
#include <unity.h>
#include "FirmwareWebRoutes.h"
#include "FirmwareTarget.h"
#include "Update.h"
#include "UploadByteReader.h"
#include <cstring>
using namespace EnvNode;
UpdateClass Update;
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*, size_t n) { return n; }
void pinMode(unsigned char, int) {}
void digitalWrite(unsigned char, int) {}
void setUp() { Update = UpdateClass(); }
void tearDown() {}
struct Logger : ILogger {
 void begin(unsigned long) override {} void println(const char*) override {} void printf(const char*, ...) override {}
};
struct Pages : IWebPagePresenter {
 bool moved=false;
 const char* script=nullptr;
 bool sendStaticContent(const char*, const char* bytes) override {script=bytes;return true;}
 void sendPage(const char*, const char*, String&& c, int s, bool) override {status=s;content=std::move(c);moved=true;}
 int status=0; String content; bool defer=false;std::function<void()> completion;
 void afterResponse(std::function<void()> action) override {if(defer)completion=std::move(action);else action();}
 Locale webLocale() const override { return Locale::EnglishUnitedKingdom; }
 void sendPage(const char*, const char*, const String& c, int s, bool) override { status=s;content=c; }
};
struct Restart : IDeviceRestart {
 bool pending=false, responseBeforeRestart=false; int executions=0; Pages& pages; WebServer& server;
 Restart(Pages& p, WebServer& s):pages(p),server(s){}
 void requestDeviceRestart() override {pending=true;}
 bool deviceRestartPending() const override {return pending;}
 void performDeviceRestart() override {++executions;responseBeforeRestart=pages.status==200 && server.clientState.flushes==1;}
};
struct Fixture {
 WebServer server{80}; Logger logger; Pages pages; Restart restart{pages,server}; OTAService ota{logger,restart};
 bool resetOk=true; int resets=0;
 FirmwareWebRoutes routes{server,pages,ota,restart,{"0.7.0","identity","1","abc","branch<test>","now","clean",false},
  [this](){++resets;return resetOk;}, [](double value,uint8_t digits){return String(static_cast<float>(value),digits);}};
 Fixture(){routes.registerRoutes(server);}
 void event(HTTPUploadStatus status){server.uploadState.status=status;server.uploadEvent("/firmware/upload");}
 void start(){server.uploadState.name="firmware";server.uploadState.filename="firmware.bin";server.arguments["firmwareSize"]="512";event(UPLOAD_FILE_START);}
};

void test_page_and_route_inventory(){
    Fixture f;
    TEST_ASSERT_EQUAL(5,f.server.routes.size());
    f.server.request("/firmware",HTTP_GET);
    TEST_ASSERT_EQUAL(200,f.pages.status);
    TEST_ASSERT_NOT_NULL(strstr(f.pages.content.c_str(),"branch&lt;test&gt;"));
    TEST_ASSERT_NOT_NULL(strstr(f.pages.content.c_str(),"/firmware/upload"));
    TEST_ASSERT_NOT_NULL(strstr(f.pages.content.c_str(),"<progress id='otaBar'"));
    TEST_ASSERT_TRUE(f.pages.moved);
    TEST_ASSERT_LESS_THAN_UINT32(4096, f.pages.content.length());
    TEST_ASSERT_NOT_NULL(strstr(f.pages.content.c_str(),"src='/firmware-upload.js' data-installed='EnvNode' data-lang='en'"));
    TEST_ASSERT_NOT_NULL(strstr(f.pages.content.c_str(),"data-device-marker='EnvNode:Device1' data-tester-marker='EnvNode:Tester1' data-chip='0'"));
    TEST_ASSERT_NULL(strstr(f.pages.content.c_str(),"xhr.upload.onprogress"));
    TEST_ASSERT_TRUE(f.server.request("/firmware-upload.js",HTTP_GET));
    TEST_ASSERT_NOT_NULL(f.pages.script);
    TEST_ASSERT_NOT_NULL(strstr(f.pages.script,"xhr.upload.onprogress"));
    TEST_ASSERT_NOT_NULL(strstr(f.pages.script,"Waiting for firmware verification"));
}

void test_explicit_restart_flushes_response_first(){
    Fixture f;
    f.server.request("/restart",HTTP_POST);
    TEST_ASSERT_TRUE(f.restart.pending);
    TEST_ASSERT_EQUAL(1,f.restart.executions);
    TEST_ASSERT_TRUE(f.restart.responseBeforeRestart);}

void test_explicit_restart_and_reset_wait_for_deferred_response() {
    for(const auto* route:{"/restart","/factory-reset"}) {
        Fixture f;f.pages.defer=true;
        f.server.request(route,HTTP_POST);
        TEST_ASSERT_TRUE(f.restart.pending);TEST_ASSERT_EQUAL_UINT(0,f.restart.executions);
        TEST_ASSERT_TRUE(static_cast<bool>(f.pages.completion));
        f.pages.completion();
        TEST_ASSERT_EQUAL_UINT(1,f.restart.executions);TEST_ASSERT_TRUE(f.restart.responseBeforeRestart);
    }
}
void test_failed_reset_never_restarts(){
    Fixture f;
    f.resetOk=false;
    f.server.request("/factory-reset",HTTP_POST);
    TEST_ASSERT_EQUAL(1,f.resets);
    TEST_ASSERT_EQUAL(400,f.pages.status);
    TEST_ASSERT_EQUAL(0,f.restart.executions);
    TEST_ASSERT_FALSE(f.restart.pending);}

void test_successful_reset_restarts_after_response(){
    Fixture f;
    f.server.request("/factory-reset",HTTP_POST);
    TEST_ASSERT_EQUAL(1,f.resets);
    TEST_ASSERT_TRUE(f.restart.responseBeforeRestart);}

void test_busy_upload_blocks_reset_and_restart(){
    Fixture f;
    f.start();
    f.server.request("/factory-reset",HTTP_POST);
    TEST_ASSERT_EQUAL(400,f.pages.status);
    TEST_ASSERT_EQUAL(0,f.resets);
    f.server.request("/restart",HTTP_POST);
    TEST_ASSERT_EQUAL(400,f.pages.status);
    TEST_ASSERT_EQUAL(0,f.restart.executions);}

void test_successful_upload_stages_without_restart(){
    Fixture f;
    f.start();
    f.server.uploadState.currentSize=512;
    f.server.uploadState.buf[0]=0xe9;
    memcpy(f.server.uploadState.buf+FirmwareHardwareOffset,ENVNODE_OTA_TARGET_MARKER,FirmwareHardwareSize);
    memcpy(f.server.uploadState.buf+FirmwareTargetOffset,"EnvNode:Device1",16);
    f.event(UPLOAD_FILE_WRITE);
    f.event(UPLOAD_FILE_END);
    f.server.request("/firmware/upload",HTTP_POST);
    TEST_ASSERT_EQUAL(200,f.pages.status);
    TEST_ASSERT_NOT_NULL(strstr(f.pages.content.c_str(),"data-ota-result='staged'"));
    TEST_ASSERT_TRUE(f.ota.firmwareStaged());
    TEST_ASSERT_TRUE(f.restart.pending);
    TEST_ASSERT_EQUAL(0,f.restart.executions);
    TEST_ASSERT_NOT_NULL(strstr(f.pages.content.c_str(),webText(f.pages.webLocale(),TextId::RestartLater)));}

void test_renamed_tester_unmarked_and_short_images_are_rejected(){
    Fixture f;
    for(int i=0;i<3;++i){
        f.start();
        auto& upload=f.server.uploadState;
        upload.filename="envnode-0.9.1.bin";
        upload.buf[0]=0xe9;
        upload.currentSize=i==2?300:512;
        memset(upload.buf+FirmwareTargetOffset,0,16);
        if(i!=1)memcpy(upload.buf+FirmwareTargetOffset,i==0?"EnvNode:Tester1":"EnvNode:Device1",16);
        f.event(UPLOAD_FILE_WRITE);
        f.event(UPLOAD_FILE_END);
        f.server.request("/firmware/upload",HTTP_POST);
        TEST_ASSERT_EQUAL(400,f.pages.status);
        TEST_ASSERT_EQUAL(0,f.ota.bytesReceived());
        TEST_ASSERT_EQUAL(0,Update.ends);
        TEST_ASSERT_FALSE(f.restart.pending);
        TEST_ASSERT_FALSE(f.ota.busy());
    }
}
void test_invalid_file_is_rejected(){
    Fixture f;
    f.server.uploadState.name="firmware";
    f.server.uploadState.filename="wrong.txt";
    f.event(UPLOAD_FILE_START);
    f.server.request("/firmware/upload",HTTP_POST);
    TEST_ASSERT_EQUAL(400,f.pages.status);
    TEST_ASSERT_NOT_NULL(strstr(f.pages.content.c_str(),"data-ota-result='failed'"));
    TEST_ASSERT_EQUAL(0,Update.begins);
    TEST_ASSERT_EQUAL(0,f.restart.executions);}

void test_abort_never_stages_or_restarts(){
    Fixture f;
    f.start();
    f.event(UPLOAD_FILE_ABORTED);
    f.server.request("/firmware/upload",HTTP_POST);
    TEST_ASSERT_EQUAL(400,f.pages.status);
    TEST_ASSERT_FALSE(f.ota.firmwareStaged());
    TEST_ASSERT_EQUAL(0,f.restart.executions);}
struct UploadClient {
    uint32_t start = millis();
    uint32_t wait = UploadIdleMs + 1;
    bool open = true;
    int read() { return open && uint32_t(millis()-start) >= wait ? 0xFF : -1; }
    bool connected() { return open; }
    void stop() { open=false; }
};
void test_idle_upload_exits_across_clock_wrap_and_allows_retry(){
    Fixture f;
    f.start();
    const auto saved=arduinoTestMillis();
    arduinoTestMillis()=UINT32_MAX-100;
    UploadClient stalled;
    TEST_ASSERT_EQUAL(-1,readUploadByte(stalled));
    TEST_ASSERT_FALSE(stalled.open);
    TEST_ASSERT_EQUAL_UINT32(UploadIdleMs,uint32_t(millis()-stalled.start));
    arduinoTestMillis()=saved;
    f.event(UPLOAD_FILE_ABORTED);
    TEST_ASSERT_EQUAL(1,Update.aborts);
    TEST_ASSERT_FALSE(f.ota.busy());
    TEST_ASSERT_FALSE(f.restart.pending);
    f.start();
    TEST_ASSERT_TRUE(f.ota.busy());
    f.event(UPLOAD_FILE_ABORTED);
}
void test_upload_wait_is_per_gap_and_disconnect_is_immediate(){
    UploadClient client;
    client.wait=UploadIdleMs-2;
    for(int i=0;i<2;++i){
        client.start=millis();
        TEST_ASSERT_EQUAL(255,readUploadByte(client));
        TEST_ASSERT_TRUE(client.open);
    }
    client.stop();
    const auto stopped=millis();
    TEST_ASSERT_EQUAL(-1,readUploadByte(client));
    TEST_ASSERT_EQUAL_UINT32(stopped,millis());
}
#include "FirmwareSwitchChecks.h"
void test_switch_requires_exact_confirmation_for_known_target(){
    Fixture f;
    checkFirmwareSwitch(f.server,f.ota,"EnvNode:Tester1","Tester");
}
int main(){UNITY_BEGIN();
    RUN_TEST(test_switch_requires_exact_confirmation_for_known_target);
    RUN_TEST(test_idle_upload_exits_across_clock_wrap_and_allows_retry);
    RUN_TEST(test_upload_wait_is_per_gap_and_disconnect_is_immediate);
    RUN_TEST(test_page_and_route_inventory);
    RUN_TEST(test_explicit_restart_flushes_response_first);
    RUN_TEST(test_explicit_restart_and_reset_wait_for_deferred_response);
    RUN_TEST(test_failed_reset_never_restarts);
    RUN_TEST(test_successful_reset_restarts_after_response);
    RUN_TEST(test_busy_upload_blocks_reset_and_restart);
    RUN_TEST(test_successful_upload_stages_without_restart);
    RUN_TEST(test_renamed_tester_unmarked_and_short_images_are_rejected);
    RUN_TEST(test_invalid_file_is_rejected);
    RUN_TEST(test_abort_never_stages_or_restarts);
    return UNITY_END();
}
