# EnvNode: see repository LICENSE.
"""Validate physical pinouts before generating build-time GPIO and I2C constants."""
from dataclasses import dataclass
import json
from pathlib import Path
import re

if __package__:
    from .gpio_platforms import PROCESSORS, Processor
else:
    from gpio_platforms import PROCESSORS, Processor

DIRECTORY = Path(__file__).resolve().parents[1] / 'hardware-targets'
HEADER_PATH = 'firmware/lib/EnvNodePlatform/include/HardwareTargets.generated.h'


@dataclass(frozen=True)
class HardwareTarget:
    id: str
    target_id: int
    processor: Processor
    policy: str
    not_exposed: frozenset[int]
    reserved: dict[str, frozenset[int]]
    sda: int
    scl: int
    display_name: str

    @property
    def allowed(self):
        return self.processor.inputs.difference(self.not_exposed, *self.reserved.values())

    @property
    def selector(self):
        return 'ENVNODE_TARGET_' + self.id.upper().replace('-', '_')


def parse_target(data):
    name = data.get('id')
    if not isinstance(name, str) or not re.fullmatch('[a-z0-9]+(-[a-z0-9]+)*', name):
        raise ValueError('Invalid hardware target id')
    if type(data.get('schemaVersion')) is not int or data['schemaVersion'] != 1:
        raise ValueError(f'{name}: invalid target schema')
    target_id = data.get('hardwareTargetId')
    if type(target_id) is not int or not 1 <= target_id < 65535:
        raise ValueError(f'{name}: invalid numeric hardware target')
    processor = data.get('processor')
    chip = PROCESSORS.get(processor) if isinstance(processor, str) else None
    if chip is None:
        raise ValueError(f'{name}: unknown processor')

    def pins(values):
        if (not isinstance(values, list)
                or any(type(p) is not int or not 0 <= p < 64 or p not in chip.inputs for p in values)
                or len(set(values)) != len(values)):
            raise ValueError(f'{name}: invalid or duplicate GPIO')
        return frozenset(values)

    groups = data.get('reserved')
    if not isinstance(groups, dict) or any(not re.fullmatch('[a-z][a-zA-Z0-9]*', key) for key in groups):
        raise ValueError(f'{name}: invalid reservation groups')
    if groups.keys() & {'reserved', 'available', 'notExposed', 'identitySda', 'identityScl'}:
        raise ValueError(f'{name}: reservation group conflicts with a target property')
    reserved = {key: pins(values) for key, values in groups.items()}
    hidden = pins(data.get('notExposed'))
    bus = data.get('identityI2C')
    if not isinstance(bus, dict) or type(bus.get('bus')) is not int or bus['bus'] != 0:
        raise ValueError(f'{name}: expected identity I2C0')
    sda, scl = bus.get('sda'), bus.get('scl')
    pair = pins([sda, scl])
    display_name = data.get('displayName', name)
    if not isinstance(display_name, str) or not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9 ._()-]{0,62}', display_name):
        raise ValueError(f'{name}: invalid target display name')
    target = HardwareTarget(name, target_id, chip, data.get('policy', name), hidden, reserved, sda, scl, display_name)
    if not pair <= (chip.outputs & target.allowed):
        raise ValueError(f'{name}: identity I2C0 needs two permitted output pins')
    return target


def load_targets(directory=DIRECTORY):
    targets = {}
    for path in sorted(directory.glob('*.json')):
        target = parse_target(json.loads(path.read_text()))
        if path.stem != target.id or target.id in targets:
            raise ValueError(f'{path}: duplicate or mismatched hardware target id')
        if any(other.target_id == target.target_id for other in targets.values()):
            raise ValueError(f'{path}: duplicate numeric hardware target')
        targets[target.id] = target
    if not targets:
        raise ValueError('No hardware targets')
    return targets


def target_header(targets):
    def mask(pins):
        return f'UINT64_C(0x{sum(1 << pin for pin in pins):016x})'

    entries = sorted(targets.values(), key=lambda t: t.id)
    selection = ' + '.join(f'defined({t.selector})' for t in entries)
    lines = ['// EnvNode: see repository LICENSE. Generated; do not edit.',
             '#pragma once', '#include "GpioCapabilities.h"', '',
             f'#if ({selection}) != 1', '#error "Select exactly one EnvNode hardware target"']
    for t in entries:
        lines.extend([f'#elif defined({t.selector})', f'#if !defined({t.processor.selector})',
                      '#error "Select GPIO reservations for the matching processor"', '#endif',
                      f'#define ENVNODE_OTA_TARGET_MARKER "HT:{t.target_id:04X}"',
                      'namespace EnvNode {', 'namespace TargetGpio {',
                      f'constexpr uint16_t HardwareTargetId = {t.target_id};'])
        masks = ['NotExposed']
        for key, values in sorted(t.reserved.items()):
            masks.append(key[0].upper() + key[1:])
            lines.append(f'constexpr uint64_t {masks[-1]} = {mask(values)};')
        lines.extend([f'constexpr uint64_t NotExposed = {mask(t.not_exposed)};',
                      f"constexpr uint64_t Reserved = {' | '.join(masks)};",
                      f'constexpr uint8_t IdentitySda = {t.sda};',
                      f'constexpr uint8_t IdentityScl = {t.scl};', '}', '}'])
    # The tester may read a different target from the one it runs on.
    lines.extend(['#endif', '', 'namespace EnvNode {',
                  'inline const char* hardwareTargetName(uint16_t id) {', '    switch (id) {'])
    for t in entries:
        lines.append(f'        case {t.target_id}: return "{t.display_name}";')
    return '\n'.join(lines + ['        default: return nullptr;', '    }', '}', '}', ''])
