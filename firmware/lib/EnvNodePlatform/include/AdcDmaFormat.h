// EnvNode: see repository LICENSE.
#pragma once
#include "DriverSelection.h"

#if ENVNODE_SCT_DMA_DRIVER == ENVNODE_DRIVER_CLASSIC
#include <driver/adc.h>
#include <stdint.h>
#include <cstring>

namespace EnvNode {
namespace AdcDmaFormat {
struct Sample {
    uint8_t channel;
    uint16_t data;
};

constexpr auto OutputFormat = ADC_DIGI_OUTPUT_FORMAT_TYPE1;
constexpr unsigned SampleBytes = sizeof(adc_digi_output_data_t);
static_assert(SampleBytes == 2, "Unexpected Classic ADC DMA sample size");

// The caller checks the block length before decoding individual samples.
inline Sample decode(const uint8_t* bytes) {
    adc_digi_output_data_t word;
    std::memcpy(&word, bytes, SampleBytes);
    return {static_cast<uint8_t>(word.type1.channel), static_cast<uint16_t>(word.type1.data)};
}
}
}
#else
#error "No ADC DMA format selected for this processor"
#endif
