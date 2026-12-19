# EnvNode: see repository LICENSE.
"""Host checks for the Classic profile audit. No generated files are written."""
from dataclasses import replace
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'scripts'))
import generate_hardware_profiles as profiles

CLASSIC = profiles.TARGETS['classic-devkitc-wroom-38']


class GpioProfilesTest(unittest.TestCase):
    def test_classic_sct_permissions(self):
        for record in profiles.records():
            expected = {34, 35}
            if record['boardProfile'] == 'EnvNodeWeather':
                expected.update((36, 39))
            self.assertEqual(expected, {p['gpio'] for p in record['provisioning']['gpios']
                                        if 'GpioCapability::SctInput' in p['capabilities']}, record['id'])

    def test_sct_requires_analog_permission(self):
        record = profiles.records()[0]
        gpio = next(g for g in record['provisioning']['gpios'] if g['gpio'] == 34)
        gpio['capabilities'] = ['GpioCapability::SctInput']
        with self.assertRaisesRegex(ValueError, 'SCT requires ADC1'):
            profiles.gpio_roles(record)

    def test_existing_identity_wiring(self):
        for record in profiles.records():
            p = record['provisioning']
            self.assertEqual(('I2C0', 0x50), (p['identityBus'], p['identityAddress']))
            target = profiles.TARGETS[record['hardwareTarget']]
            self.assertEqual([(target.sda, target.scl)], [(b['sda'], b['scl'])
                                                        for b in p['i2cBuses'] if b['bus'] == 'I2C0'])

    def setUp(self):
        self.record = {
            'id': 'probe', 'hardwareTarget': CLASSIC.id,
            'provisioning': {
                'identityBus': 'I2C0', 'identityAddress': 0x50,
                'gpios': [{'gpio': 4, 'capabilities': ['GpioCapability::DigitalInput']}],
                'i2cBuses': [{'bus': 'I2C0', 'sda': 21, 'scl': 22}],
                'moduleSlots': [{'slot': 'A', 'aux1': 34, 'aux2': 35, 'cs': 5}],
                'spiBus': {'clock': 18, 'miso': 36, 'mosi': 23},
            },
        }
        self.p = self.record['provisioning']

    def test_all_profiles_and_unused_pins(self):
        records = [r for r in profiles.records() if r['hardwareTarget'] == CLASSIC.id]
        report = profiles.gpio_matrix(records)
        used = set()
        for record in records:
            self.assertIn(f"`{record['id']}`", report)
            used.update(profiles.gpio_roles(record))
        self.assertEqual({0, 2, 12}, CLASSIC.allowed - used)

    def test_input_only_allowed_for_aux_miso_and_input(self):
        self.p['gpios'][0]['gpio'] = 39
        roles = profiles.gpio_roles(self.record)
        self.assertEqual(['A.AUX1'], roles[34])
        self.assertEqual(['A.AUX2'], roles[35])
        self.assertEqual(['SPI.MISO'], roles[36])
        self.assertEqual(['I'], roles[39])

    def test_general_output_and_pullup_require_output_pin(self):
        for cap, error in [('DigitalOutput', 'input-only'), ('InternalPullup', 'no internal pull-up')]:
            self.p['gpios'][0] = {'gpio': 34, 'capabilities': ['GpioCapability::'+cap]}
            with self.assertRaisesRegex(ValueError, 'probe GPIO 34 .*' + error):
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

    def test_classic_b9_baseline(self):
        classic = CLASSIC
        self.assertEqual(set(range(40)) - {20, 24, 28, 29, 30, 31}, classic.processor.inputs)
        self.assertEqual(classic.processor.inputs - set(range(34, 40)), classic.processor.outputs)
        self.assertEqual(classic.processor.outputs, classic.processor.pullups)
        self.assertEqual(set(range(32, 40)), classic.processor.analog)
        self.assertEqual(classic.processor.inputs - {1, 3, 6, 7, 8, 9, 10, 11, 37, 38},
                         classic.allowed)

    def test_gpio20_is_absent_without_target_reservations(self):
        other = replace(CLASSIC, not_exposed=frozenset(), reserved={})
        self.p['gpios'][0]['gpio'] = 20
        with self.assertRaisesRegex(ValueError, 'GPIO 20 .*invalid Classic GPIO'):
            profiles.gpio_roles(self.record, {other.id: other})

    def test_devkitc_reservations_can_change_without_changing_chip(self):
        classic = CLASSIC
        self.assertEqual({1, 3}, classic.reserved['uart0'])
        self.assertEqual(set(range(6, 12)), classic.reserved['spiFlash'])
        self.assertEqual({37, 38}, classic.not_exposed)
        other = replace(classic, not_exposed=frozenset())
        self.assertEqual(classic.allowed | {37, 38}, other.allowed)
        self.p['gpios'][0]['gpio'] = 37
        self.assertIn(37, profiles.gpio_roles(self.record, {other.id: other}))
        with self.assertRaisesRegex(ValueError, 'outside B9'):
            profiles.gpio_roles(self.record, {classic.id: classic})

    def test_reserved_and_nonexistent_are_distinguished(self):
        for pin in range(256):
            output = pin < 34
            self.p['gpios'][0]['gpio'] = pin
            if pin not in CLASSIC.processor.inputs:
                with self.assertRaisesRegex(ValueError, 'invalid Classic GPIO'):
                    profiles.gpio_roles(self.record)
            elif pin not in CLASSIC.allowed:
                with self.assertRaisesRegex(ValueError, 'outside B9'):
                    profiles.gpio_roles(self.record)
            else:
                self.assertIn(pin, profiles.gpio_roles(self.record))
                self.assertEqual(output, pin in CLASSIC.processor.outputs)

    def test_alternate_pin_range_and_policy_in_both_reports(self):
        classic = CLASSIC
        other = replace(classic, policy='Test', processor=replace(classic.processor,
                        name='Probe', inputs=classic.processor.inputs | {48}))
        self.p['gpios'][0]['gpio'] = 48
        with self.assertRaisesRegex(ValueError, 'invalid Classic GPIO'):
            profiles.gpio_roles(self.record)
        matrix = profiles.gpio_matrix([self.record], {other.id: other})
        self.assertIn('| Chip | Test |', matrix)
        self.assertIn('| 48 | I | I | I |', matrix)
        nc, conflicts = profiles.gpio_nc_report([self.record], {other.id: other})
        self.assertIn('| 48 | ?+P |', nc)
        self.assertFalse(conflicts)

    def test_analog_is_a_set_not_a_threshold(self):
        other = replace(CLASSIC, processor=replace(CLASSIC.processor, analog=frozenset({4})))
        self.p['gpios'][0]['capabilities'] = ['GpioCapability::AnalogInput']
        self.assertEqual(['A'], profiles.gpio_roles(self.record, {other.id: other})[4])
        self.p['gpios'][0]['gpio'] = 32
        with self.assertRaisesRegex(ValueError, 'analog range'):
            profiles.gpio_roles(self.record, {other.id: other})

    def test_pullup_independent_of_output(self):
        other = replace(CLASSIC, processor=replace(CLASSIC.processor, outputs=CLASSIC.processor.outputs - {4}))
        self.p['gpios'][0]['capabilities'] = ['GpioCapability::InternalPullup']
        self.assertEqual(['P'], profiles.gpio_roles(self.record, {other.id: other})[4])
        self.p['gpios'][0]['capabilities'] = ['GpioCapability::DigitalOutput']
        with self.assertRaisesRegex(ValueError, 'input-only'):
            profiles.gpio_roles(self.record, {other.id: other})

    def test_generation_checks_policy_with_and_without_preloaded_records(self):
        other = replace(CLASSIC, policy='Test', not_exposed=frozenset({5}))
        for records in (None, profiles.records()):
            with self.assertRaisesRegex(ValueError, 'GPIO 5 .*outside Test'):
                profiles.generate(records, {other.id: other})

    def test_invalid_capability_declarations(self):
        for names in ([], ['DigitalOutput'], ['GpioCapability::Unknown'],
                      ['GpioCapability::DigitalInput'] * 2, ['GpioCapability::AnalogInput']):
            self.p['gpios'][0]['capabilities'] = names
            with self.assertRaisesRegex(ValueError, 'probe GPIO 4'):
                profiles.gpio_roles(self.record)

    def test_shared_roles_survive_grouping(self):
        self.p['gpios'][0]['gpio'] = 18
        self.assertIn('I, SPI.CLOCK', profiles.gpio_matrix([self.record]))


    def test_missing_socket_data_remains_unknown(self):
        for testing in (None, {}, {'socket': []}):
            self.record['testing'] = testing
            self.assertIsNone(profiles.socket_nc_gpios(self.record))
            matrix, conflicts = profiles.gpio_nc_report([self.record])
            self.assertIn('| 4 | ?+P |', matrix)
            self.assertIn('| 12 | ? |', matrix)
            self.assertFalse(conflicts)

    def test_nc_uses_only_explicit_gpio_names_in_socket_nets(self):
        self.record['testing'] = {'socket': [
            {'number': 23, 'net': 'unconnected-(U3-MTDO{slash}GPIO15{slash}ADC2_CH3-Pad23)'},
            {'number': 25, 'net': 'unconnected-(U2-GPIO0/BOOT-Pad25)'},
            {'number': 18, 'net': 'unconnected-(U3-CMD-Pad18)'},
            {'number': 4, 'net': 'GPIO4'},
            {'number': 2, 'net': 'unconnected-(U3-GPIO2X-Pad2)'},
        ], 'connectors': [{'id': 'GPIO1', 'label': 'GPIO1 · GPIO14'}]}
        self.assertEqual({15: {23}, 0: {25}}, profiles.socket_nc_gpios(self.record))

    def test_nc_detects_gpio_bus_and_slot_conflicts_without_losing_shared_roles(self):
        self.p['gpios'][0]['gpio'] = 18
        self.record['testing'] = {'socket': [
            {'number': n, 'net': f'unconnected-(U3-GPIO{pin}-Pad{n})'}
            for n, pin in enumerate((18, 21, 34, 5, 12), 1)
        ]}
        matrix, conflicts = profiles.gpio_nc_report([self.record])
        self.assertEqual(4, len(conflicts))
        self.assertIn('probe GPIO 18 (socket 1): NC vs I, SPI.CLOCK', conflicts)
        self.assertIn('probe GPIO 21 (socket 2): NC vs I2C0.SDA', conflicts)
        self.assertIn('probe GPIO 34 (socket 3): NC vs A.AUX1', conflicts)
        self.assertIn('probe GPIO 5 (socket 4): NC vs A.CS', conflicts)
        self.assertIn('| 12 | NC |', matrix)
        self.assertIn('| 18 | NC+P |', matrix)

    def test_generation_rejects_nc_before_emitting_assets(self):
        self.record['testing'] = {'socket': [
            {'number': 26, 'net': 'unconnected-(U3-GPIO4-Pad26)'}]}
        with self.assertRaisesRegex(ValueError, 'probe GPIO 4 .*NC vs I'):
            profiles.generate([self.record])

    def test_published_profiles_have_no_nc_conflicts(self):
        _, conflicts = profiles.gpio_nc_report(profiles.records())
        self.assertEqual([], conflicts)

    def test_nc_is_scoped_to_the_individual_revision(self):
        second = dict(self.record, id='other', testing={'socket': [
            {'number': 26, 'net': 'unconnected-(U3-GPIO4-Pad26)'}]})
        matrix, conflicts = profiles.gpio_nc_report([self.record, second])
        self.assertIn('| 4 | ?+P | NC+P |', matrix)
        self.assertEqual(['other GPIO 4 (socket 26): NC vs I'], conflicts)


class ModuleSlotsTest(unittest.TestCase):
    def setUp(self):
        self.record = next(r for r in profiles.records() if r['id'].startswith('mini-0.8-'))
        self.p = self.record['provisioning']
        self.a, self.b = self.p['moduleSlots']

    def caps(self, role):
        return next(g['capabilities'] for g in self.p['gpios'] if g['gpio'] == self.b[role])

    def rejects(self, message):
        with self.assertRaisesRegex(ValueError, message):
            profiles.generate([self.record])

    def test_existing_single_and_dual_profiles_including_dedicated_cs(self):
        for record in profiles.records():
            with self.subTest(profile=record['id']):
                profiles.validate_module_slots(record)

    def test_order_is_irrelevant(self):
        self.caps('aux1').reverse()
        self.p['moduleSlots'].reverse()
        profiles.validate_module_slots(self.record)

    def test_asymmetric_analog(self):
        self.caps('aux1').remove('GpioCapability::AnalogInput')
        self.rejects('aux1 capabilities differ')

    def test_asymmetric_interrupt(self):
        self.caps('aux2').remove('GpioCapability::Interrupt')
        self.rejects('aux2 capabilities differ')

    def test_missing_aux_declaration(self):
        self.p['gpios'] = [g for g in self.p['gpios'] if g['gpio'] != self.b['aux1']]
        self.rejects('aux1 GPIO .* lacks capabilities')

    def test_slot_ids(self):
        for name in ('A', 'C'):
            self.b['slot'] = name
            self.rejects('invalid or duplicate slot')

    def test_slot_addresses(self):
        for address in (self.a['identityAddress'], 0x54, 83.0):
            self.b['identityAddress'] = address
            self.rejects('expected identityAddress 0x53')

    def test_power(self):
        self.b['fiveVolt'] = False
        self.rejects('differ in fiveVolt')
        self.b['fiveVolt'] = 1
        self.rejects('expected boolean fiveVolt')

    def test_shared_pins(self):
        for pin in (self.a['aux2'], self.b['aux2']):
            self.b['cs'] = pin
            self.rejects('shared by')

    def test_cs_profile_output(self):
        self.caps('cs').remove('GpioCapability::DigitalOutput')
        self.rejects('lacks DigitalOutput')

    def test_cs_platform_output(self):
        self.b['cs'] = 34
        self.rejects('input-only')


if __name__ == '__main__':
    unittest.main()
