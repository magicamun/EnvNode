// EnvNode: see repository LICENSE.
#pragma once
#include "AdcChannelLookup.h"

namespace EnvNode {
namespace ProcessorAdc {
// Physical channels in ESP-IDF soc/adc_channel.h order.
constexpr AdcChannelMap::Route Routes[] = {
    { 1, {1, 0}}, { 2, {1, 1}}, { 3, {1, 2}}, { 4, {1, 3}}, { 5, {1, 4}},
    { 6, {1, 5}}, { 7, {1, 6}}, { 8, {1, 7}}, { 9, {1, 8}}, {10, {1, 9}},
    {11, {2, 0}}, {12, {2, 1}}, {13, {2, 2}}, {14, {2, 3}}, {15, {2, 4}},
    {16, {2, 5}}, {17, {2, 6}}, {18, {2, 7}}, {19, {2, 8}}, {20, {2, 9}},
};
}
}
