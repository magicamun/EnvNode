// EnvNode-owned: see ../../LICENSE (LicenseRef-EnvNode-Use-and-Redistribution-1.0).
#include "Esp32RainFrequencyInput.h"
#include "RainFrequencyConversion.h"
#include "PulseCounter.h"

#ifdef ENVNODE_HAS_PULSE_COUNTER
#include "MonotonicTime.h"
namespace {
constexpr uint64_t WindowUs = 250000;
}
#endif
namespace EnvNode {
Esp32RainFrequencyInput::~Esp32RainFrequencyInput() { stop(); }
void Esp32RainFrequencyInput::stop() {
#ifdef ENVNODE_HAS_PULSE_COUNTER
    if (unit_ >= 0) PulseCounter::close(unit_);
#endif
    unit_ = -1;
    running_ = false;
    gateOpen_ = false;
}
bool Esp32RainFrequencyInput::begin(uint8_t gpio) {
    stop();
#ifdef ENVNODE_HAS_PULSE_COUNTER
    unit_ = PulseCounter::open(gpio);
    if (unit_ < 0) return false;
    if (!startWindow()) {
        stop();
        return false;
    }
    running_ = true;
    gateOpen_ = true;
    return true;
#else
    (void)gpio;
    return false; // Unsupported hardware never pretends to acquire data.
#endif
}
bool Esp32RainFrequencyInput::startWindow() {
#ifdef ENVNODE_HAS_PULSE_COUNTER
    if (!PulseCounter::reset(unit_)) return false;
    startUs_ = static_cast<uint64_t>(monotonicTimeUs());
    return PulseCounter::resume(unit_);
#else
    return false;
#endif
}
RainFrequencyPoll Esp32RainFrequencyInput::poll(RainFrequencyWindow& result) {
    result = RainFrequencyWindow{};
    if (!running_) return RainFrequencyPoll::Failed;
#ifdef ENVNODE_HAS_PULSE_COUNTER
    // Restart only on the NEXT service pass, after observers/controllers have
    // handled the completed gate. Automatic heater transitions then happen
    // between gates instead of contaminating the next frequency window.
    if (!gateOpen_) {
        if (!startWindow()) { stop(); return RainFrequencyPoll::Failed; }
        gateOpen_ = true;
        return RainFrequencyPoll::Pending;
    }
    const uint64_t nowUs = static_cast<uint64_t>(monotonicTimeUs());
    if (nowUs - startUs_ < WindowUs) return RainFrequencyPoll::Pending;
    if (!PulseCounter::pause(unit_)) { stop(); return RainFrequencyPoll::Failed; }
    const uint64_t endUs = static_cast<uint64_t>(monotonicTimeUs());
    PulseCounter::Reading reading{};
    if (!PulseCounter::read(unit_, reading)) {
        stop();
        return RainFrequencyPoll::Failed;
    }
    result = rainFrequencyWindow(startUs_, endUs, reading.pulses, reading.overflow);
    gateOpen_ = false;
    return RainFrequencyPoll::Window;
#else
    return RainFrequencyPoll::Failed;
#endif
}
} // namespace EnvNode
