# EnvNode: see repository LICENSE.
"""GPIO capabilities and port-map policy for hardware profile generation."""
from dataclasses import dataclass


@dataclass(frozen=True)
class GpioPlatform:
    name: str
    inputs: frozenset[int]
    outputs: frozenset[int]
    pullups: frozenset[int]
    analog: frozenset[int]
    policy: str
    allowed: frozenset[int]


# Frozen Classic comparison baseline (B9, 605d736). Never infer runtime
# permissions from the union of profiles known to the generator.
_inputs = frozenset(range(40)) - {24, 28, 29, 30, 31}
_outputs = _inputs & set(range(34))
CLASSIC = GpioPlatform(
    name='Classic',
    inputs=_inputs,
    outputs=_outputs,
    pullups=_outputs,
    analog=frozenset(range(32, 40)),  # B9 port-map analog range
    policy='B9',
    allowed=frozenset({0, 2, 4, 5, *range(12, 20), 21, 22, 23, 25, 26, 27,
                       32, 33, 34, 35, 36, 39}),
)
