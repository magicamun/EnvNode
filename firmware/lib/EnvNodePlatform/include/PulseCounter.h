// EnvNode: see repository LICENSE.
#pragma once
#include <stdint.h>
#include "DriverSelection.h"

// Host tests model a processor but have no physical counter.
#if defined(ARDUINO_ARCH_ESP32) && ENVNODE_PCNT_DRIVER == ENVNODE_DRIVER_AVAILABLE
#define ENVNODE_HAS_PULSE_COUNTER 1
#include ENVNODE_PLATFORM_HEADER(PulseCounter.h)
#endif
