#include "ConfigurationTestStorage.h"
// EnvNode: see repository LICENSE.
#include <unity.h>
#include "ConfigurationBackup.h"
#include "ConfigurationService.h"
#include <new>
#include <memory>
#include <string>
using namespace EnvNode;
namespace {
bool rejectArrays=false,trackAllocations=false;
size_t largestArray=0,modelAllocations=0,rejectObjectAt=0;
size_t arrayAllocations=0,objectAllocations=0, rejectArrayAt=0;
}
// Native fault injection for the explicitly checked allocation paths.
void* operator new[](std::size_t size,const std::nothrow_t&) noexcept {
    if(trackAllocations){++arrayAllocations;if(size>largestArray)largestArray=size;}
    if(rejectArrayAt && arrayAllocations == rejectArrayAt)return nullptr;
    if(rejectArrays)return nullptr;
    try{return ::operator new[](size);}catch(...){return nullptr;}
}
void operator delete[](void* value,const std::nothrow_t&) noexcept {::operator delete[](value);}
void* operator new(std::size_t size,const std::nothrow_t&) noexcept {
    if(trackAllocations){
        ++objectAllocations;
        if(size==sizeof(Configuration))++modelAllocations;
        if(objectAllocations==rejectObjectAt)return nullptr;
    }
    try{return ::operator new(size);}catch(...){return nullptr;}
}
void operator delete(void* value,const std::nothrow_t&) noexcept {::operator delete(value);}
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long){}
void HardwareSerial::println(const char*){}
size_t HardwareSerial::write(const uint8_t*,size_t n){return n;}
void pinMode(unsigned char,int){}
void digitalWrite(unsigned char,int){}
void setUp(){
    clearConfigurationTestStorage();
    rejectObjectAt=rejectArrayAt=modelAllocations=largestArray=0;
    rejectArrays=false;trackAllocations=false;arrayAllocations=objectAllocations=0;
    Preferences::failStringWrites()=false;Preferences::failByteReads()=false;Preferences::failUIntKey()=String();
    for(const char* name:{"weather","weather0","weather1","weather_meta"}){Preferences p;p.begin(name);p.clear();}
}
void tearDown(){rejectArrays=false;trackAllocations=false;}
void test_owned_preview_decodes_with_one_checked_model_allocation(){
    ConfigurationService service;service.loadConfiguration();service.setDeviceName("Saved name");service.setWifiPassword("secret");
    String backup;TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(),true,"0.7.0",backup));
    std::unique_ptr<Configuration> candidate;bool passwords=false;
    trackAllocations=true;
    const bool ok=decodeConfigurationBackupCandidate(backup,service.getConfiguration(),candidate,passwords);
    trackAllocations=false;
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_EQUAL(1,modelAllocations);
    TEST_ASSERT_EQUAL(2,objectAllocations); // parser state and preview model
    TEST_ASSERT_EQUAL(1024,largestArray);
    TEST_ASSERT_TRUE(arrayAllocations * 1024 < backup.length());
    TEST_ASSERT_TRUE(passwords);TEST_ASSERT_NOT_NULL(candidate.get());
    backup=String();
    TEST_ASSERT_EQUAL_STRING("Saved name",candidate->device.name.c_str());
    TEST_ASSERT_EQUAL_STRING("secret",candidate->network.wifiPassword.c_str());
    TEST_ASSERT_TRUE(service.validateRestore(*candidate));
}
void test_page_allocation_failure_returns_without_changing_candidate_or_credentials_flag(){
    ConfigurationService service;service.loadConfiguration();String backup;
    TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(),true,"",backup));
    std::unique_ptr<Configuration> candidate(new Configuration(service.getConfiguration()));
    candidate->device.name="Keep this";Configuration* before=candidate.get();bool passwords=false;
    rejectArrays=true;trackAllocations=true;
    const bool ok=decodeConfigurationBackupCandidate(backup,service.getConfiguration(),candidate,passwords);
    trackAllocations=false;rejectArrays=false;
    TEST_ASSERT_FALSE(ok);TEST_ASSERT_EQUAL(1,arrayAllocations);TEST_ASSERT_EQUAL(1,objectAllocations);TEST_ASSERT_EQUAL(0,modelAllocations);
    TEST_ASSERT_EQUAL_PTR(before,candidate.get());TEST_ASSERT_EQUAL_STRING("Keep this",candidate->device.name.c_str());
    TEST_ASSERT_FALSE(passwords);
}
void test_legacy_decoder_also_handles_page_allocation_failure(){
    ConfigurationService service;service.loadConfiguration();String backup;
    TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(),true,"",backup));
    Configuration candidate=service.getConfiguration();candidate.device.name="Unchanged";bool passwords=true;
    rejectArrays=true;
    const bool ok=decodeConfigurationBackup(backup,service.getConfiguration(),candidate,passwords);
    rejectArrays=false;
    TEST_ASSERT_FALSE(ok);TEST_ASSERT_EQUAL_STRING("Unchanged",candidate.device.name.c_str());TEST_ASSERT_TRUE(passwords);
}
void test_excess_fields_are_rejected_before_model_allocation(){
    ConfigurationService service;service.loadConfiguration();std::string input="{";
    for(size_t i=0;i<1601;++i){if(i)input+=",";input+="\"k"+std::to_string(i)+"\":\"v\"";}input+="}";
    std::unique_ptr<Configuration> candidate;bool passwords=false;
    trackAllocations=true;
    const bool ok=decodeConfigurationBackupCandidate(input.c_str(),service.getConfiguration(),candidate,passwords);
    trackAllocations=false;
    TEST_ASSERT_FALSE(ok);TEST_ASSERT_EQUAL(1024,largestArray);TEST_ASSERT_EQUAL(1,objectAllocations);TEST_ASSERT_EQUAL(0,modelAllocations);TEST_ASSERT_NULL(candidate.get());
}
void test_owned_preview_preserves_password_omission_and_roundtrip_format(){
    ConfigurationService service;service.loadConfiguration();service.setWifiPassword("kept-secret");
    String backup;TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(),false,"",backup));
    std::unique_ptr<Configuration> owned;bool passwords=true;
    TEST_ASSERT_TRUE(decodeConfigurationBackupCandidate(backup,service.getConfiguration(),owned,passwords));
    TEST_ASSERT_FALSE(passwords);TEST_ASSERT_EQUAL_STRING("kept-secret",owned->network.wifiPassword.c_str());
    Configuration legacy;bool legacyPasswords=true;
    TEST_ASSERT_TRUE(decodeConfigurationBackup(backup,service.getConfiguration(),legacy,legacyPasswords));
    String fromOwned,fromLegacy;
    TEST_ASSERT_TRUE(encodeConfigurationBackup(*owned,true,"",fromOwned));
    TEST_ASSERT_TRUE(encodeConfigurationBackup(legacy,true,"",fromLegacy));
    TEST_ASSERT_EQUAL_STRING(fromLegacy.c_str(),fromOwned.c_str());
}
void test_snapshot_buffer_allocation_failure_does_not_commit_restore(){
    ConfigurationService service;service.loadConfiguration();service.setDeviceName("Keep active");
    Configuration candidate=service.getConfiguration();candidate.device.name="Not committed";
    rejectArrays=true;
    const bool saved=service.restoreConfiguration(candidate);
    rejectArrays=false;
    TEST_ASSERT_FALSE(saved);TEST_ASSERT_EQUAL_STRING("Keep active",service.getConfiguration().device.name.c_str());
    ConfigurationService rebooted;rebooted.loadConfiguration();
    TEST_ASSERT_EQUAL_STRING("Keep active",rebooted.getConfiguration().device.name.c_str());
}
void test_readback_buffer_allocation_failure_does_not_commit_restore(){
    ConfigurationService service;service.loadConfiguration();service.setDeviceName("Keep active");
    Configuration candidate=service.getConfiguration();candidate.device.name="Not committed";
    arrayAllocations=0;trackAllocations=true;rejectArrayAt=2;
    const bool saved=service.restoreConfiguration(candidate);
    trackAllocations=false;rejectArrayAt=0;
    TEST_ASSERT_FALSE(saved);
    TEST_ASSERT_EQUAL_STRING("Keep active",service.getConfiguration().device.name.c_str());
    ConfigurationService rebooted;rebooted.loadConfiguration();
    TEST_ASSERT_EQUAL_STRING("Keep active",rebooted.getConfiguration().device.name.c_str());
}
void test_partial_import_and_model_allocation_failures_preserve_preview(){
    ConfigurationService service;
    service.loadConfiguration();
    String backup;
    TEST_ASSERT_TRUE(encodeConfigurationBackup(service.getConfiguration(),true,"test",backup));
    std::unique_ptr<Configuration> candidate(new Configuration(service.getConfiguration()));
    candidate->device.name="Keep preview";
    Configuration* before=candidate.get();
    bool passwords=false;
    for(unsigned failure=0;failure<3;++failure){
        arrayAllocations=objectAllocations=0;
        rejectArrayAt=failure==1 ? 3 : 0;
        rejectObjectAt=failure==0 ? 1 : failure==2 ? 2 : 0;
        trackAllocations=true;
        BackupImport upload;
        const bool received=upload.append(reinterpret_cast<const uint8_t*>(backup.c_str()),backup.length());
        const bool success=received && upload.decode(service.getConfiguration(),candidate,passwords);
        trackAllocations=false;
        rejectArrayAt=rejectObjectAt=0;
        TEST_ASSERT_FALSE(success);
        TEST_ASSERT_EQUAL_STRING(failure==0 ? "state" : failure==1 ? "page" : "copy",upload.stage());
        TEST_ASSERT_EQUAL(0,upload.packed());
        TEST_ASSERT_EQUAL_PTR(before,candidate.get());
        TEST_ASSERT_EQUAL_STRING("Keep preview",candidate->device.name.c_str());
        TEST_ASSERT_FALSE(passwords);
    }
}
int main(){UNITY_BEGIN();
    RUN_TEST(test_partial_import_and_model_allocation_failures_preserve_preview);
    RUN_TEST(test_owned_preview_decodes_with_one_checked_model_allocation);
    RUN_TEST(test_page_allocation_failure_returns_without_changing_candidate_or_credentials_flag);
    RUN_TEST(test_legacy_decoder_also_handles_page_allocation_failure);
    RUN_TEST(test_excess_fields_are_rejected_before_model_allocation);
    RUN_TEST(test_owned_preview_preserves_password_omission_and_roundtrip_format);
    RUN_TEST(test_snapshot_buffer_allocation_failure_does_not_commit_restore);
    RUN_TEST(test_readback_buffer_allocation_failure_does_not_commit_restore);
    return UNITY_END();}
