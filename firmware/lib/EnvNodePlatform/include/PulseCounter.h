// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>
#include "DriverSelection.h"

// Host tests model a processor but have no physical counter.
#if defined(ARDUINO_ARCH_ESP32) && ENVNODE_PCNT_DRIVER == ENVNODE_DRIVER_CLASSIC
#define ENVNODE_HAS_PULSE_COUNTER 1
#include <driver/pcnt.h>
#include <soc/pcnt_struct.h>

namespace EnvNode {
namespace PulseCounter {
namespace detail {
// All claims and releases run on the main loop. Share one pool across translation units.
inline uint32_t& claimedUnits() {
    static uint32_t mask = 0;
    return mask;
}

inline int claim() {
    static_assert(PCNT_UNIT_MAX <= 32, "PCNT unit mask too small");
    auto& mask = claimedUnits();
    for (int unit = 0; unit < PCNT_UNIT_MAX; ++unit) {
        const uint32_t bit = 1U << unit;
        if (!(mask & bit)) {
            mask |= bit;
            return unit;
        }
    }
    return -1;
}

inline void release(int unit) {
    claimedUnits() &= ~(1U << unit);
}

// The Classic driver enables only the high-limit event for each owned unit.
inline void clearOverflow(int unit) {
    PCNT.int_clr.val = 1U << unit;
}

inline bool overflowed(int unit) {
    return (PCNT.int_raw.val & (1U << unit)) != 0;
}

} // namespace detail

inline void close(int index) {
    const auto unit = static_cast<pcnt_unit_t>(index);
    pcnt_counter_pause(unit);
    pcnt_intr_disable(unit);
    pcnt_event_disable(unit, PCNT_EVT_H_LIM);
    pcnt_set_pin(unit, PCNT_CHANNEL_0, PCNT_PIN_NOT_USED, PCNT_PIN_NOT_USED);
    detail::clearOverflow(index);
    detail::release(index);
}

inline int open(uint8_t gpio) {
    if (!GPIO_IS_VALID_GPIO(gpio)) return -1;
    const int index = detail::claim();
    if (index < 0) return -1;
    const auto unit = static_cast<pcnt_unit_t>(index);
    pcnt_config_t config = {};
    config.pulse_gpio_num = gpio;
    config.ctrl_gpio_num = PCNT_PIN_NOT_USED;
    config.unit = unit;
    config.channel = PCNT_CHANNEL_0;
    config.pos_mode = PCNT_COUNT_INC;
    config.neg_mode = PCNT_COUNT_DIS;
    config.lctrl_mode = PCNT_MODE_KEEP;
    config.hctrl_mode = PCNT_MODE_KEEP;
    config.counter_h_lim = 32767;
    config.counter_l_lim = -1;
    if (pcnt_unit_config(&config) != ESP_OK
        || pcnt_counter_pause(unit) != ESP_OK
        || gpio_set_pull_mode(static_cast<gpio_num_t>(gpio), GPIO_FLOATING) != ESP_OK
        || pcnt_filter_disable(unit) != ESP_OK
        || pcnt_intr_disable(unit) != ESP_OK
        || pcnt_event_enable(unit, PCNT_EVT_H_LIM) != ESP_OK) {
        close(index);
        return -1;
    }
    return index;
}

inline bool reset(int index) {
    if (pcnt_counter_clear(static_cast<pcnt_unit_t>(index)) != ESP_OK) return false;
    detail::clearOverflow(index);
    return true;
}

inline bool resume(int index) {
    return pcnt_counter_resume(static_cast<pcnt_unit_t>(index)) == ESP_OK;
}

inline bool pause(int index) {
    return pcnt_counter_pause(static_cast<pcnt_unit_t>(index)) == ESP_OK;
}

struct Reading {
    uint32_t pulses;
    bool overflow;
};

// Read only after pausing. A wrapped count is diagnostic data, not a driver failure.
inline bool read(int index, Reading& result) {
    int16_t count = 0;
    if (pcnt_get_counter_value(static_cast<pcnt_unit_t>(index), &count) != ESP_OK || count < 0)
        return false;
    result = {static_cast<uint32_t>(count), detail::overflowed(index)};
    return true;
}
} // namespace PulseCounter
} // namespace EnvNode
#endif
