// EnvNode: see repository LICENSE.
#pragma once
#include "ProcessorAdc.h"

namespace EnvNode {
namespace ClassicAdcChannels {
// SCT routes only. Order determines timer context indices.
constexpr AdcChannelMap::Route Routes[] = {
    ProcessorAdc::Routes[6], // GPIO34
    ProcessorAdc::Routes[7], // GPIO35
    ProcessorAdc::Routes[0], // GPIO36
    ProcessorAdc::Routes[3], // GPIO39
};
static_assert(Routes[0].gpio == 34 && Routes[1].gpio == 35 &&
              Routes[2].gpio == 36 && Routes[3].gpio == 39, "Classic SCT context order changed");
}
}
