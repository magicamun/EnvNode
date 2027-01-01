#pragma once

#include <Arduino.h>
#include <time.h>
#include "ITimeService.h"
#include "ITimeConfiguration.h"
#include "IWiFiService.h"
#include "Logger.h"

namespace EnvNode {

class TimeService : public ITimeService {
public:
    TimeService(ILogger& logger, ITimeConfiguration& configurationService, IWiFiService& wifiService);

    bool applyTimezone();
    void begin() override;
    bool clockValid() const override;
    void loop() override;
    bool synchronized() const override;
    time_t now() const override;
    bool localCivilTime(tm& localTime) const override;
    String iso8601Utc() const override;
    String iso8601Local() const override;
    String iso8601Local(time_t timestamp) const override;
    uint32_t epoch() const override;

private:
    void startSynchronization();
    bool timezoneReady_ = false;
    String formatIso8601(time_t timestamp, bool local) const;

    ILogger& logger_;
    ITimeConfiguration& configurationService_;
    IWiFiService& wifiService_;
    bool syncStarted_ = false;
    bool synchronized_ = false;
};

} // namespace EnvNode
