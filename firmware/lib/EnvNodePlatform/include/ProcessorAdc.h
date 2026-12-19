// EnvNode: see repository LICENSE.
#pragma once
#include "ProcessorPlatform.h"
#include "AdcChannelLookup.h"

namespace EnvNode {
namespace ProcessorAdc {
// Physical routes from the respective ESP-IDF soc/adc_channel.h.
// A route does not authorize use by a board, the PortMap or the SCT driver.
constexpr AdcChannelMap::Route Routes[] = {
#if defined(ENVNODE_PROCESSOR_CLASSIC)
    {36, {1, 0}}, {37, {1, 1}}, {38, {1, 2}}, {39, {1, 3}},
    {32, {1, 4}}, {33, {1, 5}}, {34, {1, 6}}, {35, {1, 7}},
    { 4, {2, 0}}, { 0, {2, 1}}, { 2, {2, 2}}, {15, {2, 3}}, {13, {2, 4}},
    {12, {2, 5}}, {14, {2, 6}}, {27, {2, 7}}, {25, {2, 8}}, {26, {2, 9}},
#elif defined(ENVNODE_PROCESSOR_S3)
    { 1, {1, 0}}, { 2, {1, 1}}, { 3, {1, 2}}, { 4, {1, 3}}, { 5, {1, 4}},
    { 6, {1, 5}}, { 7, {1, 6}}, { 8, {1, 7}}, { 9, {1, 8}}, {10, {1, 9}},
    {11, {2, 0}}, {12, {2, 1}}, {13, {2, 2}}, {14, {2, 3}}, {15, {2, 4}},
    {16, {2, 5}}, {17, {2, 6}}, {18, {2, 7}}, {19, {2, 8}}, {20, {2, 9}},
#endif
};
}

inline bool resolveProcessorAdc(uint8_t gpio, AdcChannel& result) {
    return AdcChannelMap::lookup(ProcessorAdc::Routes, gpio, result);
}
}
