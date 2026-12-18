// EnvNode: see repository LICENSE.
#include <unity.h>
#include "SystemInfo.h"
#include "MonotonicTime.h"
#include <type_traits>
#include "DeviceIdentity.h"
#include "GeneralHeap.h"
#include "ResetReason.h"
#include "RandomBytes.h"
#include "InstanceUuid.h"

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

static esp_reset_reason_t resetReason = ESP_RST_UNKNOWN;
esp_reset_reason_t esp_reset_reason() { return resetReason; }

void test_brownout_is_detected() {
    resetReason = ESP_RST_BROWNOUT;
    TEST_ASSERT_TRUE(EnvNode::wasBrownoutReset());
}

void test_other_reset_reasons_are_not_brownouts() {
    const esp_reset_reason_t reasons[] = {ESP_RST_POWERON, ESP_RST_SW, ESP_RST_WDT, ESP_RST_UNKNOWN};
    for (auto reason : reasons) {
        resetReason = reason;
        TEST_ASSERT_FALSE(EnvNode::wasBrownoutReset());
    }
}

void test_random_bytes_respect_requested_range() {
    const size_t lengths[] = {0, 1, 3, 16, 33};
    for (size_t length : lengths) {
        uint8_t bytes[35];
        for (auto& byte : bytes) byte = 0xA5;
        EnvNode::fillRandomBytes(bytes + 1, length);
        TEST_ASSERT_EQUAL_HEX8(0xA5, bytes[0]);
        for (size_t i = length + 1; i < sizeof(bytes); ++i) {
            TEST_ASSERT_EQUAL_HEX8(0xA5, bytes[i]);
        }
    }
}

void test_generated_instance_uuid_has_version_four_and_rfc_variant() {
    uint8_t uuid[EnvNode::InstanceUuid::Size];
    EnvNode::InstanceUuid::generate(uuid);
    TEST_ASSERT_EQUAL_HEX8(0x40, uuid[6] & 0xF0);
    TEST_ASSERT_EQUAL_HEX8(0x80, uuid[8] & 0xC0);
}

static int64_t timerUs = 0;
int64_t esp_timer_get_time() { return timerUs; }

void test_monotonic_time_preserves_signed_64_bit_microseconds() {
    static_assert(std::is_same<decltype(EnvNode::monotonicTimeUs()), int64_t>::value,
                  "Keep the signed 64-bit timer type");
    timerUs = 5000000000000LL;
    TEST_ASSERT_EQUAL_INT64(timerUs, EnvNode::monotonicTimeUs());
}

void test_monotonic_time_advances_across_32_bit_boundary() {
    timerUs = 4294967295LL;
    const int64_t before = EnvNode::monotonicTimeUs();
    ++timerUs;
    TEST_ASSERT_EQUAL_INT64(1, EnvNode::monotonicTimeUs() - before);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_monotonic_time_preserves_signed_64_bit_microseconds);
    RUN_TEST(test_monotonic_time_advances_across_32_bit_boundary);
    RUN_TEST(test_random_bytes_respect_requested_range);
    RUN_TEST(test_generated_instance_uuid_has_version_four_and_rfc_variant);
    RUN_TEST(test_brownout_is_detected);
    RUN_TEST(test_other_reset_reasons_are_not_brownouts);
    RUN_TEST(test_free_heap_reports_total_available_bytes);
    RUN_TEST(test_largest_heap_block_reports_contiguous_bytes);
    RUN_TEST(test_device_mac_discards_upper_bits_and_preserves_byte_order);
    RUN_TEST(test_chip_model_preserves_platform_name);
    RUN_TEST(test_cpu_frequency_is_in_mhz);
    RUN_TEST(test_flash_size_is_in_bytes);
    return UNITY_END();
}
