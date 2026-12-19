// EnvNode: see repository LICENSE.
#pragma once
#include "ProcessorPlatform.h"

// The selected package owns the implementation. These flags describe availability.
#define ENVNODE_DRIVER_NONE 0
#define ENVNODE_DRIVER_AVAILABLE 1
#include ENVNODE_PLATFORM_HEADER(Drivers.h)

#if !defined(ENVNODE_ADC_CALIBRATION_DRIVER) || !defined(ENVNODE_SCT_DMA_DRIVER) || \
    !defined(ENVNODE_SCT_TIMER_DRIVER) || !defined(ENVNODE_PCNT_DRIVER)
#error "Incomplete processor driver selection"
#endif
