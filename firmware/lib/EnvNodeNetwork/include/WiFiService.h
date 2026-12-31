#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <vector>
#include "IWiFiService.h"
#include "INetworkConfiguration.h"
#include "Logger.h"

namespace EnvNode {

class WiFiService : public IWiFiService {
public:
    WiFiService(ILogger& logger, INetworkConfiguration& configurationService);

    void begin() override;
    void loop() override;
    bool connected() const override;
    bool inSetupAccessPointMode() const override;
    String ipAddress() const override;
    String hostname() const override;
    String bssid() const override;
    int channel() const override;
    int32_t rssi() const override;
    NetworkAddressSnapshot stationAddresses() const override;

private:
    enum class State {
        Uninitialized,
        Connecting,
        Connected,
        Reconnecting,
        SetupAccessPoint,
    };

    void startConnection();
    struct Candidate {
        uint8_t mac[6];
        int channel;
        int32_t signal;
    };
    void scanStations();
    void finishScan(int16_t count);
    void tryStation();
    void updateAttempt();
    std::vector<Candidate> candidates_;
    size_t nextCandidate_ = 0;
    static constexpr unsigned long StartupScanDelayMs = 500;
    static constexpr unsigned long StartupRetryDelayMs = 1000;
    static constexpr uint32_t StartupScanMsPerChannel = 500;
    bool startupRetry_ = false;
    unsigned long scanWaitStartMs_ = 0;
    unsigned long scanStartMs_ = 0;
    bool scanning_ = false;
    bool attempting_ = false;
    unsigned long attemptStartMs_ = 0;
    static constexpr unsigned long CandidateTimeoutMs = 7000;
    bool applyAddressConfiguration(const NetworkConfiguration& network);
    void startSetupAccessPoint();
    bool configurationIsValid() const;
    void logStateTransition(State nextState);
    void updateConnectedState();
    void updateReconnectingState();
    void logNetworkScanDiagnostics();

    ILogger& logger_;
    INetworkConfiguration& configurationService_;
    State state_ = State::Uninitialized;
    unsigned long connectionStartTimeMs_ = 0;
    unsigned long lastReconnectAttemptMs_ = 0;
    static constexpr unsigned long ConnectionTimeoutMs = 30000;
    static constexpr unsigned long ReconnectIntervalMs = 5000;
};

} // namespace EnvNode
