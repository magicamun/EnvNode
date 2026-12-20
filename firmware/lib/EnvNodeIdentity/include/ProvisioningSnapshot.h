// EnvNode: see repository LICENSE.
#pragma once
#include "BoardPortMap.h"
#include "InstanceUuid.h"
namespace EnvNode {
enum class ProvisioningSnapshotStatus { Unavailable, Empty, Valid, Corrupt };
struct ProvisioningSnapshot {
    ProvisioningSnapshotStatus status = ProvisioningSnapshotStatus::Unavailable;
    char token[20] = {};
    char name[96] = {}, serial[65] = {}, batch[65] = {}, date[11] = {};
    uint8_t uuid[InstanceUuid::Size] = {};
    uint8_t profileId = 255;
    BoardRevision revision = {};
    BoardIdentityStatus identityStatus = BoardIdentityStatus::StorageUnavailable;
    BoardPortMapStatus portMapStatus = BoardPortMapStatus::Unavailable;
    uint8_t identityFormat = 0;
    uint8_t portMapFormat = 0;
    uint16_t hardwareTargetId = 0;
};
const char* provisioningSnapshotStatusName(ProvisioningSnapshotStatus);
}
