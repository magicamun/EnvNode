// EnvNode: see repository LICENSE (LicenseRef-EnvNode-Use-and-Redistribution-1.0).
#include <unity.h>
#include "WiFiService.h"
#include <string>
#include <vector>
using namespace EnvNode;
WiFiClass WiFi;
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*, size_t size) { return size; }
void pinMode(unsigned char, int) {}
void digitalWrite(unsigned char, int) {}
class NetworkSettings : public INetworkConfiguration {
public:
    NetworkConfiguration value;
    NetworkSettings() { value.hostname = "Fixture"; value.wifiSSID = "Lab"; value.wifiPassword = "secret"; }
    const NetworkConfiguration& getNetworkConfiguration() const override { return value; }
};
class TestLogger : public ILogger {
public:
    std::vector<std::string> messages;
    void begin(unsigned long) override {}
    void println(const char*) override {}
    void printf(const char*, ...) override {}
    void log(LogLevel, const char* text) override { messages.emplace_back(text); }
    bool contains(const char* text) const {
        for (const auto& message : messages) if (message.find(text) != std::string::npos) return true;
        return false;
    }
};
void setUp() { WiFi = WiFiClass{}; arduinoTestMillis() = 0; }
void tearDown() {}
void test_missing_credentials_start_setup_ap_once() {
    NetworkSettings settings; settings.value.wifiSSID = ""; TestLogger logger;
    WiFi.apAddress.fromString("192.168.4.1"); WiFiService service(logger, settings);
    service.begin(); service.begin(); service.loop();
    TEST_ASSERT_TRUE(service.inSetupAccessPointMode()); TEST_ASSERT_FALSE(service.connected());
    TEST_ASSERT_EQUAL(WIFI_AP, WiFi.currentMode); TEST_ASSERT_EQUAL(1, WiFi.apCalls);
    TEST_ASSERT_EQUAL(0, WiFi.beginCalls); TEST_ASSERT_EQUAL_STRING("Fixture-Setup", WiFi.apSsid.c_str());
    TEST_ASSERT_EQUAL_STRING("192.168.4.1", service.ipAddress().c_str());
    TEST_ASSERT_TRUE(service.stationAddresses().ipAddress.isEmpty());
}
void test_dhcp_connection_and_station_status() {
    NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings);
    service.begin(); service.begin();
    arduinoTestMillis() = 500; service.loop();
    TEST_ASSERT_EQUAL(WIFI_ALL_CHANNEL_SCAN, WiFi.scanMethod);
    TEST_ASSERT_EQUAL(WIFI_CONNECT_AP_BY_SIGNAL, WiFi.sortMethod);
    TEST_ASSERT_EQUAL(0, service.channel());
    TEST_ASSERT_TRUE(service.bssid().isEmpty());
    TEST_ASSERT_EQUAL(1, WiFi.beginCalls); TEST_ASSERT_EQUAL(0, WiFi.configCalls);
    TEST_ASSERT_EQUAL(WIFI_STA, WiFi.currentMode); TEST_ASSERT_EQUAL_STRING("Lab", WiFi.connectedSsid.c_str());
    TEST_ASSERT_EQUAL_STRING("secret", WiFi.connectedPassword.c_str());
    TEST_ASSERT_EQUAL_STRING("Fixture", WiFi.configuredHostname.c_str());
    TEST_ASSERT_FALSE(service.connected());
    WiFi.address.fromString("192.168.1.20"); WiFi.mask.fromString("255.255.255.0");
    WiFi.gateway.fromString("192.168.1.1"); WiFi.firstDns.fromString("1.1.1.1");
    WiFi.secondDns.fromString("8.8.8.8"); WiFi.currentStatus = WL_CONNECTED; service.loop();
    TEST_ASSERT_TRUE(service.connected()); TEST_ASSERT_EQUAL(-42, service.rssi());
    TEST_ASSERT_EQUAL_STRING("11:22:33:44:55:66",service.bssid().c_str());
    TEST_ASSERT_EQUAL(6,service.channel());
    TEST_ASSERT_EQUAL_STRING("192.168.1.20", service.stationAddresses().ipAddress.c_str());
    TEST_ASSERT_EQUAL_STRING("255.255.255.0", service.stationAddresses().subnetMask.c_str());
    TEST_ASSERT_EQUAL_STRING("192.168.1.1", service.stationAddresses().gateway.c_str());
    TEST_ASSERT_EQUAL_STRING("1.1.1.1", service.stationAddresses().dns1.c_str());
    TEST_ASSERT_EQUAL_STRING("8.8.8.8", service.stationAddresses().dns2.c_str());
}
void configureStatic(NetworkSettings& settings) {
    settings.value.addressMode = NetworkAddressMode::Static;
    settings.value.ipv4Address = "192.168.1.20"; settings.value.gateway = "192.168.1.1";
    settings.value.subnetMask = "255.255.255.0"; settings.value.dns1 = "1.1.1.1";
}
void test_static_configuration_applies_before_connection() {
    NetworkSettings settings; configureStatic(settings); TestLogger logger; WiFiService service(logger, settings);
    service.begin(); arduinoTestMillis() = 500; service.loop(); TEST_ASSERT_EQUAL(1, WiFi.configCalls); TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
    TEST_ASSERT_EQUAL_STRING("192.168.1.20", WiFi.address.toString().c_str());
    TEST_ASSERT_EQUAL_STRING("0.0.0.0", WiFi.secondDns.toString().c_str());
}
void test_invalid_static_address_falls_back_to_ap() {
    NetworkSettings settings; configureStatic(settings); settings.value.ipv4Address = "invalid";
    TestLogger logger; WiFiService service(logger, settings); service.begin();
    TEST_ASSERT_TRUE(service.inSetupAccessPointMode()); TEST_ASSERT_EQUAL(0, WiFi.beginCalls);
    TEST_ASSERT_EQUAL(0, WiFi.configCalls);
}
void test_driver_rejecting_static_configuration_falls_back_to_ap() {
    NetworkSettings settings; configureStatic(settings); WiFi.configResult = false;
    TestLogger logger; WiFiService service(logger, settings); service.begin();
    TEST_ASSERT_TRUE(service.inSetupAccessPointMode()); TEST_ASSERT_EQUAL(0, WiFi.beginCalls);
    TEST_ASSERT_EQUAL(1, WiFi.configCalls);
}
void test_timeout_scans_without_erasing_credentials_then_starts_ap() {
    NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings); service.begin();
    arduinoTestMillis() = 29999; service.loop(); TEST_ASSERT_EQUAL(1, WiFi.scanCalls);
    WiFi.accessPoints.push_back({"Lab", -50, 6}); WiFi.scanResult = 1;
    arduinoTestMillis() = 30000; service.loop();
    TEST_ASSERT_TRUE(service.inSetupAccessPointMode()); TEST_ASSERT_EQUAL(2, WiFi.scanCalls);
    TEST_ASSERT_EQUAL(2, WiFi.scanDeleteCalls); TEST_ASSERT_FALSE(WiFi.lastErase);
    TEST_ASSERT_FALSE(WiFi.lastWifiOff); TEST_ASSERT_TRUE(logger.contains("target=exact-match"));
    TEST_ASSERT_FALSE(logger.contains("secret"));
}
void test_failed_scan_still_starts_setup_ap() {
    NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings); service.begin();
    arduinoTestMillis() = 500; service.loop();
    WiFi.scanResult = -2; arduinoTestMillis() = 30000; service.loop();
    TEST_ASSERT_TRUE(service.inSetupAccessPointMode()); TEST_ASSERT_EQUAL(1, WiFi.scanDeleteCalls);
    TEST_ASSERT_TRUE(logger.contains("scan failed"));
}
void test_disconnect_retries_after_five_seconds_using_current_settings() {
    NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings); service.begin();
    arduinoTestMillis() = 500; service.loop();
    WiFi.currentStatus = WL_CONNECTED; service.loop(); WiFi.currentStatus = WL_DISCONNECTED;
    arduinoTestMillis() = 600; service.loop(); TEST_ASSERT_EQUAL(1, WiFi.disconnectCalls);
    TEST_ASSERT_FALSE(service.connected()); TEST_ASSERT_EQUAL(0, service.rssi());
    WiFi.scanMethod = WiFi.sortMethod = -1;
    settings.value.wifiSSID = "New-Lab"; settings.value.wifiPassword = "new-secret";
    arduinoTestMillis() = 5599; service.loop(); TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
    arduinoTestMillis() = 5600; service.loop(); TEST_ASSERT_EQUAL(2, WiFi.beginCalls);
    TEST_ASSERT_EQUAL(WIFI_ALL_CHANNEL_SCAN, WiFi.scanMethod);
    TEST_ASSERT_EQUAL(WIFI_CONNECT_AP_BY_SIGNAL, WiFi.sortMethod);
    TEST_ASSERT_EQUAL(300, WiFi.scanMsPerChannel);
    TEST_ASSERT_EQUAL_STRING("New-Lab", WiFi.connectedSsid.c_str());
    TEST_ASSERT_EQUAL_STRING("new-secret", WiFi.connectedPassword.c_str());
    WiFi.currentStatus = WL_CONNECTED; service.loop(); TEST_ASSERT_TRUE(service.connected());
}
void test_rank_candidates_and_rescan_after_loss() {
    NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings);
    WiFi.accessPoints = {{"Lab", -77, 1}, {"Lab", -58, 11}, {"Lab-Other", -30, 6}, {"Lab", -68, 6}};
    WiFi.scanResult = WIFI_SCAN_RUNNING;
    service.begin(); arduinoTestMillis() = 500; service.loop();
    TEST_ASSERT_FALSE(WiFi.autoReconnect);
    TEST_ASSERT_EQUAL(0, WiFi.beginCalls);
    WiFi.scanResult = 4; service.loop();
    TEST_ASSERT_EQUAL(2, WiFi.selectedId);
    TEST_ASSERT_EQUAL(11, WiFi.selectedChannel);
    TEST_ASSERT_TRUE(logger.contains("WiFi selecting"));
    TEST_ASSERT_TRUE(logger.contains("rc=4 aps=4 matches=3 usable=3"));
    arduinoTestMillis() = 7499; service.loop();
    TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
    arduinoTestMillis() = 7500; service.loop();
    TEST_ASSERT_EQUAL(4, WiFi.selectedId);
    TEST_ASSERT_EQUAL(6, WiFi.selectedChannel);
    arduinoTestMillis() = 14500; service.loop();
    TEST_ASSERT_EQUAL(1, WiFi.selectedId);
    WiFi.currentStatus = WL_CONNECTED; service.loop();
    WiFi.currentStatus = WL_DISCONNECTED; service.loop();
    WiFi.accessPoints[3].rssi = -42;
    arduinoTestMillis() = 19500; service.loop();
    TEST_ASSERT_EQUAL(2, WiFi.scanCalls);
    TEST_ASSERT_TRUE(logger.contains("phase=reconnect start_ms=19500 rc=4"));
    TEST_ASSERT_EQUAL(4, WiFi.selectedId);
    arduinoTestMillis() = 26500; service.loop();
    TEST_ASSERT_EQUAL(2, WiFi.selectedId);
    TEST_ASSERT_FALSE(logger.contains("secret"));
}

void test_failed_initial_scan_uses_ssid() {
    NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings);
    WiFi.scanResult = -2; service.begin();
    arduinoTestMillis() = 499; service.loop();
    TEST_ASSERT_EQUAL(0, WiFi.scanCalls);
    arduinoTestMillis() = 500; service.loop();
    TEST_ASSERT_EQUAL(500, WiFi.scanMsPerChannel);
    TEST_ASSERT_TRUE(logger.contains("phase=startup start_ms=500 rc=-2"));
    TEST_ASSERT_EQUAL(0, WiFi.beginCalls);
    arduinoTestMillis() = 1499; service.loop();
    TEST_ASSERT_EQUAL(1, WiFi.scanCalls);
    arduinoTestMillis() = 1500; service.loop();
    arduinoTestMillis() = 2500; service.loop();
    TEST_ASSERT_EQUAL(2, WiFi.scanCalls);
    TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
    TEST_ASSERT_TRUE(logger.contains("WiFi scan failed elapsed_ms=0 rc=-2"));
    TEST_ASSERT_EQUAL(0, WiFi.selectedId);
    TEST_ASSERT_EQUAL_STRING("Lab", WiFi.connectedSsid.c_str());
    WiFi.currentStatus = WL_CONNECTED; service.loop();
    TEST_ASSERT_TRUE(service.connected());
}

void test_async_failure_retries_then_selects_strongest() {
    NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings);
    arduinoTestMillis() = 1120;
    WiFi.scanResult = WIFI_SCAN_RUNNING;
    service.begin();
    arduinoTestMillis() = 1620; service.loop();
    TEST_ASSERT_TRUE(logger.contains("phase=startup start_ms=1620 rc=-1"));
    arduinoTestMillis() = 11620; service.loop();
    TEST_ASSERT_FALSE(logger.contains("WiFi scan failed"));
    WiFi.scanResult = -2;
    arduinoTestMillis() = 11621; service.loop();
    TEST_ASSERT_TRUE(logger.contains("WiFi scan failed elapsed_ms=10001 rc=-2"));
    arduinoTestMillis() = 12620; service.loop();
    TEST_ASSERT_EQUAL(1, WiFi.scanCalls);
    TEST_ASSERT_EQUAL(0, WiFi.beginCalls);
    WiFi.scanResult = WIFI_SCAN_RUNNING;
    arduinoTestMillis() = 12621; service.loop();
    TEST_ASSERT_EQUAL(2, WiFi.scanCalls);
    TEST_ASSERT_EQUAL(500, WiFi.scanMsPerChannel);
    WiFi.accessPoints = {{"Lab", -82, 1}, {"Lab", -59, 6}};
    WiFi.scanResult = 2;
    arduinoTestMillis() = 16000; service.loop();
    TEST_ASSERT_EQUAL(2, WiFi.selectedId);
    TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
    TEST_ASSERT_FALSE(logger.contains("WiFi fallback"));
}

void test_retry_does_not_extend_startup_deadline() {
    NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings);
    WiFi.scanResult = WIFI_SCAN_RUNNING;
    service.begin();
    arduinoTestMillis() = 500; service.loop();
    WiFi.scanResult = -2;
    arduinoTestMillis() = 10501; service.loop();
    WiFi.scanResult = WIFI_SCAN_RUNNING;
    arduinoTestMillis() = 11501; service.loop();
    WiFi.scanResult = -2;
    arduinoTestMillis() = 21502; service.loop();
    TEST_ASSERT_EQUAL(2, WiFi.scanCalls);
    TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
    TEST_ASSERT_TRUE(logger.contains("WiFi fallback"));
    arduinoTestMillis() = 29999; service.loop();
    TEST_ASSERT_FALSE(service.inSetupAccessPointMode());
    arduinoTestMillis() = 30000; service.loop();
    TEST_ASSERT_TRUE(service.inSetupAccessPointMode());
}

void test_successful_scan_distinguishes_empty_unmatched_and_unusable() {
    for (int count = 0; count <= 2; ++count) {
        WiFi = WiFiClass{};
        NetworkSettings settings; TestLogger logger; WiFiService service(logger, settings);
        WiFi.accessPoints = {{"Other", -55, 6}, {"Lab", -50, 0}};
        WiFi.scanResult = count;
        service.begin(); arduinoTestMillis() += 500; service.loop();
        TEST_ASSERT_TRUE(logger.contains("WiFi scan done"));
        TEST_ASSERT_FALSE(logger.contains("WiFi scan failed"));
        TEST_ASSERT_TRUE(logger.contains(count == 0 ? "aps=0 matches=0 usable=0" :
            count == 1 ? "aps=1 matches=0 usable=0" : "aps=2 matches=1 usable=0"));
        TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
        TEST_ASSERT_EQUAL(1, WiFi.scanCalls);
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_async_failure_retries_then_selects_strongest);
    RUN_TEST(test_retry_does_not_extend_startup_deadline);
    RUN_TEST(test_successful_scan_distinguishes_empty_unmatched_and_unusable);
    RUN_TEST(test_rank_candidates_and_rescan_after_loss);
    RUN_TEST(test_failed_initial_scan_uses_ssid);
    RUN_TEST(test_missing_credentials_start_setup_ap_once);
    RUN_TEST(test_dhcp_connection_and_station_status);
    RUN_TEST(test_static_configuration_applies_before_connection);
    RUN_TEST(test_invalid_static_address_falls_back_to_ap);
    RUN_TEST(test_driver_rejecting_static_configuration_falls_back_to_ap);
    RUN_TEST(test_timeout_scans_without_erasing_credentials_then_starts_ap);
    RUN_TEST(test_failed_scan_still_starts_setup_ap);
    RUN_TEST(test_disconnect_retries_after_five_seconds_using_current_settings);
    return UNITY_END();
}
