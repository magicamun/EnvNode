#include "TimeService.h"
#include <time.h>
#include <sys/time.h>
#include <cstdlib>
#include <esp_sntp.h>
#include <Arduino.h>

namespace EnvNode {

namespace {
constexpr const char* DefaultTimezone = "CET-1CEST,M3.5.0/2,M10.5.0/3";
constexpr const char* DefaultNtpServer1 = "pool.ntp.org";
constexpr const char* DefaultNtpServer2 = "time.cloudflare.com";
}

TimeService::TimeService(ILogger& logger, ITimeConfiguration& configurationService, IWiFiService& wifiService)
    : logger_(logger)
    , configurationService_(configurationService)
    , wifiService_(wifiService) {
}

bool TimeService::applyTimezone() {
    const auto& zone = configurationService_.getTimeConfiguration().timezone;
    timezoneReady_ = setenv("TZ", zone.isEmpty() ? DefaultTimezone : zone.c_str(), 1) == 0;
    if (timezoneReady_) tzset();
    else logger_.error("Unable to set local timezone");
    return timezoneReady_;
}

void TimeService::begin() {
    // EnvNode applies the zone earlier, before hardware startup logs.
    if (!timezoneReady_ || syncStarted_) applyTimezone();
    syncStarted_ = false;
    synchronized_ = false;
}

void TimeService::loop() {
    if (!wifiService_.connected()) {
        return;
    }

    if (!syncStarted_) {
        startSynchronization();
        return;
    }

    if (synchronized_) {
        return;
    }

    // COMPLETED is consumed on read. Latch it for this synchronization session.
    if (esp_sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED && clockValid()) {
        synchronized_ = true;
        logger_.info("Time synchronized successfully");
        logger_.debugf("UTC timestamp: %s", iso8601Utc().c_str());
        logger_.debugf("Local timestamp: %s", iso8601Local().c_str());
    }
}

bool TimeService::synchronized() const {
    return synchronized_;
}

time_t TimeService::now() const {
    return time(nullptr);
}

bool TimeService::localCivilTime(tm& localTime) const {
    const time_t timestamp = now();
    return localtime_r(&timestamp, &localTime) != nullptr;
}

String TimeService::iso8601Utc() const {
    return formatIso8601(now(), false);
}

String TimeService::iso8601Local() const {
    return formatIso8601(now(), true);
}

String TimeService::iso8601Local(time_t timestamp) const {
    return formatIso8601(timestamp, true);
}

uint32_t TimeService::epoch() const {
    return static_cast<uint32_t>(now());
}

void TimeService::startSynchronization() {
    const TimeConfiguration& cfg = configurationService_.getTimeConfiguration();
    const char* ntpServer1 = cfg.ntpServer1.isEmpty() ? DefaultNtpServer1 : cfg.ntpServer1.c_str();
    const char* ntpServer2 = cfg.ntpServer2.isEmpty() ? DefaultNtpServer2 : cfg.ntpServer2.c_str();

    logger_.info("Time synchronization started");
    logger_.debugf("NTP servers: %s, %s", ntpServer1, ntpServer2);

    if (esp_sntp_enabled()) {
        esp_sntp_stop();
    }
    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, ntpServer1);
    esp_sntp_setservername(1, ntpServer2);
    esp_sntp_setservername(2, nullptr);
    esp_sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
    esp_sntp_init();
    syncStarted_ = true;
}

bool TimeService::clockValid() const {
    time_t t = now();
    return t > 1609459200; // 2021-01-01 UTC
}

String TimeService::formatIso8601(time_t timestamp, bool local) const {
    timeval tv;
    tv.tv_sec = timestamp;
    tv.tv_usec = 0;
    tm timeinfo;

    if (local) {
        localtime_r(&tv.tv_sec, &timeinfo);
    } else {
        gmtime_r(&tv.tv_sec, &timeinfo);
    }

    char buffer[40];
    if (local) {
        char tzOffset[8] = {0};
        snprintf(buffer, sizeof(buffer), "%04d-%02d-%02dT%02d:%02d:%02d",
                 timeinfo.tm_year + 1900,
                 timeinfo.tm_mon + 1,
                 timeinfo.tm_mday,
                 timeinfo.tm_hour,
                 timeinfo.tm_min,
                 timeinfo.tm_sec);
        if (strftime(tzOffset, sizeof(tzOffset), "%z", &timeinfo) != 0) {
            // Convert +HHMM to +HH:MM if necessary
            if (strlen(tzOffset) == 5) {
                return String(buffer) + String(tzOffset[0]) + String(tzOffset[1]) + String(tzOffset[2]) + ":" + String(tzOffset[3]) + String(tzOffset[4]);
            }
            return String(buffer) + String(tzOffset);
        }
        return String(buffer);
    }

    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02dT%02d:%02d:%02dZ",
             timeinfo.tm_year + 1900,
             timeinfo.tm_mon + 1,
             timeinfo.tm_mday,
             timeinfo.tm_hour,
             timeinfo.tm_min,
             timeinfo.tm_sec);
    return String(buffer);
}

} // namespace EnvNode
