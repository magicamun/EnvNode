// EnvNode: see repository LICENSE.
#pragma once
#include "DriverSelection.h"

#if ENVNODE_ADC_CALIBRATION_DRIVER == ENVNODE_DRIVER_CLASSIC
#include <stdint.h>
#include <esp_adc_cal.h>

namespace EnvNode {
// Classic SCT uses ADC1. The default reference applies when no eFuse data is available.
class AdcCalibration {
public:
    void begin() {
        esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_12, ADC_WIDTH_BIT_12, 1100, &characteristics_);
    }

    uint32_t millivolts(uint32_t raw) const {
        return esp_adc_cal_raw_to_voltage(raw, &characteristics_);
    }

private:
    esp_adc_cal_characteristics_t characteristics_{};
};
}
#else
#error "No ADC calibration selected for this processor"
#endif
