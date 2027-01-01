# EnvNode: see repository LICENSE.
"""Check legacy and current tester catalogs without writing published assets."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'scripts'))
import generate_testboard_profile as generator


class TesterCatalogTest(unittest.TestCase):
    def test_v1_is_frozen_and_v2_includes_every_testable_revision(self):
        outputs = generator.generate()
        legacy = {'weather-0.2-pcb0.2.1', 'weather-0.3-pcb0.3.0', 'weather-0.4-pcb0.4',
                  'mini-0.8-pcb0.8.1', 'mini-0.9-pcb0.9.0', 'mini-0.10-pcb0.10.0'}
        current = {r['id'] for r in generator.PROFILE_RECORDS if r['testing'] is not None}
        for version, expected in ((1, legacy), (2, current)):
            prefix = f'docs/site/assets/testboard/v{version}/'
            files = {k[len(prefix):] for k in outputs if k.startswith(prefix)}
            profiles = {f.rsplit('.', 2)[0] for f in files if f.endswith('.cbor') and f != 'catalog.cbor'}
            self.assertEqual(expected, profiles)
            self.assertEqual(len(expected), sum(f.endswith('.svg') for f in files))
            self.assertEqual((generator.ROOT / prefix / 'catalog.cbor').read_bytes(),
                             outputs[prefix + 'catalog.cbor'])

    def test_missing_legacy_revision_fails_before_publication(self):
        with patch.object(generator, 'PROFILES', generator.PROFILES[1:]):
            with self.assertRaisesRegex(ValueError, 'Frozen tester v1'):
                generator.generate()
