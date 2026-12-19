# EnvNode: see repository LICENSE.
"""GPIO capabilities and port-map policy for hardware profile generation."""
from dataclasses import dataclass


@dataclass(frozen=True)
class TargetReservations:
    uart0: frozenset[int]
    spi_flash: frozenset[int]
    not_exposed: frozenset[int]


CLASSIC_DEVKITC = TargetReservations(
    uart0=frozenset({1, 3}),
    spi_flash=frozenset(range(6, 12)),
    not_exposed=frozenset({37, 38}),
)


@dataclass(frozen=True)
class GpioPlatform:
    name: str
    inputs: frozenset[int]
    outputs: frozenset[int]
    pullups: frozenset[int]
    analog: frozenset[int]
    policy: str
    target: TargetReservations

    @property
    def allowed(self):
        return self.inputs - self.target.uart0 - self.target.spi_flash - self.target.not_exposed


# Classic has no physical GPIO20 despite the SDK mask. The B9 port-map
# permissions remain independent of the profiles known to the generator.
_inputs = frozenset(range(40)) - {20, 24, 28, 29, 30, 31}
_outputs = _inputs & set(range(34))
CLASSIC = GpioPlatform(
    name='Classic',
    inputs=_inputs,
    outputs=_outputs,
    pullups=_outputs,
    analog=frozenset(range(32, 40)),  # B9 port-map analog range
    policy='B9',
    target=CLASSIC_DEVKITC,
)
