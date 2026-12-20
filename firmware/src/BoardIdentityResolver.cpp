#include "BoardIdentityResolver.h"

#include "BoardProfile.h"
#include "BoardIdentityProfiles.h"
#include "HardwareDescriptorCompatibility.h"
#include <cstring>
#include <new>

namespace EnvNode {

BoardIdentityResolver::BoardIdentityResolver(
    BoardIdentityStore& store,
    BoardProfileId buildFallbackProfileId, BoardPortMapStore* maps)
    : store_(store)
    , buildFallbackProfileId_(buildFallbackProfileId), maps_(maps) {
}

const BoardIdentityResolution& BoardIdentityResolver::resolve() {
    if (resolved_) {
        return resolution_;
    }
    resolved_ = true;

    if (maps_) {
        portMap_.reset(new (std::nothrow) BoardPortMap);
        if (!portMap_) {
            resolution_.source = BoardIdentitySource::InvalidPortMap;
            resolution_.portMapStatus = BoardPortMapStatus::Unavailable;
            return resolution_;
        }
        const auto mapResult = maps_->read(*portMap_);
        resolution_.portMapStatus = mapResult.status;
        resolution_.portMapFormat = mapResult.formatVersion;
        if (mapResult.status == BoardPortMapStatus::Valid)
            resolution_.hardwareTargetId = portMap_->hardwareTargetId;
        // An unavailable EEPROM is also the normal development-board case when
        // no identity device is fitted. Let the legacy identity path classify
        // that condition and apply its explicit build fallback. Evidence of a
        // stored but invalid port map must still fail closed.
        if (mapResult.status != BoardPortMapStatus::NotProvisioned
            && mapResult.status != BoardPortMapStatus::Unavailable) {
            const auto identity = store_.read(false);
            resolution_.identity = identity.identity;
            resolution_.recordStatus = identity.status;
            resolution_.identityFormat = identity.formatVersion;
            const auto& map = *portMap_;
            const bool matched = (identity.status == BoardIdentityStatus::Valid
                || identity.status == BoardIdentityStatus::UnassignedSerial)
                && mapResult.matchesIdentity(map, identity.identity);
            if (matched) {
                memcpy(resolution_.productionBatch, map.productionBatch, sizeof(map.productionBatch));
                memcpy(resolution_.productionDate, map.productionDate, sizeof(map.productionDate));
                if (mapResult.status == BoardPortMapStatus::ReprovisionRequired) {
                    resolution_.source = BoardIdentitySource::Provisioning;
                    portMap_.reset();
                    return resolution_;
                }
            }
            resolution_.normalRuntimeAllowed = matched
                && boardPortMapRuntimeSupported(map, currentFirmwareDescriptorVersion());
            resolution_.source = resolution_.normalRuntimeAllowed
                ? BoardIdentitySource::PortMap : BoardIdentitySource::InvalidPortMap;
            return resolution_;
        }
        portMap_.reset();
    }

    const BoardIdentityReadResult readResult = store_.read(!maps_);
    resolution_.recordStatus = readResult.status;
    resolution_.identityFormat = readResult.formatVersion;
    resolution_.identity = readResult.identity;

    if (maps_ && resolution_.portMapStatus == BoardPortMapStatus::NotProvisioned
        && (readResult.status == BoardIdentityStatus::NotProvisioned
            || readResult.status == BoardIdentityStatus::Valid
            || readResult.status == BoardIdentityStatus::UnassignedSerial)) {
        resolution_.source = BoardIdentitySource::Provisioning;
        return resolution_;
    }
    // A bare development board has neither an identity nor a map device.
    if (maps_ && (resolution_.portMapStatus != BoardPortMapStatus::Unavailable
        || readResult.status != BoardIdentityStatus::StorageUnavailable)) {
        resolution_.source = BoardIdentitySource::InvalidPortMap;
        return resolution_;
    }

    if (readResult.status == BoardIdentityStatus::Valid
        || readResult.status == BoardIdentityStatus::UnassignedSerial) {
        resolution_.source = BoardIdentitySource::EEPROM;
        const auto* profile = boardIdentityProfile(readResult.identity.profileId, readResult.identity.revision);
        BoardPortMap builtIn;
        resolution_.normalRuntimeAllowed = profile
            && BoardPortMapCodec::decode(profile->portMap,profile->portMapSize,builtIn)
            && boardPortMapRuntimeSupported(builtIn,currentFirmwareDescriptorVersion());
        return resolution_;
    }

    if (!fallbackAllowed(readResult.status)) {
        resolution_.source = BoardIdentitySource::UnsupportedIdentity;
        return resolution_;
    }

    const BoardProfile* fallbackProfile = boardProfile(buildFallbackProfileId_);
    const auto* compiled = fallbackProfile
        ? boardIdentityProfile(fallbackProfile->id, fallbackProfile->revision) : nullptr;
    BoardPortMap fallbackMap;
    if (!compiled || !BoardPortMapCodec::decode(compiled->portMap, compiled->portMapSize, fallbackMap)
        || !boardPortMapRuntimeSupported(fallbackMap, currentFirmwareDescriptorVersion())) {
        resolution_.source = BoardIdentitySource::UnsupportedIdentity;
        return resolution_;
    }

    resolution_.source = BoardIdentitySource::BuildFallback;
    resolution_.identity.profileId = fallbackProfile->id;
    resolution_.identity.revision = fallbackProfile->revision;
    resolution_.identity.serialNumber.value[0] = '\0';
    resolution_.normalRuntimeAllowed = true;
    return resolution_;
}

const BoardIdentityResolution& BoardIdentityResolver::resolution() const {
    return resolution_;
}

bool BoardIdentityResolver::fallbackAllowed(BoardIdentityStatus status) const {
    switch (status) {
        case BoardIdentityStatus::StorageUnavailable:
        case BoardIdentityStatus::NotProvisioned:
            return true;
        default:
            return false;
    }
}

const char* boardIdentitySourceName(BoardIdentitySource source) {
    switch (source) {
        case BoardIdentitySource::Provisioning: return "Provisioning";
        case BoardIdentitySource::EEPROM: return "EEPROM";
        case BoardIdentitySource::PortMap: return "PortMap";
        case BoardIdentitySource::InvalidPortMap: return "InvalidPortMap";
        case BoardIdentitySource::BuildFallback: return "BuildFallback";
        case BoardIdentitySource::UnsupportedIdentity: return "UnsupportedIdentity";
        default: return "UnsupportedIdentity";
    }
}


} // namespace EnvNode
