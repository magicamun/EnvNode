// EnvNode: see repository LICENSE.
#pragma once
#include "IWiFiService.h"
#include "HtmlEscaping.h"

namespace EnvNode {
inline String wifiDiagnostics(const IWiFiService& wifi, bool german) {
    if (!wifi.connected()) return {};
    const String bssid = wifi.bssid();
    const int channel = wifi.channel();
    if (bssid.isEmpty() || channel <= 0) return {};
    return String("<section class='card'><h2>WiFi</h2><div class='kv'><span>BSSID</span><span>")
        + escapeHtml(bssid) + "</span><span>" + (german ? "Kanal" : "Channel")
        + "</span><span>" + String(channel) + "</span><span>RSSI</span><span>"
        + String(int(wifi.rssi())) + " dBm</span></div></section>";
}
}
