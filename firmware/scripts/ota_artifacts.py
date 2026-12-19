# EnvNode: see repository LICENSE.
"""OTA export contract. New build environments must opt in explicitly."""
from pathlib import Path
import shutil

EXPORT_TARGETS = {
    "esp32dev": ("envnode", "esp32"),
    "testboard": ("tester", "esp32"),
}
MARKERS = {"envnode": b"EnvNode:Device1\0", "tester": b"EnvNode:Tester1\0"}
CHIP_IDS = {"esp32": 0, "esp32s3": 9}
MARKER_OFFSET = 24 + 8 + 256
HEADER_BYTES = MARKER_OFFSET + 24


def artifact_stem(product, version, mcu):
    if product not in MARKERS or mcu not in CHIP_IDS:
        raise ValueError("Unknown OTA target")
    # Keep existing Classic download paths stable.
    suffix = "" if mcu == "esp32" else "-" + mcu
    return f"{product}{suffix}-{version}"


def export_binary(binary, directory, product, version, mcu, target_id):
    destination = Path(directory) / (artifact_stem(product, version, mcu) + ".bin")
    with Path(binary).open("rb") as stream:
        header = stream.read(HEADER_BYTES)
    if len(header) != HEADER_BYTES or header[0] != 0xe9:
        raise ValueError("Invalid or incomplete ESP image header")
    if int.from_bytes(header[12:14], "little") != CHIP_IDS[mcu]:
        raise ValueError(f"Wrong OTA processor for {mcu}")
    if header[MARKER_OFFSET:MARKER_OFFSET + 16] != MARKERS[product]:
        raise ValueError(f"Missing, misplaced or incorrect OTA identifier for {product}")
    if not 1 <= target_id < 65535 or header[-8:] != f"HT:{target_id:04X}\0".encode("ascii"):
        raise ValueError("Missing or incompatible OTA hardware target")
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(binary, destination)
    return destination
