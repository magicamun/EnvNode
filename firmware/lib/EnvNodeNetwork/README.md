# EnvNodeNetwork

Shared ESP32 WiFi service and IWiFiService interface. WiFiService requires only ILogger and INetworkConfiguration. It does not include IConfigurationService, Configuration or sensor/actuator/controller types.

Existing construction with ConfigurationService remains source-compatible through the inherited read-only adapter. The service still owns station connection, reconnect attempts, setup-AP fallback, static address application and timeout scan diagnostics. Credentials and setup-AP naming retain their previous behavior. Existing include names WiFiService.h and IWiFiService.h remain unchanged.

PlatformIO discovers the local EnvNodeLogging and EnvNodeBaseConfiguration libraries through their public includes. Production builds use Arduino ESP32 WiFi; native lifecycle tests use test/support/WiFi.h.

EnvNode-owned files follow the repository LICENSE (LicenseRef-EnvNode-Use-and-Redistribution-1.0).

Both firmware targets scan asynchronously on startup and after losing WiFi.
They rank exact SSID matches by descending RSSI, log candidates and connect
using the selected channel and BSSID. After seven seconds without a connection
the next candidate gets a turn. The initial 30-second setup deadline still
applies. After a lost connection, the service waits five seconds before each
new scan round. SDK auto-reconnect is disabled so the service owns retries.
A failed or empty scan falls back to SSID-based connection for hidden networks.
There is no periodic forced roaming.
The connection log and diagnostics show BSSID, channel and RSSI. Power saving
is unchanged. Remove temporary controller AP locks before comparing AP selection.
