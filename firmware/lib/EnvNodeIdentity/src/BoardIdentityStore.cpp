#include "BoardIdentityStore.h"

#include <cstring>
#include "IdentityRecordCrc.h"

namespace EnvNode {
namespace {

const uint8_t RecordAddress = 0x00;
const size_t MagicSize = 4;
// Separate immutable record keeps legacy ENID readers and writers compatible.
constexpr uint16_t UuidAddress = 0x20;
constexpr size_t UuidCrcOffset = 4 + InstanceUuid::Size;
constexpr size_t UuidRecordSize = UuidCrcOffset + 4;

bool uniform(const uint8_t* bytes, size_t size, uint8_t value) {
    for (size_t i = 0; i < size; ++i) if (bytes[i] != value) return false;
    return true;
}

void setUuidCrc(uint8_t (&record)[UuidRecordSize]) {
    const uint32_t crc = calculateIdentityRecordCrc32(record, UuidCrcOffset);
    for (size_t i = 0; i < 4; ++i) record[UuidCrcOffset + i] = crc >> (8 * i);
}

bool identitiesEqual(const BoardIdentity& left, const BoardIdentity& right) {
    return left.profileId == right.profileId
        && left.revision.major == right.revision.major
        && left.revision.minor == right.revision.minor
        && std::strcmp(left.serialNumber.value, right.serialNumber.value) == 0;
}

} // namespace

BoardIdentityStore::BoardIdentityStore(IBoardIdentityStorage& storage)
    : storage_(storage) {
}

BoardIdentityReadResult BoardIdentityStore::read(bool requireKnownProfile) {
    BoardIdentityReadResult result;
    uint8_t encoded[BoardIdentityCodec::EncodedSize];
    if (!storage_.read(RecordAddress, encoded, sizeof(encoded))) {
        return result;
    }

    result.status = BoardIdentityCodec::decode(encoded, sizeof(encoded), result.identity, requireKnownProfile);
    if (result.status == BoardIdentityStatus::Valid || result.status == BoardIdentityStatus::UnassignedSerial) {
        result.formatVersion = encoded[BoardIdentityCodec::FormatOffset];
        const auto uuidStatus = readUuid(result.identity.uuid);
        if (uuidStatus != BoardIdentityStatus::Valid && uuidStatus != BoardIdentityStatus::NotProvisioned)
            result.status = uuidStatus;
    }
    return result;
}

BoardIdentityStatus BoardIdentityStore::readUuid(uint8_t (&uuid)[InstanceUuid::Size]) {
    std::memset(uuid, 0, sizeof(uuid));
    uint8_t record[UuidRecordSize];
    if (!storage_.read(UuidAddress, record, sizeof(record))) return BoardIdentityStatus::StorageUnavailable;
    if (uniform(record, sizeof(record), 0xff) || uniform(record, sizeof(record), 0))
        return BoardIdentityStatus::NotProvisioned;
    if (std::memcmp(record, "ENU1", MagicSize)) return BoardIdentityStatus::InvalidMagic;
    uint8_t expected[UuidRecordSize];
    std::memcpy(expected, record, sizeof(record));
    setUuidCrc(expected);
    if (std::memcmp(expected, record, sizeof(record))) return BoardIdentityStatus::InvalidCRC;
    std::memcpy(uuid, record + MagicSize, sizeof(uuid));
    return InstanceUuid::assigned(uuid) ? BoardIdentityStatus::Valid : BoardIdentityStatus::InvalidCRC;
}

BoardIdentityWriteStatus BoardIdentityStore::ensureUuid(uint8_t (&uuid)[InstanceUuid::Size]) {
    const auto status = readUuid(uuid);
    if (status == BoardIdentityStatus::Valid) return BoardIdentityWriteStatus::Success;
    if (status == BoardIdentityStatus::StorageUnavailable) return BoardIdentityWriteStatus::ReadbackFailed;
    if (status != BoardIdentityStatus::NotProvisioned) return BoardIdentityWriteStatus::ReadbackInvalid;

    uint8_t record[UuidRecordSize];
    std::memcpy(record, "ENU1", MagicSize);
    InstanceUuid::generate(uuid);
    std::memcpy(record + MagicSize, uuid, sizeof(uuid));
    setUuidCrc(record);
    if (!storage_.write(UuidAddress, record, sizeof(record))) return BoardIdentityWriteStatus::WriteFailed;
    uint8_t verified[InstanceUuid::Size];
    const auto readback = readUuid(verified);
    if (readback == BoardIdentityStatus::StorageUnavailable) return BoardIdentityWriteStatus::ReadbackFailed;
    if (readback != BoardIdentityStatus::Valid) return BoardIdentityWriteStatus::ReadbackInvalid;
    return std::memcmp(uuid, verified, sizeof(uuid)) ? BoardIdentityWriteStatus::ReadbackMismatch
                                                   : BoardIdentityWriteStatus::Success;
}

BoardIdentityWriteStatus BoardIdentityStore::write(const BoardIdentity& identity, bool requireKnownProfile) {
    uint8_t encoded[BoardIdentityCodec::EncodedSize];
    const BoardIdentityStatus encodeStatus =
        BoardIdentityCodec::encode(identity, encoded, sizeof(encoded), requireKnownProfile);
    if (encodeStatus != BoardIdentityStatus::Valid
        && encodeStatus != BoardIdentityStatus::UnassignedSerial) {
        return BoardIdentityWriteStatus::InvalidIdentity;
    }

    const uint8_t invalidMagic[MagicSize] = {};
    if (!storage_.write(RecordAddress, invalidMagic, sizeof(invalidMagic))
        || !storage_.write(
            RecordAddress + MagicSize,
            encoded + MagicSize,
            sizeof(encoded) - MagicSize)
        || !storage_.write(RecordAddress, encoded, MagicSize)) {
        return BoardIdentityWriteStatus::WriteFailed;
    }

    uint8_t readback[BoardIdentityCodec::EncodedSize];
    if (!storage_.read(RecordAddress, readback, sizeof(readback))) {
        return BoardIdentityWriteStatus::ReadbackFailed;
    }

    BoardIdentity decoded = {};
    const BoardIdentityStatus readbackStatus =
        BoardIdentityCodec::decode(readback, sizeof(readback), decoded, requireKnownProfile);
    if (readbackStatus != encodeStatus) {
        return BoardIdentityWriteStatus::ReadbackInvalid;
    }
    if (std::memcmp(encoded, readback, sizeof(encoded)) != 0
        || !identitiesEqual(identity, decoded)) {
        return BoardIdentityWriteStatus::ReadbackMismatch;
    }

    return BoardIdentityWriteStatus::Success;
}

} // namespace EnvNode
