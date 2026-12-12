// EnvNode: see repository LICENSE.
#include "ModuleDescriptorWriter.h"
#include "HardwareDescriptorVocabulary.h"
#include <cstring>
#include <memory>
#include <new>
namespace EnvNode {
namespace {
constexpr auto IdentityKey = static_cast<uint8_t>(HardwareDescriptorKey::Identity);
constexpr auto UuidKey = static_cast<uint8_t>(HardwareDescriptorKey::InstanceId);

// The descriptor has already been validated. Copy its encoded fields so extensions
// and manufacturing data survive insertion or replacement of the UUID.
bool encodeIdentity(CompactCborReader& reader, CompactCborWriter& writer,
    const uint8_t* payload, const uint8_t (&uuid)[InstanceUuid::Size]) {
    size_t pairs;
    if (!reader.enterMap(pairs)) return false;
    auto scan = reader;
    bool hasUuid = false;
    for (size_t i = 0; i < pairs; ++i) {
        uint64_t key;
        if (!scan.readUnsigned(key) || !scan.skip()) return false;
        hasUuid |= key == UuidKey;
    }
    if (!writer.beginMap(pairs + !hasUuid)) return false;
    bool inserted = false;
    for (size_t i = 0; i < pairs; ++i) {
        uint64_t key;
        if (!reader.readUnsigned(key)) return false;
        const size_t start = reader.consumed();
        if (!reader.skip()) return false;
        if (!inserted && key >= UuidKey) {
            if (!writer.writeUnsigned(UuidKey) || !writer.writeByteString(uuid, sizeof(uuid))) return false;
            inserted = true;
        }
        if (key != UuidKey && (!writer.writeUnsigned(key)
            || !writer.writeEncodedValue(payload + start, reader.consumed() - start))) return false;
    }
    return inserted || (writer.writeUnsigned(UuidKey) && writer.writeByteString(uuid, sizeof(uuid)));
}

bool replaceUuid(const uint8_t* payload, size_t size, CompactCborWriter& writer,
    const uint8_t (&uuid)[InstanceUuid::Size]) {
    CompactCborReader reader(payload, size);
    size_t pairs;
    if (!reader.enterMap(pairs) || !writer.beginMap(pairs)) return false;
    for (size_t i = 0; i < pairs; ++i) {
        uint64_t key;
        if (!reader.readUnsigned(key) || !writer.writeUnsigned(key)) return false;
        const size_t start = reader.consumed();
        if (key == IdentityKey) {
            if (!encodeIdentity(reader, writer, payload, uuid)) return false;
        } else if (!reader.skip() || !writer.writeEncodedValue(payload + start, reader.consumed() - start)) {
            return false;
        }
    }
    return true;
}
} // namespace
ModuleDescriptorProvisioningResult validateModuleProvisioningPayload(
    ModuleSlot slot, const uint8_t* payload, size_t size, bool confirmed,
    HardwareDescriptor& scratch) {
    ModuleDescriptorProvisioningResult result;
    result.slot = slot;
    if (slot != ModuleSlot::A && slot != ModuleSlot::B) {
        result.status = ModuleDescriptorProvisioningStatus::InvalidSlot;
        return result;
    }
    if (!confirmed) {
        result.status = ModuleDescriptorProvisioningStatus::ConfirmationRequired;
        return result;
    }
    if (size > HardwareDescriptorStore::MaximumPayloadSize) return result;
    result.decodeStatus = HardwareDescriptorCodec::decode(
        payload, size, HardwareDescriptorObjectKind::Module, scratch);
    if (result.decodeStatus == HardwareDescriptorDecodeStatus::Valid)
        result.status = ModuleDescriptorProvisioningStatus::Success;
    return result;
}
ModuleDescriptorProvisioningResult writeModuleProvisioningPayload(
    HardwareDescriptorStore& store, ModuleSlot slot, const uint8_t* payload,
    size_t size, bool confirmed, HardwareDescriptor& scratch) {
    auto result = validateModuleProvisioningPayload(slot, payload, size, confirmed, scratch);
    if (result.status != ModuleDescriptorProvisioningStatus::Success) return result;
    constexpr size_t capacity = HardwareDescriptorStore::MaximumPayloadSize;
    std::unique_ptr<uint8_t[]> buffer(new (std::nothrow) uint8_t[capacity]);
    if (!buffer) {
        result.status = ModuleDescriptorProvisioningStatus::StorageUnavailable;
        return result;
    }
    const auto previous = store.read(buffer.get(), capacity);
    if (previous.status == HardwareDescriptorStoreStatus::Valid) {
        if (previous.envelope.objectKind != HardwareDescriptorObjectKind::Module
            || HardwareDescriptorCodec::decode(buffer.get(), previous.envelope.payloadLength,
                HardwareDescriptorObjectKind::Module, scratch) != HardwareDescriptorDecodeStatus::Valid) {
            result.status = ModuleDescriptorProvisioningStatus::InvalidDescriptor;
            return result;
        }
        std::memcpy(result.uuid, scratch.instanceId, sizeof(result.uuid));
    } else if (previous.status == HardwareDescriptorStoreStatus::NotProvisioned) {
        ProvisioningSnapshot snapshot;
        if (!store.snapshot(snapshot, slot)) {
            result.status = ModuleDescriptorProvisioningStatus::StorageUnavailable;
            return result;
        }
        if (snapshot.status != ProvisioningSnapshotStatus::Empty) {
            result.status = ModuleDescriptorProvisioningStatus::InvalidDescriptor;
            return result;
        }
    } else {
        result.status = previous.status == HardwareDescriptorStoreStatus::StorageUnavailable
            ? ModuleDescriptorProvisioningStatus::StorageUnavailable : ModuleDescriptorProvisioningStatus::InvalidDescriptor;
        return result;
    }
    if (!InstanceUuid::assigned(result.uuid)) InstanceUuid::generate(result.uuid);
    CompactCborWriter writer(buffer.get(), capacity);
    if (!replaceUuid(payload, size, writer, result.uuid)
        || HardwareDescriptorCodec::decode(buffer.get(), writer.size(), HardwareDescriptorObjectKind::Module, scratch)
            != HardwareDescriptorDecodeStatus::Valid) {
        result.status = ModuleDescriptorProvisioningStatus::InvalidDescriptor;
        return result;
    }
    const auto write = store.write(HardwareDescriptorObjectKind::Module, buffer.get(), writer.size());
    // Text views returned to callers refer to the caller's payload.
    HardwareDescriptorCodec::decode(payload, size, HardwareDescriptorObjectKind::Module, scratch);
    std::memcpy(scratch.instanceId, result.uuid, sizeof(result.uuid));
    result.bank = write.bank;
    result.generation = write.generation;
    switch (write.status) {
        case HardwareDescriptorStoreStatus::Valid: break;
        case HardwareDescriptorStoreStatus::StorageUnavailable:
            result.status = ModuleDescriptorProvisioningStatus::StorageUnavailable; break;
        case HardwareDescriptorStoreStatus::WriteFailed:
            result.status = ModuleDescriptorProvisioningStatus::WriteFailed; break;
        default: result.status = ModuleDescriptorProvisioningStatus::VerificationFailed; break;
    }
    return result;
}
}
