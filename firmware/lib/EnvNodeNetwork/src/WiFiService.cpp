#include "WiFiService.h"
#include <Arduino.h>
#include <algorithm>
#include <cstring>

namespace EnvNode {

WiFiService::WiFiService(ILogger& logger, INetworkConfiguration& configurationService)
    : logger_(logger)
    , configurationService_(configurationService) {
}

void WiFiService::begin() {
    if (state_ != State::Uninitialized) {
        return;
    }

    if (!configurationIsValid()) {
        startSetupAccessPoint();
        return;
    }

    logStateTransition(State::Connecting);
    startConnection();
}

void WiFiService::loop() {
    switch (state_) {
        case State::Connecting:
            updateConnectedState();
            break;
        case State::Connected:
            if (WiFi.status() != WL_CONNECTED) {
                logStateTransition(State::Reconnecting);
                lastReconnectAttemptMs_ = millis();
                WiFi.disconnect();
            }
            break;
        case State::Reconnecting:
            updateReconnectingState();
            break;
        case State::SetupAccessPoint:
        case State::Uninitialized:
            break;
    }
}

bool WiFiService::connected() const {
    return state_ == State::Connected && WiFi.status() == WL_CONNECTED;
}

bool WiFiService::inSetupAccessPointMode() const {
    return state_ == State::SetupAccessPoint;
}

String WiFiService::ipAddress() const {
    if (connected()) {
        return WiFi.localIP().toString();
    }
    if (inSetupAccessPointMode()) {
        return WiFi.softAPIP().toString();
    }
    return String();
}

String WiFiService::hostname() const {
    return configurationService_.getNetworkConfiguration().hostname;
}

NetworkAddressSnapshot WiFiService::stationAddresses() const {
    NetworkAddressSnapshot result;
    if (!connected()) return result;
    result.ipAddress = WiFi.localIP().toString();
    result.subnetMask = WiFi.subnetMask().toString();
    result.gateway = WiFi.gatewayIP().toString();
    result.dns1 = WiFi.dnsIP(0).toString();
    result.dns2 = WiFi.dnsIP(1).toString();
    return result;
}

int32_t WiFiService::rssi() const {
    return connected() ? WiFi.RSSI() : 0;
}

String WiFiService::bssid() const {
    return connected() ? WiFi.BSSIDstr() : String();
}

int WiFiService::channel() const {
    return connected() ? WiFi.channel() : 0;
}

void WiFiService::scanStations() {
    candidates_.clear();
    nextCandidate_ = 0;
    scanning_ = true;
    scanStartMs_ = millis();
    const int16_t result = state_ == State::Connecting
        ? WiFi.scanNetworks(true, true, false, StartupScanMsPerChannel)
        : WiFi.scanNetworks(true, true);
    logger_.infof("WiFi scan start phase=%s start_ms=%lu rc=%d",
        state_ == State::Reconnecting ? "reconnect" : "startup", scanStartMs_, int(result));
    finishScan(result);
}

void WiFiService::finishScan(int16_t count) {
    if (count == WIFI_SCAN_RUNNING) return;
    // Measure up to the observed result, excluding candidate logging and sorting.
    const unsigned long elapsed = millis() - scanStartMs_;
    scanning_ = false;
    unsigned matches = 0;
    const auto& network = configurationService_.getNetworkConfiguration();
    // Arduino indexes scan records with uint8_t. Copy before freeing the scan.
    for (int i = 0; i < count && i < 256; ++i) {
        if (WiFi.SSID(i) != network.wifiSSID) continue;
        ++matches;
        const auto* mac = WiFi.BSSID(i);
        if (!mac || WiFi.channel(i) <= 0) continue;
        Candidate ap{{}, WiFi.channel(i), WiFi.RSSI(i)};
        memcpy(ap.mac, mac, sizeof(ap.mac));
        candidates_.push_back(ap);
        logger_.infof("WiFi candidate BSSID=%s channel=%d RSSI=%d dBm",
            WiFi.BSSIDstr(i).c_str(), ap.channel, int(ap.signal));
    }
    if (count < 0) {
        // The driver also reports timeouts as a generic scan failure.
        logger_.warnf("WiFi scan failed elapsed_ms=%lu rc=%d", elapsed, int(count));
        if (state_ == State::Connecting && !startupRetry_) {
            startupRetry_ = true;
            scanWaitStartMs_ = millis();
            logger_.infof("WiFi startup scan retry in %lu ms", StartupRetryDelayMs);
            return;
        }
    } else {
        logger_.infof("WiFi scan done elapsed_ms=%lu rc=%d aps=%d matches=%u usable=%u",
            elapsed, int(count), int(count), matches, static_cast<unsigned>(candidates_.size()));
        WiFi.scanDelete();
    }
    std::sort(candidates_.begin(), candidates_.end(),
        [](const Candidate& a, const Candidate& b) { return a.signal > b.signal; });
    tryStation();
}

void WiFiService::tryStation() {
    const auto& network = configurationService_.getNetworkConfiguration();
    attempting_ = true;
    attemptStartMs_ = millis();
    if (nextCandidate_ < candidates_.size()) {
        const auto& ap = candidates_[nextCandidate_++];
        const auto* m = ap.mac;
        logger_.infof("WiFi selecting BSSID=%02X:%02X:%02X:%02X:%02X:%02X channel=%d RSSI=%d dBm",
            m[0], m[1], m[2], m[3], m[4], m[5], ap.channel, int(ap.signal));
        WiFi.begin(network.wifiSSID.c_str(), network.wifiPassword.c_str(), ap.channel, m);
    } else {
        // Hidden SSIDs and failed scans still get a normal connection attempt.
        logger_.warn("WiFi fallback: connecting by SSID");
        WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
        WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
        WiFi.begin(network.wifiSSID.c_str(), network.wifiPassword.c_str());
    }
}

void WiFiService::updateAttempt() {
    if (scanning_) {
        finishScan(WiFi.scanComplete());
        return;
    }
    if (!attempting_ || millis() - attemptStartMs_ < CandidateTimeoutMs) return;
    if (nextCandidate_ < candidates_.size()) {
        logger_.warn("WiFi candidate timed out; trying next AP");
        WiFi.disconnect(false, false);
        tryStation();
    } else if (state_ == State::Reconnecting) {
        WiFi.disconnect(false, false);
        attempting_ = false;
        lastReconnectAttemptMs_ = millis();
    }
}

void WiFiService::startConnection() {
    const NetworkConfiguration& network = configurationService_.getNetworkConfiguration();

    logger_.debug("WiFi connection parameters:");
    logger_.debugf("SSID: '%s'", network.wifiSSID.c_str());
    logger_.debugf("SSID length: %u", static_cast<unsigned int>(network.wifiSSID.length()));
    logger_.debugf("Password length: %u", static_cast<unsigned int>(network.wifiPassword.length()));
    logger_.debugf("Hostname: '%s'", network.hostname.c_str());
    logger_.infof("WiFi target SSID='%s' length=%u",
        network.wifiSSID.c_str(),
        static_cast<unsigned int>(network.wifiSSID.length()));

    WiFi.mode(WIFI_STA);
    WiFi.setHostname(network.hostname.c_str());
    if (!applyAddressConfiguration(network)) {
        logger_.error("Static network configuration could not be applied");
        startSetupAccessPoint();
        return;
    }

    WiFi.setAutoReconnect(false);
    connectionStartTimeMs_ = millis();
    scanWaitStartMs_ = connectionStartTimeMs_;
    startupRetry_ = false;
    logger_.infof("WiFi startup scan delay_ms=%lu channel_ms=%u", StartupScanDelayMs,
        static_cast<unsigned>(StartupScanMsPerChannel));
    state_ = State::Connecting;
}

void WiFiService::startSetupAccessPoint() {
    const String apSsid = configurationService_.getNetworkConfiguration().hostname + "-Setup";
    WiFi.mode(WIFI_AP);
    WiFi.softAP(apSsid.c_str());
    logger_.infof("Setup access point started: %s", apSsid.c_str());
    state_ = State::SetupAccessPoint;
}

bool WiFiService::configurationIsValid() const {
    return !configurationService_.getNetworkConfiguration().wifiSSID.isEmpty();
}

bool WiFiService::applyAddressConfiguration(const NetworkConfiguration& network) {
    if (network.addressMode == NetworkAddressMode::Dhcp) return true;
    IPAddress address, gateway, subnet, dns1, dns2;
    if (!address.fromString(network.ipv4Address)
        || !gateway.fromString(network.gateway)
        || !subnet.fromString(network.subnetMask)
        || !dns1.fromString(network.dns1)) {
        return false;
    }
    if (!network.dns2.isEmpty() && !dns2.fromString(network.dns2)) return false;
    return WiFi.config(address, gateway, subnet, dns1, dns2);
}

void WiFiService::logStateTransition(State nextState) {
    if (nextState == state_) {
        return;
    }

    switch (nextState) {
        case State::Connecting:
            logger_.info("WiFi connecting");
            break;
        case State::Connected:
            logger_.info("WiFi connected");
            logger_.infof("WiFi BSSID=%s channel=%d RSSI=%d dBm",
                WiFi.BSSIDstr().c_str(), int(WiFi.channel()), int(WiFi.RSSI()));
            logger_.infof("IP: %s",
               WiFi.localIP().toString().c_str());
            break;
        case State::Reconnecting:
            logger_.warn("WiFi reconnecting");
            break;
        case State::SetupAccessPoint:
            logger_.info("Setup access point started");
            break;
        case State::Uninitialized:
            break;
    }

    state_ = nextState;
}

void WiFiService::updateConnectedState() {
    if (WiFi.status() == WL_CONNECTED) {
        attempting_ = false;
        candidates_.clear();
        logStateTransition(State::Connected);
        return;
    }

    if (millis() - connectionStartTimeMs_ >= ConnectionTimeoutMs) {
        logNetworkScanDiagnostics();
        startSetupAccessPoint();
    } else if (!scanning_ && !attempting_) {
        // Both waits count towards the original connection deadline.
        const auto delayMs = startupRetry_ ? StartupRetryDelayMs : StartupScanDelayMs;
        if (millis() - scanWaitStartMs_ >= delayMs) scanStations();
    } else {
        updateAttempt();
    }
}

void WiFiService::logNetworkScanDiagnostics() {
    const String configuredSsid =
        configurationService_.getNetworkConfiguration().wifiSSID;
    logger_.warnf(
        "WiFi connection timeout; scanning for target SSID='%s' length=%u",
        configuredSsid.c_str(),
        static_cast<unsigned int>(configuredSsid.length()));

    // Stop the timed-out association attempt before starting a foreground scan.
    // Keep the SDK's stored AP data untouched; EnvNode owns credentials in NVS.
    WiFi.disconnect(false, false);
    const int16_t networkCount = WiFi.scanNetworks(false, true);
    if (networkCount < 0) {
        logger_.errorf("WiFi diagnostic scan failed: result=%d",
            static_cast<int>(networkCount));
        return;
    }

    bool exactMatch = false;
    logger_.infof("WiFi diagnostic scan found %d networks",
        static_cast<int>(networkCount));
    for (int16_t index = 0; index < networkCount; ++index) {
        const String discoveredSsid = WiFi.SSID(index);
        const bool matches = discoveredSsid == configuredSsid;
        exactMatch = exactMatch || matches;
        logger_.infof(
            "WiFi scan SSID='%s' length=%u channel=%d RSSI=%d%s",
            discoveredSsid.c_str(),
            static_cast<unsigned int>(discoveredSsid.length()),
            static_cast<int>(WiFi.channel(index)),
            static_cast<int>(WiFi.RSSI(index)),
            matches ? " target=exact-match" : "");
    }
    WiFi.scanDelete();

    if (!exactMatch) {
        logger_.error(
            "Configured WiFi SSID was not found exactly in the 2.4 GHz scan");
    } else {
        logger_.warn(
            "Configured WiFi SSID is visible; connection failed after discovery");
    }
}

void WiFiService::updateReconnectingState() {
    if (WiFi.status() == WL_CONNECTED) {
        attempting_ = false;
        candidates_.clear();
        logStateTransition(State::Connected);
        return;
    }

    if (scanning_ || attempting_) {
        updateAttempt();
        return;
    }
    if (millis() - lastReconnectAttemptMs_ >= ReconnectIntervalMs) {
        const NetworkConfiguration& network = configurationService_.getNetworkConfiguration();
        if (!network.wifiSSID.isEmpty()) {
            scanStations();
        }
        lastReconnectAttemptMs_ = millis();
    }
}

} // namespace EnvNode
