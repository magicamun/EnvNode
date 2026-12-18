// EnvNode: see repository LICENSE.
#include <unity.h>
#include "SystemInfo.h"
#include "DeviceIdentity.h"
#include "GeneralHeap.h"

// The native environment also links the GPIO actuator sources.
void pinMode(unsigned char, int) {}
void digitalWrite(unsigned char, int) {}

void test_chip_model_preserves_platform_name() {
    TEST_ASSERT_EQUAL_STRING("ESP32-test", EnvNode::chipModel());
}

void test_cpu_frequency_is_in_mhz() {
    TEST_ASSERT_EQUAL_UINT32(160, EnvNode::cpuFrequencyMHz());
}

void test_flash_size_is_in_bytes() {
    TEST_ASSERT_EQUAL_UINT32(8U * 1024U * 1024U, EnvNode::flashSizeBytes());
}

void test_device_mac_discards_upper_bits_and_preserves_byte_order() {
    TEST_ASSERT_EQUAL_HEX64(0x001122334455ULL, EnvNode::deviceMac48());
}

void test_free_heap_reports_total_available_bytes() {
    TEST_ASSERT_EQUAL_UINT32(200000, EnvNode::freeHeap());
}

void test_largest_heap_block_reports_contiguous_bytes() {
    TEST_ASSERT_EQUAL_UINT32(100000, EnvNode::largestHeapBlock());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_free_heap_reports_total_available_bytes);
    RUN_TEST(test_largest_heap_block_reports_contiguous_bytes);
    RUN_TEST(test_device_mac_discards_upper_bits_and_preserves_byte_order);
    RUN_TEST(test_chip_model_preserves_platform_name);
    RUN_TEST(test_cpu_frequency_is_in_mhz);
    RUN_TEST(test_flash_size_is_in_bytes);
    return UNITY_END();
}
