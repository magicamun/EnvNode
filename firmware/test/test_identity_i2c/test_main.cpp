// EnvNode: see repository LICENSE.
#include <unity.h>
#include "I2CBusController.h"
#include "I2CBusManager.h"
#include "IdentityEeprom24LC32.h"
#include "BoardProfile.h"
#include "TargetGpio.h"
#include <cstring>
using namespace EnvNode;
#ifdef ENVNODE_TEST_IDENTITY_SDA
constexpr uint8_t ExpectedSda = 16, ExpectedScl = 17;
#else
constexpr uint8_t ExpectedSda = 21, ExpectedScl = 22;
#endif
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*, size_t n) { return n; }
void pinMode(unsigned char, int) {}
void digitalWrite(unsigned char, int) {}
class Logger : public ILogger {
public:
    void begin(unsigned long) override {}
    void println(const char*) override {}
    void printf(const char*, ...) override {}
};
void setUp() { Wire=TwoWire(); Wire1=TwoWire(); arduinoTestMillis()=0; }
void tearDown() {}

void test_identity_eeprom_starts_on_configured_i2c0() {
    Logger logger;
    I2CBusManager buses(logger);
    TEST_ASSERT_TRUE(buses.beginIdentityBus());
    TEST_ASSERT_EQUAL(ExpectedSda, Wire.sda);
    TEST_ASSERT_EQUAL(ExpectedScl, Wire.scl);
    TEST_ASSERT_EQUAL(0, Wire1.begins);
    IdentityEeprom24LC32 eeprom(buses, 0x50, EnvNodeIdentityI2C.bus);
    uint8_t byte = 0;
    TEST_ASSERT_TRUE(eeprom.read(0, &byte, 1));
    TEST_ASSERT_FALSE(Wire.transmissions.empty());
    TEST_ASSERT_EQUAL(0x50, Wire.transmissions.front().address);
}

void test_port_map_requires_matching_i2c0_even_when_listed_second() {
    BoardPortMap map{};
    map.hardwareTargetId = TargetGpio::HardwareTargetId;
    map.gpioCount = 1;
    map.gpios[0].pin = 4;
    map.gpios[0].capabilities = static_cast<uint8_t>(GpioCapability::DigitalInput);
    map.spiClock = 18;
    map.spiMiso = 19;
    map.spiMosi = 23;
    map.busCount = 2;
    map.buses[0].bus = 1;
    map.buses[0].sda = 25;
    map.buses[0].scl = 26;
    auto& identity = map.buses[1];
    identity.bus = 0;
    identity.sda = ExpectedSda;
    identity.scl = ExpectedScl;
    TEST_ASSERT_TRUE(boardPortMapRuntimeSupported(map, map.minimumFirmware));
    identity.sda = ExpectedScl;
    identity.scl = ExpectedSda;
    TEST_ASSERT_FALSE(boardPortMapRuntimeSupported(map, map.minimumFirmware));
    identity.sda = ExpectedSda;
    identity.scl = ExpectedScl;
    identity.bus = 1;
    map.buses[0].bus = 0;
    TEST_ASSERT_FALSE(boardPortMapRuntimeSupported(map, map.minimumFirmware));
    map.buses[0] = identity;
    map.busCount = 1;
    TEST_ASSERT_FALSE(boardPortMapRuntimeSupported(map, map.minimumFirmware));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_identity_eeprom_starts_on_configured_i2c0);
    RUN_TEST(test_port_map_requires_matching_i2c0_even_when_listed_second);
    return UNITY_END();
}
