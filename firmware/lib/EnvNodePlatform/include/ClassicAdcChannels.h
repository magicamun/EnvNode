// EnvNode: see repository LICENSE.
#pragma once
#include "AdcChannelLookup.h"

namespace EnvNode {
namespace ClassicAdcChannels {
// SCT routes only. Order determines timer context indices.
constexpr AdcChannelMap::Route Routes[] = {
    {34, {1, 6}},
    {35, {1, 7}},
    {36, {1, 0}},
    {39, {1, 3}},
};
}
}
