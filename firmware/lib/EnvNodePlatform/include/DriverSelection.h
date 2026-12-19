// EnvNode: see repository LICENSE.
#pragma once
#include "ProcessorPlatform.h"

// Implemented EnvNode drivers, independent of physical chip capabilities.
// DMA control and sample format must always select the same backend.
#define ENVNODE_DRIVER_NONE 0
#define ENVNODE_DRIVER_CLASSIC 1

#if defined(ENVNODE_PROCESSOR_CLASSIC)
#define ENVNODE_ADC_CALIBRATION_DRIVER ENVNODE_DRIVER_CLASSIC
#define ENVNODE_SCT_DMA_DRIVER ENVNODE_DRIVER_CLASSIC
#define ENVNODE_SCT_TIMER_DRIVER ENVNODE_DRIVER_CLASSIC
#define ENVNODE_PCNT_DRIVER ENVNODE_DRIVER_CLASSIC
#elif defined(ENVNODE_PROCESSOR_S3)
#define ENVNODE_ADC_CALIBRATION_DRIVER ENVNODE_DRIVER_NONE
#define ENVNODE_SCT_DMA_DRIVER ENVNODE_DRIVER_NONE
#define ENVNODE_SCT_TIMER_DRIVER ENVNODE_DRIVER_NONE
#define ENVNODE_PCNT_DRIVER ENVNODE_DRIVER_NONE
#else
#error "Missing processor driver selection"
#endif
