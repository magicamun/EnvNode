// EnvNode: see repository LICENSE.
#include "TestBoardProvisioning.h"
#include "BoardIdentityProfiles.h"
#include "ModuleDescriptorWriter.h"
#include <memory>
#include <new>
#include <cstring>
namespace EnvNode {
TestBoardProvisioning::TestBoardProvisioning(IProvisioningConnection& connection,
    BoardIdentityStore& store, std::function<bool()> available,
    HardwareDescriptorStore* slotA, HardwareDescriptorStore* slotB, BoardPortMapStore* maps)
    : connection_(connection), store_(store), service_(store,maps), available_(available),
      moduleStores_{slotA, slotB}, maps_(maps) {}
bool TestBoardProvisioning::readProvisioningSnapshot(bool module,ModuleSlot slot,ProvisioningSnapshot& out) {
    out={};if(!module){current_={};batch_[0]=date_[0]=0;}if(!available()||(module&&slot!=ModuleSlot::A&&slot!=ModuleSlot::B))return false;
    bool ok=false;
    if(connection_.begin()) {
        if(!module)ok=store_.snapshot(out);
        else {auto* s=moduleStores_[static_cast<size_t>(slot)];if(s)ok=s->snapshot(out,slot);}
    }
    connection_.end();
    if(!module&&ok&&out.status==ProvisioningSnapshotStatus::Valid){
        current_.identity.profileId=static_cast<BoardProfileId>(out.profileId);current_.identity.revision=out.revision;
        setBoardSerialNumber(current_.identity.serialNumber,out.serial);current_.status=validateBoardIdentityStructure(current_.identity);
        memcpy(current_.identity.uuid,out.uuid,sizeof(out.uuid));
        strcpy(batch_,out.batch);strcpy(date_,out.date);
    }
    return ok;
}
BoardIdentityReadResult TestBoardProvisioning::refresh() {
    batch_[0]=date_[0]=0;
    current_ = {}; // Never retain another DUT's identity after a failed read.
    if (!available()) return current_;
    if (connection_.begin()) {
        current_ = store_.read();
        if(maps_) {
            BoardPortMap map;const auto read=maps_->read(map);const auto raw=store_.read(false);
            if(read.status==BoardPortMapStatus::Valid
                &&(raw.status==BoardIdentityStatus::Valid||raw.status==BoardIdentityStatus::UnassignedSerial)
                &&map.profileId==encodeBoardProfileId(raw.identity.profileId)
                &&map.revision.major==raw.identity.revision.major&&map.revision.minor==raw.identity.revision.minor
                &&!strcmp(map.serial.value,raw.identity.serialNumber.value)) {
                current_=raw;memcpy(batch_,map.productionBatch,sizeof(batch_));memcpy(date_,map.productionDate,sizeof(date_));
            }
        }
    }
    connection_.end();
    return current_;
}
bool TestBoardProvisioning::hasProvisioningBoardIdentity() const {
    return current_.status==BoardIdentityStatus::Valid || current_.status==BoardIdentityStatus::UnassignedSerial;
}
BoardIdentity TestBoardProvisioning::provisioningBoardIdentity() const {
    if (current_.status == BoardIdentityStatus::Valid || current_.status == BoardIdentityStatus::UnassignedSerial)
        return current_.identity;
    return {BoardProfileId::EnvNodeMini, {0, 8}, {}};
}
size_t TestBoardProvisioning::provisioningProfileCount() const { return boardIdentityProfileCount(); }
bool TestBoardProvisioning::provisioningProfileAt(size_t index, ProvisioningBoardProfile& profile) const {
    const size_t count=boardIdentityProfileCount();
    if(index>=count)return false;
    // Enumerate by display name and numeric revision without changing registry IDs
    // or the default revision used by legacy callers. The small list needs no heap.
    for(size_t i=0;i<count;++i) {
        const auto* candidate=boardIdentityProfileAt(i);size_t rank=0;
        for(size_t j=0;j<count;++j) {
            const auto* other=boardIdentityProfileAt(j);
            const int name=std::strcmp(other->displayName,candidate->displayName);
            const bool earlier=name<0 || (name==0 &&
                (other->revision.major<candidate->revision.major ||
                 (other->revision.major==candidate->revision.major &&
                  (other->revision.minor<candidate->revision.minor ||
                   (other->revision.minor==candidate->revision.minor && j<i)))));
            if(earlier)++rank;
        }
        if(rank==index){profile={candidate->id,candidate->displayName,candidate->revision,candidate->minimumRuntimeFirmwareVersion,candidate->imageUrl};return true;}
    }
    return false;
}
bool TestBoardProvisioning::provisioningProfile(BoardProfileId id, ProvisioningBoardProfile& profile) const {
    const auto* p=defaultBoardIdentityProfile(id);
    return p && provisioningProfile(id,p->revision,profile);
}
bool TestBoardProvisioning::provisioningProfile(BoardProfileId id, BoardRevision revision, ProvisioningBoardProfile& profile) const {
    const auto* p=boardIdentityProfile(id,revision);
    if(!p)return false;
    profile={p->id,p->displayName,p->revision,p->minimumRuntimeFirmwareVersion,p->imageUrl};return true;
}
BoardProvisioningResult TestBoardProvisioning::provisionBoardIdentity(const BoardIdentity& identity, bool confirmed) {
    BoardProvisioningResult result;
    result.identity = identity;
    if (!confirmed) { result.status = BoardProvisioningStatus::ConfirmationRequired; return result; }
    ProvisioningBoardProfile profile;
    const auto validation = validateBoardIdentity(identity);
    if (!provisioningProfile(identity.profileId, identity.revision, profile)
        || identity.revision.major != profile.revision.major || identity.revision.minor != profile.revision.minor
        || (validation != BoardIdentityStatus::Valid && validation != BoardIdentityStatus::UnassignedSerial))
        return result;
    if (!available()) { result.status = BoardProvisioningStatus::WriteFailed; return result; }
    current_ = {};
    if (connection_.begin()) result = service_.provision(identity, true);
    else result.status = BoardProvisioningStatus::WriteFailed;
    connection_.end();
    result.rebootRequired = false; // The EEPROM belongs to an external target.
    if (result.status == BoardProvisioningStatus::Success) {
        current_.identity = result.identity;
        current_.status = validateBoardIdentity(identity);
    }
    return result;
}
BoardProvisioningResult TestBoardProvisioning::provisionBoardPortMap(const BoardPortMap& map,bool confirmed) {
    BoardProvisioningResult result;
    result.identity={static_cast<BoardProfileId>(map.profileId),map.revision,map.serial};
    if(!confirmed){result.status=BoardProvisioningStatus::ConfirmationRequired;return result;}
    // Validate before connecting the external bus, without runtime-driver checks.
    uint8_t encoded[BoardPortMapCodec::MaximumBytes];size_t size=0;
    if(!maps_||!BoardPortMapCodec::encode(map,encoded,sizeof(encoded),size))return result;
    if(!available()){result.status=BoardProvisioningStatus::WriteFailed;return result;}
    current_={};
    if(connection_.begin())result=service_.provision(result.identity,true,&map);
    else result.status=BoardProvisioningStatus::WriteFailed;
    connection_.end();result.rebootRequired=false;
    if(result.status==BoardProvisioningStatus::Success){current_.identity=result.identity;current_.status=validateBoardIdentityStructure(result.identity);}
    return result;
}
ModuleDescriptorProvisioningResult TestBoardProvisioning::provisionModuleDescriptor(ModuleSlot slot,
    const uint8_t* payload, size_t size, bool confirmed) {
    ModuleDescriptorProvisioningResult result;
    result.slot = slot;
    if (slot != ModuleSlot::A && slot != ModuleSlot::B) {
        result.status = ModuleDescriptorProvisioningStatus::InvalidSlot; return result;
    }
    if (!confirmed) {
        result.status = ModuleDescriptorProvisioningStatus::ConfirmationRequired; return result;
    }
    if (!available() || moduleStores_[static_cast<size_t>(slot)] == nullptr) {
        result.status = ModuleDescriptorProvisioningStatus::StorageUnavailable; return result;
    }
    std::unique_ptr<HardwareDescriptor> scratch(new (std::nothrow) HardwareDescriptor);
    if (!scratch) { result.status = ModuleDescriptorProvisioningStatus::StorageUnavailable; return result; }
    result = validateModuleProvisioningPayload(slot, payload, size, true, *scratch);
    if (result.status != ModuleDescriptorProvisioningStatus::Success) return result;
    if (connection_.begin())
        result = writeModuleProvisioningPayload(*moduleStores_[static_cast<size_t>(slot)],
            slot, payload, size, true, *scratch);
    else result.status = ModuleDescriptorProvisioningStatus::StorageUnavailable;
    connection_.end();
    // The tester provisions hardware but does not operate module drivers.
    result.compatibilityStatus = HardwareDescriptorCompatibilityStatus::MissingDriver;
    return result;
}
}
