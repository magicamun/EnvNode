# EnvNode: see repository LICENSE.
"""Host checks for the Classic profile audit. No generated files are written."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'scripts'))
import generate_hardware_profiles as profiles


class GpioProfilesTest(unittest.TestCase):
    def setUp(self):
        self.record = {
            'id': 'probe',
            'provisioning': {
                'gpios': [{'gpio': 4, 'capabilities': ['GpioCapability::DigitalInput']}],
                'i2cBuses': [{'bus': 'I2C0', 'sda': 21, 'scl': 22}],
                'moduleSlots': [{'slot': 'A', 'aux1': 34, 'aux2': 35, 'cs': 5}],
                'spiBus': {'clock': 18, 'miso': 36, 'mosi': 23},
            },
        }
        self.p = self.record['provisioning']

    def test_all_profiles_and_unused_pins(self):
        records = profiles.records()
        report = profiles.gpio_matrix(records)
        used = set()
        for record in records:
            self.assertIn(f"`{record['id']}`", report)
            used.update(profiles.gpio_roles(record))
        self.assertEqual({0, 2, 12}, profiles.B9_ALLOWED - used)

    def test_input_only_allowed_for_aux_miso_and_input(self):
        self.p['gpios'][0]['gpio'] = 39
        roles = profiles.gpio_roles(self.record)
        self.assertEqual(['A.AUX1'], roles[34])
        self.assertEqual(['A.AUX2'], roles[35])
        self.assertEqual(['SPI.MISO'], roles[36])
        self.assertEqual(['I'], roles[39])

    def test_general_output_and_pullup_require_output_pin(self):
        for cap in ('DigitalOutput', 'InternalPullup'):
            self.p['gpios'][0] = {'gpio': 34, 'capabilities': ['GpioCapability::'+cap]}
            with self.assertRaisesRegex(ValueError, 'probe GPIO 34 .*input-only'):
                profiles.gpio_roles(self.record)

    def test_bus_outputs_reject_input_only(self):
        for item, keys in [(self.p['i2cBuses'][0], ('sda', 'scl')),
                           (self.p['moduleSlots'][0], ('cs',)),
                           (self.p['spiBus'], ('clock', 'mosi'))]:
            for key in keys:
                with self.subTest(key=key):
                    old, item[key] = item[key], 39
                    with self.assertRaisesRegex(ValueError, 'probe GPIO 39 .*input-only'):
                        profiles.gpio_roles(self.record)
                    item[key] = old

    def test_reserved_and_nonexistent_are_distinguished(self):
        for pin in range(256):
            output = pin < 34
            self.p['gpios'][0]['gpio'] = pin
            if pin not in profiles.CLASSIC_INPUTS:
                with self.assertRaisesRegex(ValueError, 'invalid Classic GPIO'):
                    profiles.gpio_roles(self.record)
            elif pin not in profiles.B9_ALLOWED:
                with self.assertRaisesRegex(ValueError, 'outside B9'):
                    profiles.gpio_roles(self.record)
            else:
                self.assertIn(pin, profiles.gpio_roles(self.record))
                self.assertEqual(output, pin in profiles.CLASSIC_OUTPUTS)

    def test_invalid_capability_declarations(self):
        for names in ([], ['DigitalOutput'], ['GpioCapability::Unknown'],
                      ['GpioCapability::DigitalInput'] * 2, ['GpioCapability::AnalogInput']):
            self.p['gpios'][0]['capabilities'] = names
            with self.assertRaisesRegex(ValueError, 'probe GPIO 4'):
                profiles.gpio_roles(self.record)

    def test_shared_roles_survive_grouping(self):
        self.p['gpios'][0]['gpio'] = 18
        self.assertIn('I, SPI.CLOCK', profiles.gpio_matrix([self.record]))


if __name__ == '__main__':
    unittest.main()
