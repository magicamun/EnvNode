# EnvNode: see repository LICENSE.
"""Host-only checks for processor selection and the profile generator."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

FIRMWARE = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(FIRMWARE / "scripts"))
from gpio_platforms import CLASSIC, S3


class ProcessorTests(unittest.TestCase):
    def test_isolated_processor_package(self):
        # Only the public headers are copied. Neither real processor is on the include path.
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for header in (FIRMWARE / "lib/EnvNodePlatform/include").glob("*.h"):
                (root / header.name).write_bytes(header.read_bytes())
            # Add the host registration only to the temporary copy of the selector.
            selector = root / "ProcessorPlatform.h"
            selection = selector.read_text().replace(
                "(defined(ENVNODE_NATIVE_CLASSIC) + defined(ENVNODE_NATIVE_S3))",
                "(defined(ENVNODE_NATIVE_CLASSIC) + defined(ENVNODE_NATIVE_S3) + defined(ENVNODE_NATIVE_PROBE))")
            selector.write_text(selection.replace(
                "#define ENVNODE_PLATFORM_DIR esp32s3",
                "#define ENVNODE_PLATFORM_DIR esp32s3\n#elif defined(ENVNODE_NATIVE_PROBE)\n"
                "#define ENVNODE_PLATFORM_DIR probe"))
            package = root / "probe"
            package.mkdir()
            (package / "Gpio.h").write_text("""
#include <stdint.h>
namespace EnvNode { namespace GpioCapabilities {
constexpr uint64_t InputMask = UINT64_C(1) << 51;
constexpr uint64_t OutputMask = 0, PullupMask = 0, AnalogMask = InputMask;
}}
""")
            (package / "AdcChannels.h").write_text("""
namespace EnvNode { namespace ProcessorAdc {
constexpr AdcChannelMap::Route Routes[] = {{51, {1, 7}}};
}}
""")
            (package / "SctChannels.h").write_text("""
#include "ProcessorAdc.h"
namespace EnvNode { namespace AdcChannelMap {
constexpr Route Routes[] = {ProcessorAdc::Routes[0]};
}}
""")
            (package / "AdcCalibration.h").write_text("""
namespace EnvNode { struct AdcCalibration {
    unsigned millivolts(unsigned raw) const { return raw * 3; }
}; }
""")
            drivers = """
#define ENVNODE_ADC_CALIBRATION_DRIVER ENVNODE_DRIVER_AVAILABLE
#define ENVNODE_SCT_TIMER_DRIVER ENVNODE_DRIVER_AVAILABLE
#define ENVNODE_SCT_DMA_DRIVER ENVNODE_DRIVER_NONE
#define ENVNODE_PCNT_DRIVER ENVNODE_DRIVER_NONE
"""
            (package / "Drivers.h").write_text(drivers)
            source = '''
#include "ProcessorPlatform.h"
#if defined(ENVNODE_PROCESSOR_CLASSIC) || defined(ENVNODE_PROCESSOR_S3)
#error Unexpected fallback
#endif
#include "GpioCapabilities.h"
#include "AcquisitionModeSelection.h"
#include "AdcChannelMap.h"
#include "AdcCalibration.h"
#include "PulseCounter.h"
using namespace EnvNode;
static_assert(supportsDigitalInput(51) && !supportsDigitalOutput(51), "GPIO");
static_assert(!supportsDigitalInput(1) && supportsAnalogInput(51), "masks");
static_assert(ENVNODE_SCT_MODE == ENVNODE_SCT_TIMER_MODE, "timer");
static_assert(!ENVNODE_RAIN_FREQUENCY_AVAILABLE, "PCNT");
int main() {
    AdcChannel adc{};
    return !(resolveAdcChannel(51, adc) && adc.channel == 7 &&
             AdcCalibration{}.millivolts(20) == 60);
}
'''
            cmd = ["c++", "-std=c++11", "-DENVNODE_NATIVE_PROBE", "-I", tmp,
                   "-x", "c++", "-", "-o", str(root / "test")]
            subprocess.run(cmd, input=source, text=True, check=True)
            subprocess.run([str(root / "test")], check=True)
            (package / "Drivers.h").write_text(drivers + "#undef ENVNODE_PCNT_DRIVER\n")
            result = subprocess.run(cmd, input=source, text=True, capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("Incomplete processor driver selection", result.stderr)

    def test_driverless_configuration(self):
        self.probe('''
#include "SensorDriverAvailability.h"
#include <cassert>
using namespace EnvNode;
using S = SensorImplementation;
struct Slot { S implementation; bool enabled; };
int main() {
    Slot slots[] = {{S::SCT013, false}, {S::RainDetector, false}, {S::RainGauge, true}};
    assert(sensorDriversAvailableForRestore(slots));
    for (int i = 0; i < 2; ++i) {
        slots[i].enabled = true;
        assert(!sensorDriversAvailableForRestore(slots));
        assert(!sensorActivationAllowed(slots[i].implementation, true));
        assert(sensorActivationAllowed(S::Ads1115, true));
        slots[i].enabled = false;
    }
    assert(sensorDriversAvailableForRestore(slots));
}
''', "ENVNODE_NATIVE_S3")

    def test_sct_off_excludes_both_backends(self):
        source = '''
#include "EspSctInput.cpp"
#include "EspSctDmaInput.cpp"
static_assert(ENVNODE_SCT_MODE == ENVNODE_SCT_OFF, "unexpected fallback");
int main() {}
'''
        self.probe(source, "ENVNODE_NATIVE_S3")
        self.probe(source, "ENVNODE_NATIVE_S3", "ENVNODE_SCT_DMA")
        self.probe('''
#include "DriverSelection.h"
#undef ENVNODE_SCT_DMA_DRIVER
#define ENVNODE_SCT_DMA_DRIVER ENVNODE_DRIVER_NONE
''' + source, "ENVNODE_NATIVE_CLASSIC", "ENVNODE_SCT_DMA")

    def test_sensor_drivers(self):
        for model, dma, mode, rain in (("CLASSIC", False, "TIMER_MODE", "true"),
                                       ("CLASSIC", True, "DMA_MODE", "true"),
                                       ("S3", False, "OFF", "false"),
                                       ("S3", True, "OFF", "false")):
            flags = ["ENVNODE_NATIVE_" + model]
            if dma:
                flags.append("ENVNODE_SCT_DMA")
            self.probe(f'''
#include "SensorDriverAvailability.h"
using namespace EnvNode;
using S = SensorImplementation;
static_assert(ENVNODE_SCT_MODE == ENVNODE_SCT_{mode}, "mode");
static_assert(sensorDriverAvailable(S::SCT013) == {str(mode != "OFF").lower()}, "SCT");
static_assert(sensorDriverAvailable(S::RainDetector) == {rain}, "PCNT");
static_assert(sensorDriverAvailable(S::RainGauge), "rain gauge");
static_assert(sensorDriverAvailable(S::Ads1115), "external ADC");
static_assert(sensorDriverAvailable(S::SimulatedPressure), "simulation");
int main() {{}}
''', *flags)

    def test_unavailable_counter_reports_failure(self):
        source = '''
#include "Esp32RainFrequencyInput.cpp"
#include <cassert>
#ifdef ENVNODE_HAS_PULSE_COUNTER
#error Unexpected PCNT backend
#endif
int main() {
    EnvNode::Esp32RainFrequencyInput input;
    EnvNode::RainFrequencyWindow w;
    w.fault = EnvNode::RainFrequencyFault::None;
    assert(!input.begin(4));
    assert(input.poll(w) == EnvNode::RainFrequencyPoll::Failed);
    assert(w.fault == EnvNode::RainFrequencyFault::DriverError);
    input.stop();
}
'''
        self.probe(source, "ENVNODE_NATIVE_CLASSIC")
        self.probe(source, "ENVNODE_NATIVE_S3")
        self.probe(source, "ARDUINO_ARCH_ESP32", "CONFIG_IDF_TARGET_ESP32S3")

    def test_s3_rejects_classic_dma(self):
        for header, component in (("AdcDmaControl", "controller"), ("AdcDmaFormat", "format")):
            self.probe(f'#include "{header}.h"\nint main() {{}}', "ENVNODE_NATIVE_S3",
                       "ENVNODE_SCT_DMA", error="No ADC DMA " + component + " selected")

    def test_s3_rejects_classic_calibration(self):
        self.probe('#include "AdcCalibration.h"\nint main() {}', "ENVNODE_NATIVE_S3",
                   error="No ADC calibration selected")

    def test_driver_selection(self):
        for model, sdk, driver in (("CLASSIC", "ESP32", "AVAILABLE"), ("S3", "ESP32S3", "NONE")):
            source = f'''
#include "DriverSelection.h"
static_assert(ENVNODE_DRIVER_NONE != ENVNODE_DRIVER_AVAILABLE, "ambiguous backend");
static_assert(ENVNODE_ADC_CALIBRATION_DRIVER == ENVNODE_DRIVER_{driver}, "calibration");
static_assert(ENVNODE_SCT_DMA_DRIVER == ENVNODE_DRIVER_{driver}, "DMA");
static_assert(ENVNODE_SCT_TIMER_DRIVER == ENVNODE_DRIVER_{driver}, "timer");
static_assert(ENVNODE_PCNT_DRIVER == ENVNODE_DRIVER_{driver}, "PCNT");
int main() {{}}
'''
            self.probe(source, "ENVNODE_NATIVE_" + model)
            self.probe(source, "ARDUINO_ARCH_ESP32", "CONFIG_IDF_TARGET_" + sdk, "ENVNODE_TESTER")

    def test_generator_parity(self):
        for name, chip in (("CLASSIC", CLASSIC), ("S3", S3)):
            rows = self.probe(r'''
#include "GpioCapabilities.h"
#include "ProcessorAdc.h"
#include <cstdio>
using namespace EnvNode;
int main() {
    printf("%zu\n", sizeof(ProcessorAdc::Routes) / sizeof(ProcessorAdc::Routes[0]));
    for (int p = 0; p < 256; ++p) {
        AdcChannel adc{};
        bool found = resolveProcessorAdc(p, adc);
        printf("%d %d %d %d %d %d %d\n", supportsDigitalInput(p), supportsDigitalOutput(p),
               supportsInternalPullup(p), supportsAnalogInput(p), found, adc.unit, adc.channel);
    }
}
''', "ENVNODE_NATIVE_" + name).splitlines()
            pins = chip.adc[0] + chip.adc[1]
            self.assertEqual(len(set(pins)), len(pins))
            self.assertTrue(set(pins) <= chip.inputs)
            self.assertEqual(int(rows.pop(0)), len(pins))
            self.assertEqual(len(rows), 256)
            for pin, row in enumerate(rows):
                adc = chip.adc_channel(pin)
                analog = chip.analog if chip is CLASSIC else chip.adc[0]
                expected = (pin in chip.inputs, pin in chip.outputs, pin in chip.pullups,
                            pin in analog, adc is not None, *(adc or (0, 0)))
                self.assertEqual(tuple(map(int, row.split())), expected, (name, pin))

    def test_s3_has_no_classic_board_or_sct_fallback(self):
        self.probe('#include "TargetGpio.h"\nint main() {}', "ENVNODE_NATIVE_S3",
                   "ENVNODE_TARGET_CLASSIC_DEVKITC", error="Select GPIO reservations")
        self.probe('#include "AdcChannelMap.h"\nint main() {}', "ENVNODE_NATIVE_S3",
                   error="No SCT ADC channel map")

    def test_s3_gpio(self):
        rows = self.probe('''
#include "GpioCapabilities.h"
#include <cstdio>
using namespace EnvNode;
int main() {
    for (int p = 0; p < 256; ++p)
        printf("%d%d%d%d\\n", supportsDigitalInput(p), supportsDigitalOutput(p),
               supportsInternalPullup(p), supportsAnalogInput(p));
}
''', "ENVNODE_NATIVE_S3").splitlines()
        self.assertEqual(len(rows), 256)
        for pin, row in enumerate(rows):
            io = pin <= 21 or 26 <= pin <= 48
            self.assertEqual(row, str(int(io)) * 3 + str(int(1 <= pin <= 10)), pin)

    def probe(self, source, *defines, error=None):
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "probe"
            (Path(tmp) / "sdkconfig.h").touch()
            cmd = ["c++", "-std=c++11", "-I", tmp, "-I", str(FIRMWARE / "include"),
                   "-I", str(FIRMWARE / "src"), "-I", str(FIRMWARE / "lib/EnvNodePlatform/include"),
                   "-I", str(FIRMWARE / "lib/EnvNodeI2C/include"),
                   *["-D" + flag for flag in defines], "-x", "c++", "-", "-o", str(binary)]
            result = subprocess.run(cmd, input=source, text=True, capture_output=True)
            if error:
                self.assertNotEqual(0, result.returncode)
                self.assertIn(error, result.stderr)
                return
            self.assertEqual(0, result.returncode, result.stderr)
            return subprocess.check_output([binary], text=True)

    def test_selection(self):
        for model, sdk in (("CLASSIC", "ESP32"), ("S3", "ESP32S3")):
            source = f'''#include "ProcessorPlatform.h"
#ifndef ENVNODE_PROCESSOR_{model}
#error Wrong processor
#endif
int main() {{}}
'''
            self.probe(source, "ENVNODE_NATIVE_" + model)
            self.probe(source, "ARDUINO_ARCH_ESP32", "CONFIG_IDF_TARGET_" + sdk)

    def test_invalid_selection(self):
        source = '#include "ProcessorPlatform.h"\nint main() {}'
        for flags in ([], ["ENVNODE_TESTER"], ["ENVNODE_TARGET_CLASSIC_DEVKITC"],
                      ["ENVNODE_NATIVE_CLASSIC", "ENVNODE_NATIVE_S3"],
                      ["ARDUINO_ARCH_ESP32", "CONFIG_IDF_TARGET_ESP32C3"],
                      ["ARDUINO_ARCH_ESP32", "CONFIG_IDF_TARGET_ESP32", "CONFIG_IDF_TARGET_ESP32S3"],
                      ["ARDUINO_ARCH_ESP32", "CONFIG_IDF_TARGET_ESP32", "ENVNODE_NATIVE_S3"]):
            self.probe(source, *flags, error="Select exactly one processor")


if __name__ == "__main__":
    unittest.main()
