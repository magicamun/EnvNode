// EnvNode: see repository LICENSE.
#pragma once
#include "DriverSelection.h"

#if ENVNODE_SCT_DMA_DRIVER == ENVNODE_DRIVER_AVAILABLE
#include ENVNODE_PLATFORM_HEADER(AdcDmaControl.h)
#else
#error "No ADC DMA controller selected for this processor"
#endif
