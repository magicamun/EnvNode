#pragma once

#include "ILogTimeProvider.h"
#include "IMonotonicClock.h"

namespace EnvNode {

class SystemLogTimeProvider : public ILogTimeProvider {
public:
    explicit SystemLogTimeProvider(IMonotonicClock& monotonicClock);

    void setTimezoneReady(bool ready) { timezoneReady_ = ready; }
    uint32_t monotonicMs() const override;
    bool wallClockEpochSeconds(int64_t& epochSeconds) const override;

private:
    IMonotonicClock& monotonicClock_;
    bool timezoneReady_ = false;
};

} // namespace EnvNode
