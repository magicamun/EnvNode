#include "BoardProvisioningService.h"
#include "BoardIdentityProfiles.h"
#include <cstring>
#include <memory>
#include <new>

namespace EnvNode {

BoardProvisioningService::BoardProvisioningService(BoardIdentityStore& store, BoardPortMapStore* maps, uint16_t localTarget)
    : store_(store), maps_(maps), localTarget_(localTarget) {
}

BoardProvisioningResult BoardProvisioningService::provision(
    const BoardIdentity& identity,
    bool explicitlyConfirmed, const BoardPortMap* map) {
    BoardProvisioningResult result;
    result.identity = identity;
    if (!explicitlyConfirmed) {
        result.status = BoardProvisioningStatus::ConfirmationRequired;
        return result;
    }

    const BoardIdentityStatus validation = maps_ ? validateBoardIdentityStructure(identity) : validateBoardIdentity(identity);
    if (validation != BoardIdentityStatus::Valid
        && validation != BoardIdentityStatus::UnassignedSerial) {
        result.status = BoardProvisioningStatus::InvalidIdentity;
        return result;
    }

    std::unique_ptr<BoardPortMap> owned;
    if (maps_) {
        if (!map) {
            const auto* profile = boardIdentityProfile(identity.profileId,identity.revision);
            if (!profile) { result.status = BoardProvisioningStatus::InvalidIdentity; return result; }
            owned.reset(new (std::nothrow) BoardPortMap);
            if (!owned || !BoardPortMapCodec::decode(profile->portMap,profile->portMapSize,*owned)) {
                result.status = BoardProvisioningStatus::InvalidIdentity; return result;
            }
            owned->serial=identity.serialNumber; map=owned.get();
        }
        if ((localTarget_ && map->hardwareTargetId != localTarget_)
            || !BoardPortMapCodec::validate(*map) || map->profileId!=encodeBoardProfileId(identity.profileId)
            ||map->revision.major!=identity.revision.major||map->revision.minor!=identity.revision.minor
            ||strcmp(map->serial.value,identity.serialNumber.value)) {
            result.status = BoardProvisioningStatus::InvalidIdentity; return result;
        }
    } else if (map) {
        result.status = BoardProvisioningStatus::InvalidIdentity;
        return result;
    }

    const auto previous = store_.read(false);
    if (previous.status == BoardIdentityStatus::StorageUnavailable) {
        result.status = BoardProvisioningStatus::ReadbackFailed;
        return result;
    }
    // A verified UUID survives an interrupted ENID write, whose first step clears its magic.
    const bool resumableWrite = previous.status == BoardIdentityStatus::InvalidMagic
        && store_.readUuid(result.identity.uuid) == BoardIdentityStatus::Valid;
    if (!resumableWrite && previous.status != BoardIdentityStatus::NotProvisioned
        && previous.status != BoardIdentityStatus::Valid && previous.status != BoardIdentityStatus::UnassignedSerial) {
        result.status = BoardProvisioningStatus::ReadbackInvalid;
        return result;
    }

    auto writeIdentity = [&]() {
        const auto uuidStatus = store_.ensureUuid(result.identity.uuid);
        if (uuidStatus != BoardIdentityWriteStatus::Success) return uuidStatus;
        if (map) {
            const auto write = maps_->write(*map);
            switch (write.status) {
                case BoardPortMapStatus::Valid: break;
                case BoardPortMapStatus::InvalidMap: return BoardIdentityWriteStatus::InvalidIdentity;
                case BoardPortMapStatus::VerificationFailed: return BoardIdentityWriteStatus::ReadbackFailed;
                default: return BoardIdentityWriteStatus::WriteFailed;
            }
        }
        return store_.write(result.identity, maps_ == nullptr);
    };

    switch (writeIdentity()) {
        case BoardIdentityWriteStatus::Success:
            result.status = BoardProvisioningStatus::Success;
            result.rebootRequired = true;
            return result;
        case BoardIdentityWriteStatus::InvalidIdentity:
            result.status = BoardProvisioningStatus::InvalidIdentity;
            return result;
        case BoardIdentityWriteStatus::WriteFailed:
            result.status = BoardProvisioningStatus::WriteFailed;
            return result;
        case BoardIdentityWriteStatus::ReadbackFailed:
            result.status = BoardProvisioningStatus::ReadbackFailed;
            return result;
        case BoardIdentityWriteStatus::ReadbackInvalid:
            result.status = BoardProvisioningStatus::ReadbackInvalid;
            return result;
        case BoardIdentityWriteStatus::ReadbackMismatch:
        default:
            result.status = BoardProvisioningStatus::ReadbackMismatch;
            return result;
    }
}

const char* boardProvisioningStatusName(BoardProvisioningStatus status) {
    switch (status) {
        case BoardProvisioningStatus::Success: return "Success";
        case BoardProvisioningStatus::ConfirmationRequired: return "ConfirmationRequired";
        case BoardProvisioningStatus::InvalidIdentity: return "InvalidIdentity";
        case BoardProvisioningStatus::WriteFailed: return "WriteFailed";
        case BoardProvisioningStatus::ReadbackFailed: return "ReadbackFailed";
        case BoardProvisioningStatus::ReadbackInvalid: return "ReadbackInvalid";
        case BoardProvisioningStatus::ReadbackMismatch: return "ReadbackMismatch";
        default: return "InvalidIdentity";
    }
}

} // namespace EnvNode
