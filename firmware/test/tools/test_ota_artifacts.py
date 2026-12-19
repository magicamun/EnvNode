# EnvNode: see repository LICENSE.
"""Exercise target validation without building or publishing firmware."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "scripts"))
from ota_artifacts import EXPORT_TARGETS, artifact_stem, export_binary


class ArtifactTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.binary = self.root / "input.bin"
        self.header = bytearray(312)
        self.header[304:] = b"HT:0001\0"
        self.header[0] = 0xe9
        self.header[288:304] = b"EnvNode:Device1\0"

    def export(self, product="envnode", mcu="esp32"):
        self.binary.write_bytes(self.header)
        return export_binary(self.binary, self.root / "bin", product, "1.2.3", mcu, 1)

    def test_classic_names_and_markers(self):
        self.assertEqual(("envnode", "esp32"), EXPORT_TARGETS["esp32dev"])
        self.assertEqual(("tester", "esp32"), EXPORT_TARGETS["testboard"])
        self.assertEqual("envnode-1.2.3.bin", self.export().name)
        self.header[288:304] = b"EnvNode:Tester1\0"
        self.assertEqual("tester-1.2.3.bin", self.export("tester").name)

    def test_foreign_processor_never_overwrites_classic(self):
        classic = self.export()
        previous = classic.read_bytes()
        for chip in (9, 256, 65535):
            self.header[12:14] = chip.to_bytes(2, "little")
            with self.assertRaisesRegex(ValueError, "processor"):
                self.export()
            self.assertEqual(previous, classic.read_bytes())
        self.header[12:14] = bytes([9, 0])
        self.assertEqual("envnode-esp32s3-1.2.3.bin", self.export(mcu="esp32s3").name)
        self.assertEqual(previous, classic.read_bytes())

    def test_invalid_images_are_not_copied(self):
        with self.assertRaises(ValueError):
            self.export("tester")
        for index in (0, 288, 303, 304, 310, 311):
            self.header[index] ^= 1
            with self.assertRaises(ValueError):
                self.export()
            self.header[index] ^= 1
        self.header.pop()
        with self.assertRaises(ValueError):
            self.export()
        self.assertFalse((self.root / "bin").exists())

    def test_unknown_targets_are_rejected(self):
        for product, mcu in [("other", "esp32"), ("envnode", "unknown")]:
            with self.assertRaises(ValueError):
                artifact_stem(product, "1.2.3", mcu)


if __name__ == "__main__":
    unittest.main()
