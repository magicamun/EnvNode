// EnvNode: see repository LICENSE.
#pragma once
#include "DriverSelection.h"

#if ENVNODE_ADC_CALIBRATION_DRIVER == ENVNODE_DRIVER_AVAILABLE
#include ENVNODE_PLATFORM_HEADER(AdcCalibration.h)
#else
#error "No ADC calibration selected for this processor"
#endif
