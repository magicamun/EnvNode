// EnvNode: see repository LICENSE.
#pragma once
#include <cassert>
#include <cstdint>

// Nonlinear test curve. Preserve 1600 mV for the existing DMA recovery cases.
struct esp_adc_cal_characteristics_t { unsigned id; };
static unsigned calibrations, conversions, lastCode, lastContext;
inline unsigned testMillivolts(unsigned code) { return code * code / 1600; }

inline void esp_adc_cal_characterize(int unit, int attenuation, int width, unsigned reference,
                                     esp_adc_cal_characteristics_t* context) {
    assert(unit == ADC_UNIT_1 && attenuation == ADC_ATTEN_DB_12);
    assert(width == ADC_WIDTH_BIT_12 && reference == 1100);
    context->id = ++calibrations;
}

inline unsigned esp_adc_cal_raw_to_voltage(unsigned code, const esp_adc_cal_characteristics_t* context) {
    assert(context->id && code <= 4095);
    lastCode = code;
    lastContext = context->id;
    ++conversions;
    return testMillivolts(code);
}
