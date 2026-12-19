// EnvNode: see repository LICENSE.
#pragma once
#include <driver/adc.h>
#include "AdcChannelLookup.h"

namespace EnvNode {
class AdcTimer {
public:
    bool configure(AdcChannel adc) {
        if (adc.unit != 1) return false;
        channel_ = static_cast<adc1_channel_t>(adc.channel);
        return adc1_config_width(ADC_WIDTH_BIT_12) == ESP_OK &&
            adc1_config_channel_atten(channel_, ADC_ATTEN_DB_12) == ESP_OK;
    }

    int readRaw() const { return adc1_get_raw(channel_); }

private:
    adc1_channel_t channel_{};
};
}
