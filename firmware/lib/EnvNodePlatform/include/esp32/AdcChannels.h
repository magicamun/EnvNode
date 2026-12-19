// EnvNode: see repository LICENSE.
#pragma once
#include "AdcChannelLookup.h"

namespace EnvNode {
namespace ProcessorAdc {
// Physical channels in ESP-IDF soc/adc_channel.h order.
constexpr AdcChannelMap::Route Routes[] = {
    {36, {1, 0}}, {37, {1, 1}}, {38, {1, 2}}, {39, {1, 3}},
    {32, {1, 4}}, {33, {1, 5}}, {34, {1, 6}}, {35, {1, 7}},
    { 4, {2, 0}}, { 0, {2, 1}}, { 2, {2, 2}}, {15, {2, 3}}, {13, {2, 4}},
    {12, {2, 5}}, {14, {2, 6}}, {27, {2, 7}}, {25, {2, 8}}, {26, {2, 9}},
};
}
}
