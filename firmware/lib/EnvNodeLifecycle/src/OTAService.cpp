#include "OTAService.h"

#include <Update.h>

namespace EnvNode {

const char* otaStateName(OTAState state) {
    switch (state) {
        case OTAState::Idle: return "Idle";
        case OTAState::Uploading: return "Uploading";
        case OTAState::Verifying: return "Verifying";
        case OTAState::FirmwareStaged: return "Firmware staged";
        case OTAState::Failed: return "Failed";
        default: return "Unknown";
    }
}

OTAService::OTAService(ILogger& logger, IDeviceRestart& deviceRestart, IOTAUploadGuard* guard)
    : guard_(guard), logger_(logger), deviceRestart_(deviceRestart) {
}

bool OTAService::beginUpload(size_t totalBytes) {
    if (busy() || firmwareStaged()) return false;

    bytesReceived_ = 0;
    totalBytes_ = totalBytes;
    lastError_ = String();
    if (guard_) {
        guardHeld_ = true;
        if (!guard_->pauseForUpload()) {
            fail("Unable to pause acquisition for firmware upload.", false);
            return false;
        }
    }
    Update.clearError();
    const size_t updateSize = totalBytes_ == 0 ? UPDATE_SIZE_UNKNOWN : totalBytes_;
    if (!Update.begin(updateSize, U_FLASH)) {
        fail(updateError("Unable to initialize the firmware update."), false);
        return false;
    }

    state_ = OTAState::Uploading;
    logger_.info("OTA upload started");
    if (totalBytesKnown()) {
        logger_.infof("OTA expected size: %u bytes", static_cast<unsigned int>(totalBytes_));
    } else {
        logger_.info("OTA expected size: unknown");
    }
    return true;
}

bool OTAService::writeChunk(uint8_t* data, size_t length) {
    if (state_ != OTAState::Uploading || data == nullptr || length == 0) return false;
    if (!bytesReceived_) logger_.info("OTA first block received, starting flash write");
    const size_t written = Update.write(data, length);
    if (written != length) {
        bytesReceived_ += written;
        fail(updateError("Firmware data could not be written completely."), true);
        return false;
    }
    constexpr size_t interval = 128 * 1024;
    const size_t previous = bytesReceived_;
    bytesReceived_ += written;
    if (!previous || previous / interval != bytesReceived_ / interval) {
        logger_.infof("OTA written: %u bytes", static_cast<unsigned>(bytesReceived_));
    }
    return true;
}

bool OTAService::finishUpload() {
    if (state_ != OTAState::Uploading) return false;
    if (bytesReceived_ == 0) {
        fail("The uploaded firmware image is empty.", true);
        return false;
    }
    if (totalBytesKnown() && bytesReceived_ != totalBytes_) {
        fail("The firmware upload ended before the complete image was received.", true);
        return false;
    }

    state_ = OTAState::Verifying;
    logger_.infof("OTA verifying: %u bytes", static_cast<unsigned>(bytesReceived_));
    // With a known size, end(false) requires every expected byte. The true
    // variant is used only for the explicit unknown-size Update API mode.
    const bool finalized = Update.end(!totalBytesKnown());
    if (!finalized || Update.hasError()) {
        fail(updateError("Firmware verification or finalization failed."), true);
        return false;
    }

    state_ = OTAState::FirmwareStaged;
    lastError_ = String();
    logger_.infof("OTA staging succeeded: %u bytes", static_cast<unsigned int>(bytesReceived_));
    deviceRestart_.requestDeviceRestart();
    logger_.info("OTA requested device restart for staged firmware activation");
    return true;
}

void OTAService::abortUpload(const char* reason) {
    if (!busy()) return;
    fail(reason == nullptr ? String("Firmware upload was aborted.") : String(reason), true);
}

void OTAService::rejectUpload(const char* reason) {
    if (busy() || firmwareStaged()) return;
    fail(reason == nullptr ? String("Invalid firmware upload request.") : String(reason), false);
}

OTAState OTAService::state() const { return state_; }
size_t OTAService::bytesReceived() const { return bytesReceived_; }
size_t OTAService::totalBytes() const { return totalBytes_; }
bool OTAService::totalBytesKnown() const { return totalBytes_ != 0; }
uint8_t OTAService::progressPercent() const {
    if (!totalBytesKnown()) return 0;
    const size_t bounded = bytesReceived_ > totalBytes_ ? totalBytes_ : bytesReceived_;
    return static_cast<uint8_t>((bounded * 100U) / totalBytes_);
}
const String& OTAService::lastError() const { return lastError_; }
bool OTAService::firmwareStaged() const { return state_ == OTAState::FirmwareStaged; }
bool OTAService::restartRequired() const {
    return firmwareStaged() && deviceRestart_.deviceRestartPending();
}
bool OTAService::busy() const {
    return state_ == OTAState::Uploading || state_ == OTAState::Verifying;
}

void OTAService::fail(const String& reason, bool abortUpdate) {
    if (abortUpdate && Update.isRunning()) Update.abort();
    if (guardHeld_) {
        guardHeld_ = false;
        guard_->resumeAfterUploadFailure();
    }
    state_ = OTAState::Failed;
    lastError_ = reason;
    logger_.errorf("OTA upload failed after %u bytes: %s", static_cast<unsigned>(bytesReceived_), lastError_.c_str());
}

String OTAService::updateError(const char* fallback) const {
    const char* detail = Update.errorString();
    return detail != nullptr && detail[0] != '\0' && Update.hasError()
        ? String(detail) : String(fallback);
}

} // namespace EnvNode
