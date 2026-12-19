# EnvNode: see repository LICENSE.
"""GPIO capabilities and port-map policy for hardware profile generation."""
from dataclasses import dataclass


@dataclass(frozen=True)
class Processor:
    name: str
    selector: str
    analog: frozenset[int]
    inputs: frozenset[int]
    outputs: frozenset[int]
    pullups: frozenset[int]
    # Ordered GPIOs per ADC unit, indexed by physical channel number.
    adc: tuple[tuple[int, ...], ...]

    def adc_channel(self, pin):
        for unit, pins in enumerate(self.adc, start=1):
            if pin in pins:
                return unit, pins.index(pin)
        return None


# Classic has no physical GPIO20 despite the SDK mask. The B9 port-map
# permissions remain independent of the profiles known to the generator.
_inputs = frozenset(range(40)) - {20, 24, 28, 29, 30, 31}
_outputs = _inputs & set(range(34))
CLASSIC = Processor(
    selector="ENVNODE_PROCESSOR_CLASSIC",
    name='Classic',
    inputs=_inputs,
    outputs=_outputs,
    pullups=_outputs,
    adc=((36, 37, 38, 39, 32, 33, 34, 35), (4, 0, 2, 15, 13, 12, 14, 27, 25, 26)),
    analog=frozenset(range(32, 40)),  # B9 port-map analog range
)

# Processor data only. No S3 board or port-map permissions are selected.
_s3_io = frozenset(range(49)) - {22, 23, 24, 25}
S3 = Processor(
    selector="ENVNODE_PROCESSOR_S3",
    analog=frozenset(range(1, 11)),
    name='ESP32-S3',
    inputs=_s3_io,
    outputs=_s3_io,
    pullups=_s3_io,
    adc=(tuple(range(1, 11)), tuple(range(11, 21))),
)

PROCESSORS = {"esp32": CLASSIC, "esp32s3": S3}
