// EnvNode: see repository LICENSE.
#include <unity.h>
#include <Arduino.h>
#include <cstring>
#include "BoardPortMap.h"
#include "BoardIdentityProfiles.h"
#include "BoardProvisioningService.h"
#include "BoardIdentityResolver.h"
#include "BoardProfile.h"
#include "GpioCapabilities.h"
#include "TargetGpio.h"
#include "IdentityRecordCrc.h"
#include "LegacyWeatherMap.h"
using namespace EnvNode;
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
size_t HardwareSerial::write(const uint8_t*,size_t n){return n;}
void pinMode(unsigned char,int) {}
void digitalWrite(unsigned char,int) {}
class Memory : public IIdentityStorage {
public:
    uint8_t bytes[4096];int writes=0,failAfter=-1;bool unavailable=false;
    Memory(){memset(bytes,255,sizeof(bytes));}
    bool read(uint16_t address,uint8_t* out,size_t n) override {
        if(unavailable||address+n>sizeof(bytes))return false;memcpy(out,bytes+address,n);return true;
    }
    bool write(uint16_t address,const uint8_t* in,size_t n) override {
        if(unavailable||address+n>sizeof(bytes)||(failAfter>=0&&writes>=failAfter))return false;
        ++writes;memcpy(bytes+address,in,n);return true;
    }
};
BoardPortMap mini() {
    BoardPortMap p;const auto* profile=boardIdentityProfile(BoardProfileId::EnvNodeMini,{0,8});
    TEST_ASSERT_NOT_NULL(profile);
    TEST_ASSERT_TRUE(BoardPortMapCodec::decode(profile->portMap,profile->portMapSize,p));
    setBoardSerialNumber(p.serial,"MAP-TEST");return p;
}
BoardIdentity identity(const BoardPortMap& p){return {static_cast<BoardProfileId>(p.profileId),p.revision,p.serial};}
BoardIdentityResolution resolve(Memory& m) {
    BoardIdentityStore enid(m);BoardPortMapStore maps(m);
    BoardIdentityResolver resolver(enid,BoardProfileId::EnvNodeMainboard,&maps);
    return resolver.resolve();
}
void test_classic_target_permissions_match_b10_for_every_pin_byte() {
    const uint8_t allowed[] = {
        0, 2, 4, 5, 12, 13, 14, 15, 16, 17, 18, 19,
        21, 22, 23, 25, 26, 27, 32, 33, 34, 35, 36, 39
    };
    bool expected[256] = {};
    for (auto pin : allowed) expected[pin] = true;
    for (unsigned pin = 0; pin < 256; ++pin) {
        TEST_ASSERT_EQUAL(expected[pin], isTargetGpioAllowed(pin));
    }
}

void test_devkitc_reservations_are_independent_of_chip_capabilities() {
    for (unsigned pin = 0; pin < 64; ++pin) {
        const auto bit = UINT64_C(1) << pin;
        TEST_ASSERT_EQUAL(pin == 1 || pin == 3, (TargetGpio::Uart0 & bit) != 0);
        TEST_ASSERT_EQUAL(pin >= 6 && pin <= 11, (TargetGpio::SpiFlash & bit) != 0);
        TEST_ASSERT_EQUAL(pin == 37 || pin == 38, (TargetGpio::NotExposed & bit) != 0);
        if (TargetGpio::Reserved & bit) {
            TEST_ASSERT_TRUE(supportsDigitalInput(pin));
            TEST_ASSERT_FALSE(isTargetGpioAllowed(pin));
        }
    }
}

void test_classic_gpio_capabilities_cover_every_pin_byte() {
    for (unsigned pin = 0; pin < 256; ++pin) {
        const bool input = (pin < 24 && pin != 20) || (pin >= 25 && pin <= 27) || (pin >= 32 && pin <= 39);
        TEST_ASSERT_EQUAL(input, supportsDigitalInput(pin));
        TEST_ASSERT_EQUAL(input && pin < 34, supportsDigitalOutput(pin));
        TEST_ASSERT_EQUAL(input && pin < 34, supportsInternalPullup(pin));
        TEST_ASSERT_EQUAL(pin >= 32 && pin <= 39, supportsAnalogInput(pin));
    }
}

void test_port_map_keeps_classic_digital_permissions() {
    auto map = mini();
    map.gpioCount = 1;
    map.slotCount = 0;
    map.busCount = 1;
    map.buses[0].bus = 0;
    map.buses[0].sda = 21;
    map.buses[0].scl = 22;
    for (unsigned pin = 0; pin < 256; ++pin) {
        // GPIO 21 and 22 are already occupied by the required identity bus.
        const bool available = pin == 0 || pin == 2 || pin == 4 || pin == 5
            || (pin >= 12 && pin <= 19) || pin == 23 || (pin >= 25 && pin <= 27)
            || (pin >= 32 && pin <= 36) || pin == 39;
        map.gpios[0].pin = pin;
        map.gpios[0].capabilities = static_cast<uint8_t>(GpioCapability::DigitalInput);
        TEST_ASSERT_EQUAL(available, boardPortMapRuntimeSupported(map, map.minimumFirmware));
        map.gpios[0].capabilities = static_cast<uint8_t>(GpioCapability::DigitalOutput);
        TEST_ASSERT_EQUAL(available && pin < 34, boardPortMapRuntimeSupported(map, map.minimumFirmware));
    }
}

void test_port_map_checks_sct_and_b16_for_every_pin_and_capability_byte() {
    auto map = mini();
    map.gpioCount = 1;
    map.slotCount = 0;
    map.busCount = 1;
    map.buses[0].bus = 0;
    map.buses[0].sda = 21;
    map.buses[0].scl = 22;
    for (unsigned pin = 0; pin < 256; ++pin) {
        map.gpios[0].pin = pin;
        for (unsigned bits = 0; bits < 256; ++bits) {
            map.gpios[0].capabilities = bits;
            // B16 permissions plus SCT flag with SDA/SCL occupied and no module slots.
            const bool expected = isTargetGpioAllowed(pin) && pin != 21 && pin != 22
                && bits != 0 && bits <= 63 && (!(bits & 32) || (bits & 16)) && (!(bits & 10) || pin < 34)
                && (!(bits & 16) || pin >= 32);
            TEST_ASSERT_EQUAL(expected, boardPortMapRuntimeSupported(map, map.minimumFirmware));
        }
    }
}

void test_classic_adc_connectors_preserve_sct_and_only_allow_qualified_digital_inputs() {
    for (size_t i = 0; i < boardIdentityProfileCount(); ++i) {
        const auto* record = boardIdentityProfileAt(i);
        BoardPortMap map;
        TEST_ASSERT_TRUE(BoardPortMapCodec::decode(record->portMap, record->portMapSize, map));
        unsigned checked = 0;
        for (size_t j = 0; j < map.gpioCount; ++j) {
            const auto& gpio = map.gpios[j];
            if (gpio.pin != 34 && gpio.pin != 35 && gpio.pin != 36 && gpio.pin != 39) continue;
            ++checked;
            const auto caps = static_cast<GpioCapability>(gpio.capabilities);
            // GPIO-3.11: GPIO36/39 may glitch when the ADC powers up. The
            // unfiltered RainDetector counter requires only DigitalInput.
            const bool digital = gpio.pin <= 35 && record->id != BoardProfileId::EnvNodeMainboard;
            TEST_ASSERT_EQUAL(digital, hasGpioCapabilities(caps, GpioCapability::DigitalInput));
            TEST_ASSERT_EQUAL(digital, hasGpioCapabilities(caps, GpioCapability::Interrupt));
            TEST_ASSERT_TRUE(hasGpioCapabilities(caps, GpioCapability::AnalogInput));
            TEST_ASSERT_EQUAL(gpio.pin <= 35 || record->id == BoardProfileId::EnvNodeWeather,
                hasGpioCapabilities(caps, GpioCapability::SctInput));
            TEST_ASSERT_FALSE(hasGpioCapabilities(caps, GpioCapability::DigitalOutput));
            TEST_ASSERT_FALSE(hasGpioCapabilities(caps, GpioCapability::InternalPullup));
        }
        TEST_ASSERT_EQUAL(4, checked);
    }
}

void test_all_generated_maps_round_trip_with_original_pin_mappings() {
    for(size_t i=0;i<boardIdentityProfileCount();++i){
        const auto* record=boardIdentityProfileAt(i);BoardPortMap p;
        TEST_ASSERT_TRUE(BoardPortMapCodec::decode(record->portMap,record->portMapSize,p));
        const auto* original=boardProfile(record->id,record->revision);TEST_ASSERT_NOT_NULL(original);
        TEST_ASSERT_TRUE(boardPortMapRuntimeSupported(p,p.minimumFirmware));
        if((record->id==BoardProfileId::EnvNodeMini&&record->revision.minor==10)||
           (record->id==BoardProfileId::EnvNodeWeather&&record->revision.minor==4)) {
            TEST_ASSERT_EQUAL(0,p.minimumFirmware.major);TEST_ASSERT_EQUAL(10,p.minimumFirmware.minor);
            TEST_ASSERT_EQUAL(0,p.minimumFirmware.patch);
            TEST_ASSERT_FALSE(boardPortMapRuntimeSupported(p,{0,8,10}));
        }
        TEST_ASSERT_EQUAL(original->gpioCount,p.gpioCount);TEST_ASSERT_EQUAL(original->i2cBusCount,p.busCount);
        for(size_t g=0;g<p.gpioCount;++g){TEST_ASSERT_EQUAL(original->gpios[g].resource.number,p.gpios[g].pin);TEST_ASSERT_EQUAL(static_cast<uint8_t>(original->gpios[g].capabilities),p.gpios[g].capabilities);}
        uint8_t bytes[1024];size_t n=0;TEST_ASSERT_TRUE(BoardPortMapCodec::encode(p,bytes,sizeof(bytes),n));
        TEST_ASSERT_EQUAL(record->portMapSize,n);TEST_ASSERT_EQUAL_UINT8_ARRAY(record->portMap,bytes,n);
        for(size_t length=0;length<n;++length){BoardPortMap rejected;TEST_ASSERT_FALSE(BoardPortMapCodec::decode(bytes,length,rejected));}
    }
}
void test_map_store_preserves_identity_and_unrelated_regions() {
    Memory m;memset(m.bytes,0x5a,256);memset(m.bytes+3840,0xa5,256);
    uint8_t head[256],tail[256];memcpy(head,m.bytes,256);memcpy(tail,m.bytes+3840,256);
    BoardPortMapStore maps(m);auto p=mini();
    TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.write(p).status);
    p.slots[0].aux1=17;TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.write(p).status);
    BoardPortMap read;const auto result=maps.read(read);TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,result.status);
    TEST_ASSERT_EQUAL(2,result.generation);TEST_ASSERT_EQUAL(17,read.slots[0].aux1);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(head,m.bytes,256);TEST_ASSERT_EQUAL_UINT8_ARRAY(tail,m.bytes+3840,256);
}
void test_each_interrupted_bank_write_keeps_previous_map() {
    for(int fail=0;fail<4;++fail){Memory m;BoardPortMapStore maps(m);auto old=mini();
        TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.write(old).status);
        auto changed=old;changed.slots[0].aux1=17;m.failAfter=m.writes+fail;
        TEST_ASSERT_EQUAL(BoardPortMapStatus::WriteFailed,maps.write(changed).status);
        m.failAfter=-1;BoardPortMap read;TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.read(read).status);
        TEST_ASSERT_EQUAL(old.slots[0].aux1,read.slots[0].aux1);
        TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.write(changed).status);
        TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.read(read).status);TEST_ASSERT_EQUAL(17,read.slots[0].aux1);
    }
}
void test_unknown_revision_and_family_resolve_without_builtin_tables() {
    Memory m;BoardIdentityStore enid(m);BoardPortMapStore maps(m);BoardProvisioningService writer(enid,&maps);
    auto p=mini();p.profileId=42;p.revision={0,77};p.slots[0].aux1=17;
    TEST_ASSERT_NULL(boardProfile(static_cast<BoardProfileId>(42),p.revision));
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true,&p).status);
    const auto result=resolve(m);TEST_ASSERT_EQUAL(BoardIdentitySource::PortMap,result.source);TEST_ASSERT_TRUE(result.normalRuntimeAllowed);
    TEST_ASSERT_EQUAL(42,encodeBoardProfileId(result.identity.profileId));TEST_ASSERT_EQUAL(77,result.identity.revision.minor);
    // Older readers remain strict and cannot silently operate an unknown family.
    TEST_ASSERT_EQUAL(BoardIdentityStatus::UnknownBoardProfile,enid.read().status);
}
void test_legacy_identity_only_requires_provisioning() {
    Memory m;BoardIdentityStore enid(m);auto p=mini();TEST_ASSERT_EQUAL(BoardIdentityWriteStatus::Success,enid.write(identity(p)));
    const auto result=resolve(m);TEST_ASSERT_EQUAL(BoardIdentitySource::Provisioning,result.source);TEST_ASSERT_FALSE(result.normalRuntimeAllowed);
}
void test_corrupt_or_mismatched_map_never_falls_back_to_compiled_mapping() {
    Memory m;BoardIdentityStore enid(m);BoardPortMapStore maps(m);BoardProvisioningService writer(enid,&maps);auto p=mini();
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true,&p).status);
    m.bytes[0x0800+25]^=1;
    auto result=resolve(m);TEST_ASSERT_EQUAL(BoardIdentitySource::InvalidPortMap,result.source);TEST_ASSERT_FALSE(result.normalRuntimeAllowed);
    TEST_ASSERT_EQUAL(BoardPortMapStatus::Corrupt,result.portMapStatus);
    TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.write(p).status);
    auto stale=identity(p);setBoardSerialNumber(stale.serialNumber,"DIFFERENT");TEST_ASSERT_EQUAL(BoardIdentityWriteStatus::Success,enid.write(stale));
    result=resolve(m);TEST_ASSERT_EQUAL(BoardIdentitySource::InvalidPortMap,result.source);TEST_ASSERT_FALSE(result.normalRuntimeAllowed);
}
void test_provisioning_does_not_require_runtime_version_or_usable_pins() {
    Memory m;BoardIdentityStore enid(m);BoardPortMapStore maps(m);BoardProvisioningService writer(enid,&maps);auto p=mini();
    p.minimumFirmware={9,0,0};TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true,&p).status);
    TEST_ASSERT_FALSE(resolve(m).normalRuntimeAllowed);
    p.minimumFirmware={0,8,2};p.gpios[0].pin=6;
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true,&p).status);
    TEST_ASSERT_FALSE(resolve(m).normalRuntimeAllowed);
    p.gpios[0].pin=48;
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true,&p).status);
    TEST_ASSERT_FALSE(resolve(m).normalRuntimeAllowed);
    for(uint8_t reserved : {1,3}) {
        p.gpios[0].pin=reserved;
        TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true,&p).status);
        TEST_ASSERT_FALSE(resolve(m).normalRuntimeAllowed);
    }
    p=mini();p.gpios[0].capabilities|=64;
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true,&p).status);
    TEST_ASSERT_FALSE(resolve(m).normalRuntimeAllowed);
}
void test_invalid_map_and_missing_confirmation_do_not_write() {
    Memory m;BoardIdentityStore enid(m);BoardPortMapStore maps(m);BoardProvisioningService writer(enid,&maps);auto p=mini();
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::ConfirmationRequired,writer.provision(identity(p),false,&p).status);
    p.gpios[1]=p.gpios[0];TEST_ASSERT_EQUAL(BoardProvisioningStatus::InvalidIdentity,writer.provision(identity(p),true,&p).status);
    TEST_ASSERT_EQUAL(0,m.writes);
}
void test_cross_record_interruption_fails_closed_and_retry_recovers() {
    Memory m;BoardIdentityStore enid(m);BoardPortMapStore maps(m);BoardProvisioningService writer(enid,&maps);auto p=mini();
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true,&p).status);
    auto changed=p;changed.revision={0,99};m.failAfter=m.writes+4;
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::WriteFailed,writer.provision(identity(changed),true,&changed).status);
    TEST_ASSERT_FALSE(resolve(m).normalRuntimeAllowed);
    m.failAfter=-1;TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(changed),true,&changed).status);
    TEST_ASSERT_TRUE(resolve(m).normalRuntimeAllowed);
}
void test_builtin_provisioning_migrates_enid_only_board_without_erasing_other_data() {
    Memory m;BoardIdentityStore enid(m);BoardPortMapStore maps(m);auto p=mini();
    TEST_ASSERT_EQUAL(BoardIdentityWriteStatus::Success,enid.write(identity(p)));
    memset(m.bytes+64,0x5a,192);
    BoardProvisioningService writer(enid,&maps);
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(identity(p),true).status);
    BoardPortMap decoded;TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.read(decoded).status);
    TEST_ASSERT_EQUAL_STRING(p.serial.value,decoded.serial.value);TEST_ASSERT_TRUE(resolve(m).normalRuntimeAllowed);
    for(size_t i=64;i<256;++i)TEST_ASSERT_EQUAL_HEX8(0x5a,m.bytes[i]);
}
void test_failed_map_readback_does_not_change_enid_or_report_success() {
    class CorruptingMemory : public Memory {
        bool write(uint16_t address,const uint8_t* data,size_t n) override {
            const bool ok=Memory::write(address,data,n);
            if(ok&&address==0x800&&n==4&&data[0]=='E')bytes[0x800+24]^=1;
            return ok;
        }
    } m;
    BoardIdentityStore enid(m);BoardPortMapStore maps(m);BoardProvisioningService writer(enid,&maps);auto p=mini();
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::ReadbackFailed,writer.provision(identity(p),true).status);
    TEST_ASSERT_EQUAL(BoardIdentityStatus::NotProvisioned,enid.read().status);
}
void test_unavailable_identity_eeprom_uses_visible_build_fallback() {
    Memory m;m.unavailable=true;
    const auto result=resolve(m);
    TEST_ASSERT_EQUAL(BoardIdentitySource::BuildFallback,result.source);
    TEST_ASSERT_EQUAL(BoardIdentityStatus::StorageUnavailable,result.recordStatus);
    TEST_ASSERT_EQUAL(BoardPortMapStatus::Unavailable,result.portMapStatus);
    TEST_ASSERT_TRUE(result.normalRuntimeAllowed);
}
void test_unknown_map_format_is_not_replaced_by_an_older_bank() {
    Memory m;BoardPortMapStore maps(m);auto p=mini();
    TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.write(p).status);
    TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.write(p).status);
    m.bytes[0x100+4]=2;
    BoardPortMap decoded;TEST_ASSERT_EQUAL(BoardPortMapStatus::InvalidMap,maps.read(decoded).status);
    const int writes=m.writes;TEST_ASSERT_EQUAL(BoardPortMapStatus::InvalidMap,maps.write(p).status);
    TEST_ASSERT_EQUAL(writes,m.writes);
}
void test_generation_wraparound_selects_the_newest_committed_bank() {
    Memory m;BoardPortMapStore maps(m);auto p=mini();TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.write(p).status);
    auto* header=m.bytes+0x800;memset(header+8,255,4);
    const uint32_t crc=calculateIdentityRecordCrc32(header,16);
    for(size_t i=0;i<4;++i)header[16+i]=crc>>(8*i);
    p.slots[0].aux1=17;const auto result=maps.write(p);TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,result.status);
    TEST_ASSERT_EQUAL_UINT32(0,result.generation);BoardPortMap decoded;
    TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.read(decoded).status);TEST_ASSERT_EQUAL(17,decoded.slots[0].aux1);
}
void test_runtime_owns_loaded_data_after_decode_buffer_is_released() {
    auto p=mini();p.profileId=42;p.revision={0,77};p.slots[0].aux1=17;
    // A deployed EEPROM retains its original capabilities until reprovisioned.
    for (size_t i=0; i<p.gpioCount; ++i)
        if (p.gpios[i].pin == 35)
            p.gpios[i].capabilities = static_cast<uint8_t>(GpioCapability::AnalogInput);
    TEST_ASSERT_TRUE(selectCurrentBoardPortMap(p));
    TEST_ASSERT_TRUE(supportsSctPort(34));
    TEST_ASSERT_FALSE(supportsSctPort(35));
    const auto& capabilities = BoardCapabilities::current();
    TEST_ASSERT_EQUAL(HardwareResourceValidationResult::Valid, capabilities.validate(
        HardwareInterfaceKind::GPIO, HardwareResourceAssignment::gpioResource(GpioResource(34)),
        GpioCapability::DigitalInput | GpioCapability::Interrupt));
    TEST_ASSERT_EQUAL(HardwareResourceValidationResult::ResourceUnavailable, capabilities.validate(
        HardwareInterfaceKind::GPIO, HardwareResourceAssignment::gpioResource(GpioResource(35)),
        GpioCapability::DigitalInput));
    strcpy(p.name,"Overwritten");p.slots[0].aux1=4;
    TEST_ASSERT_EQUAL_STRING("EnvNode Mini",currentBoardProfile().displayName);
    TEST_ASSERT_EQUAL(17,boardModuleSlot(currentBoardProfile(),ModuleSlot::A)->auxGpio1.number);
    TEST_ASSERT_EQUAL(42,encodeBoardProfileId(currentBoardProfile().id));
}
void test_board_manufacturing_survives_eeprom_and_boot_with_v3() {
    Memory memory;BoardIdentityStore identityStore(memory);BoardPortMapStore maps(memory);BoardProvisioningService service(identityStore,&maps);
    auto map=mini();memset(map.productionBatch,'B',64);map.productionBatch[64]=0;strcpy(map.productionDate,"2026-10-29");
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,service.provision(identity(map),true,&map).status);
    BoardPortMap read;TEST_ASSERT_EQUAL(BoardPortMapStatus::Valid,maps.read(read).status);
    TEST_ASSERT_EQUAL_STRING(map.productionBatch,read.productionBatch);TEST_ASSERT_EQUAL_STRING(map.productionDate,read.productionDate);
    auto boot=resolve(memory);TEST_ASSERT_TRUE(boot.normalRuntimeAllowed);TEST_ASSERT_EQUAL_STRING(map.productionBatch,boot.productionBatch);TEST_ASSERT_EQUAL_STRING(map.productionDate,boot.productionDate);
    uint8_t bytes[1024];size_t n=0;TEST_ASSERT_TRUE(BoardPortMapCodec::encode(map,bytes,sizeof(bytes),n));
    TEST_ASSERT_EQUAL_HEX8(0x8c,bytes[0]);TEST_ASSERT_EQUAL(3,bytes[1]);
    for(size_t cut=0;cut<n;++cut)TEST_ASSERT_FALSE(BoardPortMapCodec::decode(bytes,cut,read));
    bytes[1]=2;TEST_ASSERT_FALSE(BoardPortMapCodec::decode(bytes,n,read));
    map.productionBatch[0]=map.productionDate[0]=0;TEST_ASSERT_TRUE(BoardPortMapCodec::encode(map,bytes,sizeof(bytes),n));
    TEST_ASSERT_EQUAL_HEX8(0x8c,bytes[0]);TEST_ASSERT_EQUAL(3,bytes[1]);TEST_ASSERT_TRUE(BoardPortMapCodec::decode(bytes,n,read));
    TEST_ASSERT_EQUAL_STRING("",read.productionBatch);TEST_ASSERT_EQUAL_STRING("",read.productionDate);
}
void test_invalid_board_manufacturing_does_not_write() {
    Memory memory;BoardPortMapStore maps(memory);auto map=mini();memset(map.productionBatch,'B',sizeof(map.productionBatch));
    TEST_ASSERT_EQUAL(BoardPortMapStatus::InvalidMap,maps.write(map).status);TEST_ASSERT_EQUAL(0,memory.writes);
    map=mini();strcpy(map.productionDate,"bad\nvalue");TEST_ASSERT_EQUAL(BoardPortMapStatus::InvalidMap,maps.write(map).status);TEST_ASSERT_EQUAL(0,memory.writes);
}
void test_blank_board_provisions_only_after_confirmation() {
    for (int fill : {0, 255}) {
        Memory m;
        memset(m.bytes, fill, sizeof(m.bytes));
        auto boot = resolve(m);
        TEST_ASSERT_EQUAL(BoardIdentitySource::Provisioning, boot.source);
        TEST_ASSERT_EQUAL(0, boot.identityFormat);
        TEST_ASSERT_EQUAL(0, boot.portMapFormat);
        TEST_ASSERT_EQUAL(0, boot.hardwareTargetId);
        TEST_ASSERT_FALSE(boot.normalRuntimeAllowed);
        BoardIdentityStore enid(m);
        BoardPortMapStore maps(m);
        BoardProvisioningService local(enid, &maps, TargetGpio::HardwareTargetId);
        auto p = mini();
        TEST_ASSERT_EQUAL(BoardProvisioningStatus::ConfirmationRequired, local.provision(identity(p),false).status);
        TEST_ASSERT_EQUAL(0,m.writes);
        TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success, local.provision(identity(p),true).status);
        TEST_ASSERT_TRUE(resolve(m).normalRuntimeAllowed);
    }
}
void test_foreign_target_blocks_local_write_and_runtime() {
    Memory m;
    BoardIdentityStore enid(m);
    BoardPortMapStore maps(m);
    BoardProvisioningService local(enid, &maps, TargetGpio::HardwareTargetId);
    auto p = mini();
    for (unsigned id : {0, 2, 65535}) {
        p.hardwareTargetId = id;
        TEST_ASSERT_EQUAL(BoardProvisioningStatus::InvalidIdentity, local.provision(identity(p),true,&p).status);
        TEST_ASSERT_FALSE(boardPortMapRuntimeSupported(p,p.minimumFirmware));
    }
    TEST_ASSERT_EQUAL(0,m.writes);
    BoardProvisioningService fixture(enid, &maps);
    p.hardwareTargetId = 2;
    TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success, fixture.provision(identity(p),true,&p).status);
    TEST_ASSERT_FALSE(resolve(m).normalRuntimeAllowed);
}
void test_old_maps_require_explicit_reprovisioning() {
    for (unsigned version : {1,2}) {
        Memory m;
        BoardIdentityStore enid(m);
        BoardPortMapStore maps(m);
        BoardProvisioningService writer(enid,&maps,TargetGpio::HardwareTargetId);
        BoardIdentity id{BoardProfileId::EnvNodeWeather,{0,4},{"WX04"}};
        TEST_ASSERT_EQUAL(BoardIdentityWriteStatus::Success,enid.ensureUuid(id.uuid));
        TEST_ASSERT_EQUAL(BoardIdentityWriteStatus::Success,enid.write(id));
        auto* header = m.bytes+0x800;
        const auto length = LegacyWeatherMap::install(header,version);
        const int before = m.writes;
        BoardPortMap legacy;
        TEST_ASSERT_FALSE(BoardPortMapCodec::decode(header+24,length,legacy));
        TEST_ASSERT_EQUAL(BoardPortMapStatus::ReprovisionRequired,maps.read(legacy).status);
        TEST_ASSERT_FALSE(boardPortMapRuntimeSupported(legacy,legacy.minimumFirmware));
        TEST_ASSERT_EQUAL(BoardPortMapStatus::InvalidMap,maps.write(legacy).status);
        BoardIdentityResolver resolver(enid,BoardProfileId::EnvNodeMainboard,&maps);
        const auto& boot = resolver.resolve();
        TEST_ASSERT_EQUAL(BoardIdentitySource::Provisioning,boot.source);
        TEST_ASSERT_FALSE(boot.normalRuntimeAllowed);
        TEST_ASSERT_NULL(resolver.portMap());
        TEST_ASSERT_EQUAL(2,boot.identityFormat);
        TEST_ASSERT_EQUAL(version,boot.portMapFormat);
        TEST_ASSERT_EQUAL(0,boot.hardwareTargetId);
        ProvisioningSnapshot old;
        TEST_ASSERT_TRUE(writer.snapshot(old));
        TEST_ASSERT_EQUAL(ProvisioningSnapshotStatus::Valid,old.status);
        TEST_ASSERT_EQUAL_STRING("WX04",old.serial);
        TEST_ASSERT_EQUAL(2,old.identityFormat);
        TEST_ASSERT_EQUAL(version,old.portMapFormat);
        TEST_ASSERT_EQUAL(0,old.hardwareTargetId);
        TEST_ASSERT_EQUAL(BoardPortMapStatus::ReprovisionRequired,old.portMapStatus);
        TEST_ASSERT_EQUAL_STRING(version==2 ? "B42" : "",old.batch);
        TEST_ASSERT_EQUAL_STRING(version==2 ? "2026-10-29" : "",old.date);
        TEST_ASSERT_EQUAL_STRING(old.batch,boot.productionBatch);
        TEST_ASSERT_EQUAL_STRING(old.date,boot.productionDate);
        TEST_ASSERT_EQUAL_UINT8_ARRAY(id.uuid,old.uuid,sizeof(id.uuid));
        const auto* profile = boardIdentityProfile(id.profileId,id.revision);
        TEST_ASSERT_NOT_NULL(profile);
        BoardPortMap fresh;
        TEST_ASSERT_TRUE(BoardPortMapCodec::decode(profile->portMap,profile->portMapSize,fresh));
        fresh.serial = id.serialNumber;
        strcpy(fresh.productionBatch,old.batch);
        strcpy(fresh.productionDate,old.date);
        TEST_ASSERT_EQUAL(BoardProvisioningStatus::ConfirmationRequired,writer.provision(id,false,&fresh).status);
        TEST_ASSERT_EQUAL(before,m.writes);
        TEST_ASSERT_EQUAL(BoardProvisioningStatus::Success,writer.provision(id,true,&fresh).status);
        TEST_ASSERT_TRUE(resolve(m).normalRuntimeAllowed);
        ProvisioningSnapshot after;
        TEST_ASSERT_TRUE(writer.snapshot(after));
        TEST_ASSERT_EQUAL(ProvisioningSnapshotStatus::Valid,after.status);
        TEST_ASSERT_EQUAL_UINT8_ARRAY(id.uuid,after.uuid,sizeof(id.uuid));
        TEST_ASSERT_EQUAL_STRING(old.batch,after.batch);
        TEST_ASSERT_EQUAL_STRING(old.date,after.date);
        TEST_ASSERT_EQUAL_STRING(old.serial,after.serial);
        const auto reboot = resolve(m);
        TEST_ASSERT_EQUAL(2,reboot.identityFormat);
        TEST_ASSERT_EQUAL(3,reboot.portMapFormat);
        TEST_ASSERT_EQUAL(1,reboot.hardwareTargetId);
        TEST_ASSERT_EQUAL(3,after.portMapFormat);
        TEST_ASSERT_EQUAL(1,after.hardwareTargetId);
        TEST_ASSERT_EQUAL(version,boot.portMapFormat); // Remains the boot-time value.
    }
}
void test_invalid_legacy_data_is_never_offered_for_adoption() {
    Memory m;
    BoardIdentityStore enid(m);
    BoardIdentity id{BoardProfileId::EnvNodeWeather,{0,4},{"WX04"}};
    TEST_ASSERT_EQUAL(BoardIdentityWriteStatus::Success,enid.write(id));
    auto* header = m.bytes+0x800;
    auto* data = header+24;
    for (int fault=0; fault<6; ++fault) {
        auto n = LegacyWeatherMap::install(header,2);
        switch (fault) {
            case 0: --n; break;
            case 1: data[n++] = 0; break;
            case 2: data[n-1] = 0; break;
            case 3: data[2] = 2; break;
            case 4: data[5] = 3; break;
            case 5: data[27] = 'Z'; break;
        }
        LegacyWeatherMap::seal(header,n);
        ProvisioningSnapshot snapshot;
        TEST_ASSERT_TRUE(enid.snapshot(snapshot));
        TEST_ASSERT_EQUAL(ProvisioningSnapshotStatus::Corrupt,snapshot.status);
        TEST_ASSERT_EQUAL_STRING("",snapshot.batch);
        TEST_ASSERT_EQUAL_STRING("",snapshot.date);
        TEST_ASSERT_FALSE(resolve(m).normalRuntimeAllowed);
    }
}
int main(int,char**) {
    UNITY_BEGIN();
    RUN_TEST(test_blank_board_provisions_only_after_confirmation);
    RUN_TEST(test_foreign_target_blocks_local_write_and_runtime);
    RUN_TEST(test_old_maps_require_explicit_reprovisioning);
    RUN_TEST(test_invalid_legacy_data_is_never_offered_for_adoption);
    RUN_TEST(test_classic_target_permissions_match_b10_for_every_pin_byte);
    RUN_TEST(test_devkitc_reservations_are_independent_of_chip_capabilities);
    RUN_TEST(test_classic_gpio_capabilities_cover_every_pin_byte);
    RUN_TEST(test_port_map_keeps_classic_digital_permissions);
    RUN_TEST(test_port_map_checks_sct_and_b16_for_every_pin_and_capability_byte);
    RUN_TEST(test_board_manufacturing_survives_eeprom_and_boot_with_v3);
    RUN_TEST(test_invalid_board_manufacturing_does_not_write);
    RUN_TEST(test_classic_adc_connectors_preserve_sct_and_only_allow_qualified_digital_inputs);
    RUN_TEST(test_all_generated_maps_round_trip_with_original_pin_mappings);
    RUN_TEST(test_map_store_preserves_identity_and_unrelated_regions);
    RUN_TEST(test_each_interrupted_bank_write_keeps_previous_map);
    RUN_TEST(test_unknown_revision_and_family_resolve_without_builtin_tables);
    RUN_TEST(test_legacy_identity_only_requires_provisioning);
    RUN_TEST(test_corrupt_or_mismatched_map_never_falls_back_to_compiled_mapping);
    RUN_TEST(test_provisioning_does_not_require_runtime_version_or_usable_pins);
    RUN_TEST(test_invalid_map_and_missing_confirmation_do_not_write);
    RUN_TEST(test_cross_record_interruption_fails_closed_and_retry_recovers);
    RUN_TEST(test_builtin_provisioning_migrates_enid_only_board_without_erasing_other_data);
    RUN_TEST(test_failed_map_readback_does_not_change_enid_or_report_success);
    RUN_TEST(test_unavailable_identity_eeprom_uses_visible_build_fallback);
    RUN_TEST(test_unknown_map_format_is_not_replaced_by_an_older_bank);
    RUN_TEST(test_generation_wraparound_selects_the_newest_committed_bank);
    RUN_TEST(test_runtime_owns_loaded_data_after_decode_buffer_is_released);
    return UNITY_END();
}
