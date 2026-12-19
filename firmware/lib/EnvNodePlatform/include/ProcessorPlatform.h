// EnvNode: see repository LICENSE.
#pragma once

// Select the processor independently of application and board wiring.
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#if defined(ENVNODE_NATIVE_CLASSIC) || defined(ENVNODE_NATIVE_S3) || \
    defined(CONFIG_IDF_TARGET_ESP32) == defined(CONFIG_IDF_TARGET_ESP32S3)
#error "Select exactly one processor via the SDK"
#elif defined(CONFIG_IDF_TARGET_ESP32)
#define ENVNODE_PROCESSOR_CLASSIC 1
#else
#define ENVNODE_PROCESSOR_S3 1
#endif
#else
#if defined(ENVNODE_NATIVE_CLASSIC) == defined(ENVNODE_NATIVE_S3)
#error "Select exactly one processor for native tests"
#elif defined(ENVNODE_NATIVE_CLASSIC)
#define ENVNODE_PROCESSOR_CLASSIC 1
#else
#define ENVNODE_PROCESSOR_S3 1
#endif
#endif
