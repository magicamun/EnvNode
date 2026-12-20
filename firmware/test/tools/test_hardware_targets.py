# EnvNode: see repository LICENSE.
"""Host-only checks of target selection, generated masks and mixed profiles."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile
import unittest

FIRMWARE = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(FIRMWARE / 'scripts'))
import generate_hardware_profiles as profiles
from hardware_targets import DIRECTORY, HEADER_PATH, load_targets, parse_target, target_header


class TargetTests(unittest.TestCase):
    def setUp(self):
        self.classic = profiles.TARGETS['classic-devkitc-wroom-38']
        self.data = json.loads((DIRECTORY / (self.classic.id + '.json')).read_text())

    def test_header_matches_source(self):
        self.assertEqual((FIRMWARE.parent / HEADER_PATH).read_text(), target_header(load_targets()))

    def test_invalid_target_data(self):
        for change in (dict(displayName='<invalid>'), dict(displayName=''), dict(hardwareTargetId=0), dict(hardwareTargetId=True), dict(hardwareTargetId=65535),
                       dict(processor='unknown'), dict(notExposed=[20]), dict(notExposed=[64]),
                       dict(reserved={'flash': [4, 4]}), dict(reserved={'uart': [True]}),
                       dict(reserved={'usb': [21]}), dict(notExposed=[22]),
                       dict(identityI2C=dict(bus=1, sda=21, scl=22)),
                       dict(identityI2C=dict(bus=0, sda=21, scl=21)),
                       dict(identityI2C=dict(bus=0, sda=34, scl=22))):
            with self.subTest(change=change), self.assertRaises(ValueError):
                parse_target(dict(self.data, **change))

    def test_duplicate_numeric_target(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name in ('first', 'second'):
                (root / (name + '.json')).write_text(json.dumps(dict(self.data, id=name)))
            with self.assertRaisesRegex(ValueError, 'duplicate numeric'):
                load_targets(root)

    def test_unknown_and_missing_target(self):
        record = profiles.records()[0]
        for name in ('missing', None):
            record['hardwareTarget'] = name
            with self.assertRaisesRegex(ValueError, 'unknown hardware target'):
                profiles.generate([record])
        del record['hardwareTarget']
        with self.assertRaisesRegex(ValueError, 'unknown hardware target'):
            profiles.gpio_roles(record)

    def test_identity_bus_must_match_exactly_once(self):
        record = profiles.records()[0]
        p = record['provisioning']
        bus = dict(bus='I2C0', sda=21, scl=22)
        for buses in ([], [bus, bus], [dict(bus, scl=17)], [dict(bus, sda=22, scl=21)]):
            p['i2cBuses'] = buses
            with self.assertRaisesRegex(ValueError, 'identity I2C0'):
                profiles.generate([record])
        p['i2cBuses'] = [dict(bus='I2C1', sda=16, scl=17), bus]
        profiles.gpio_roles(record)
        p['identityAddress'] = 0x51
        with self.assertRaisesRegex(ValueError, 'identity I2C0'):
            profiles.gpio_roles(record)

    def test_second_pinout_from_data_only(self):
        data = dict(self.data, id='probe-38', hardwareTargetId=2, notExposed=[4],
                    identityI2C=dict(bus=0, sda=16, scl=17))
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for record in (self.data, data):
                (root / (record['id'] + '.json')).write_text(json.dumps(record))
            targets = load_targets(root)
            other = targets[data['id']]
            self.assertIs(other.processor, self.classic.processor)
            self.assertNotIn(4, other.allowed)
            self.assertIn(37, other.allowed)
            self.assertIn(4, self.classic.allowed)
            (root / Path(HEADER_PATH).name).write_text(target_header(targets))
            source = r'''
#include "EnvNodeI2CConfiguration.h"
#include <cstdio>
using namespace EnvNode;
int main() {
    printf("%u %u\n", unsigned(EnvNodeIdentityI2C.sda), unsigned(EnvNodeIdentityI2C.scl));
    for (unsigned i=0; i<256; ++i) if (isTargetGpioAllowed(i)) printf("%u ", i);
}
'''
            cmd = ['c++', '-std=c++11', '-I', tmp, '-I', str(FIRMWARE / 'include'),
                   '-I', str(FIRMWARE / 'lib/EnvNodePlatform/include'),
                   '-I', str(FIRMWARE / 'lib/EnvNodeI2C/include'), '-DENVNODE_NATIVE_CLASSIC',
                   '-x', 'c++', '-', '-o', str(root / 'probe')]
            for target in targets.values():
                subprocess.run(cmd + ['-D' + target.selector], input=source, text=True, check=True)
                pins, allowed = subprocess.check_output([root / 'probe'], text=True).splitlines()
                self.assertEqual([target.sda, target.scl], list(map(int, pins.split())))
                self.assertEqual(target.allowed, set(map(int, allowed.split())))
            for flags in ([], ['-D' + target.selector for target in targets.values()]):
                result = subprocess.run(cmd + flags, input=source, text=True, capture_output=True)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn('Select exactly one EnvNode hardware target', result.stderr)

    def test_mixed_processor_generation(self):
        probe = parse_target(dict(self.data, id='probe-s3', hardwareTargetId=3, processor='esp32s3', policy='Probe',
                                  reserved={'usb': [19, 20]}, notExposed=[46],
                                  identityI2C=dict(bus=0, sda=8, scl=9)))
        targets = {**profiles.TARGETS, probe.id: probe}
        records = profiles.records()
        record = dict(records[0], id='probe', hardwareTarget=probe.id, boardProfileId=120,
                      name='Probe', testing=None, provisioning={
                          'identityBus': 'I2C0', 'identityAddress': 0x50,
                          'i2cBuses': [dict(bus='I2C0', sda=8, scl=9)],
                          'gpios': [dict(gpio=48, name='Out', capabilities=['GpioCapability::DigitalOutput']),
                                    dict(gpio=1, name='Analog', capabilities=['GpioCapability::AnalogInput'])],
                          'moduleSlots': [], 'spiBus': dict(clock=12, miso=13, mosi=14)})
        records.append(record)
        output = profiles.generate(records, targets)
        self.assertIn(probe.selector, output[HEADER_PATH])
        self.assertIn('GpioResource(48)', output['firmware/src/HardwareProfiles.generated.inc'])
        self.assertIn('## probe-s3', profiles.gpio_matrix(records, targets))
        self.assertIn('## probe-s3', profiles.gpio_nc_report(records, targets)[0])
        for pin in (19, 22, 46):
            record['provisioning']['gpios'][0]['gpio'] = pin
            with self.assertRaisesRegex(ValueError, f'probe GPIO {pin}'):
                profiles.generate(records, targets)


if __name__ == '__main__':
    unittest.main()
