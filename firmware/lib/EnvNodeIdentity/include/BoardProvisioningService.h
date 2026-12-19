#pragma once

#include "BoardIdentityStore.h"
#include "BoardPortMap.h"

namespace EnvNode {

enum class BoardProvisioningStatus : uint8_t {
    Success,
    ConfirmationRequired,
    InvalidIdentity,
    WriteFailed,
    ReadbackFailed,
    ReadbackInvalid,
    ReadbackMismatch,
};

struct BoardProvisioningResult {
    BoardProvisioningStatus status = BoardProvisioningStatus::InvalidIdentity;
    BoardIdentity identity = {};
    bool rebootRequired = false;
};

class BoardProvisioningService {
public:
    explicit BoardProvisioningService(BoardIdentityStore& store, BoardPortMapStore* maps = nullptr,
        uint16_t localTarget = 0);

    bool snapshot(ProvisioningSnapshot& out) { return store_.snapshot(out); }
    BoardProvisioningResult provision(
        const BoardIdentity& identity,
        bool explicitlyConfirmed, const BoardPortMap* map = nullptr);

private:
    BoardIdentityStore& store_;
    BoardPortMapStore* maps_;
    uint16_t localTarget_; // Zero for external fixtures provisioning a separate board.
};

const char* boardProvisioningStatusName(BoardProvisioningStatus status);

} // namespace EnvNode
