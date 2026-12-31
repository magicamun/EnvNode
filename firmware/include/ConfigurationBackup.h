// SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0
// See the repository root LICENSE.
#pragma once
#include "Configuration.h"
#include <memory>
namespace EnvNode {
constexpr size_t MaxConfigurationBackupLength = 96 * 1024;
struct BackupExportDiagnostics {
    const char* stage = "copy";
    const char* reservation = "skipped";
    size_t required = 0;
    size_t written = 0;
    size_t field = 0;
    size_t chunks = 0;
    uint32_t heap8 = 0;
    uint32_t largest8 = 0;
    uint32_t heap = 0;
    uint32_t largest = 0;
    void (*sample)(BackupExportDiagnostics&) = nullptr;
};
constexpr size_t BackupChunkSize = 1024;
class BackupSink {
public:
    virtual ~BackupSink() = default;
    virtual bool begin(size_t length) = 0;
    virtual size_t write(const uint8_t* data, size_t length) = 0;
};
bool streamConfigurationBackup(const Configuration& configuration, bool includePasswords,
    const char* firmwareVersion, BackupSink& sink, BackupExportDiagnostics& diagnostics);
bool encodeConfigurationBackup(const Configuration& configuration, bool includePasswords,
    const char* firmwareVersion, String& output, BackupExportDiagnostics* diagnostics = nullptr);
// Single-use, bounded import. decode releases the pages on success or failure.
class BackupImport {
public:
    class State;
    BackupImport();
    ~BackupImport();
    bool append(const uint8_t* data, size_t size);
    bool decode(const Configuration& current, std::unique_ptr<Configuration>& candidate, bool& passwords);
    size_t bytes() const { return bytes_; }
    size_t packed() const;
    const char* stage() const { return stage_; }
private:
    std::unique_ptr<State> state_;
    size_t bytes_ = 0;
    const char* stage_ = "state";
};
bool decodeConfigurationBackup(const String& input, const Configuration& current,
    Configuration& candidate, bool& includesPasswords);
// Web preview takes ownership of the decoded object, avoiding a second full model.
// On failure, candidate and includesPasswords remain unchanged.
bool decodeConfigurationBackupCandidate(const String& input, const Configuration& current,
    std::unique_ptr<Configuration>& candidate, bool& includesPasswords);
// Checked, exact-size allocation for restore on memory-constrained devices.
bool encodeConfigurationRecordBuffer(const Configuration& configuration,
    std::unique_ptr<uint8_t[]>& output, size_t& size);
// Compact, versioned NVS snapshot. Field names stay in the JSON download only.
bool encodeConfigurationRecord(const Configuration& configuration, std::vector<uint8_t>& output);
bool decodeConfigurationRecord(const std::vector<uint8_t>& input, const Configuration& current,
    Configuration& candidate);
}
