// EnvNode: see repository LICENSE.
#pragma once

// Only this header maps SDK and host selections to processor packages.
#ifdef ARDUINO_ARCH_ESP32
#include <sdkconfig.h>
#if defined(ENVNODE_NATIVE_CLASSIC) || defined(ENVNODE_NATIVE_S3) || \
    (defined(CONFIG_IDF_TARGET_ESP32) + defined(CONFIG_IDF_TARGET_ESP32S3)) != 1
#error "Select exactly one processor via the SDK"
#endif
#elif (defined(ENVNODE_NATIVE_CLASSIC) + defined(ENVNODE_NATIVE_S3)) != 1
#error "Select exactly one processor for native tests"
#endif

#if defined(ARDUINO_ARCH_ESP32) ? defined(CONFIG_IDF_TARGET_ESP32) : defined(ENVNODE_NATIVE_CLASSIC)
#define ENVNODE_PROCESSOR_CLASSIC 1
#define ENVNODE_PLATFORM_DIR esp32
#elif defined(ARDUINO_ARCH_ESP32) ? defined(CONFIG_IDF_TARGET_ESP32S3) : defined(ENVNODE_NATIVE_S3)
#define ENVNODE_PROCESSOR_S3 1
#define ENVNODE_PLATFORM_DIR esp32s3
#endif

// Expand the selected directory before stringifying the include path.
#define ENVNODE_PLATFORM_PATH_IMPL(path) #path
#define ENVNODE_PLATFORM_PATH(path) ENVNODE_PLATFORM_PATH_IMPL(path)
#define ENVNODE_PLATFORM_HEADER(file) ENVNODE_PLATFORM_PATH(ENVNODE_PLATFORM_DIR/file)
