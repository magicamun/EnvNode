# EnvNode: see repository LICENSE.
"""Derive direct-net continuity expectations and display positions from a DUT PCB.

Only explicit PCB net-tie groups join distinct net names. New reference diode paths are checked individually; other component paths are not inferred. A contact with no matching
socket net remains explicitly uncovered. KiCad sources are read-only inputs.
"""
import argparse
import gzip
import hashlib
import json
import math
from pathlib import Path
import re
import shutil
import subprocess
import struct
import tempfile

ROOT = Path(__file__).resolve().parents[2]
# One maintained hardware record supplies runtime, provisioning, test data and image.
PROFILE_RECORDS = [json.loads(p.read_text()) for p in sorted((ROOT/'firmware/hardware-profiles').glob('*.json'))]
PROFILES = [r['testGeneration'] for r in PROFILE_RECORDS if r['testing'] is not None]
# v1 testers have fixed measurement policies for these exact revisions only.
V1_IDS = (
    'weather-0.2-pcb0.2.1', 'mini-0.8-pcb0.8.1', 'weather-0.3-pcb0.3.0',
    'mini-0.9-pcb0.9.0', 'mini-0.10-pcb0.10.0', 'weather-0.4-pcb0.4',
)
V1_CATALOG_SHA256 = '5fca282cb4ed1ffc7e76dadb54b42de3219713005eb7add6ab424482f3c89bb9'
PROFILES.sort(key=lambda p: V1_IDS.index(p['id']) if p['id'] in V1_IDS else len(V1_IDS))

def cbor(value):
    def head(major,n):
        if n < 24: return bytes([(major<<5)|n])
        for tag,fmt,limit in [(24,'>B',256),(25,'>H',65536),(26,'>I',2**32),(27,'>Q',2**64)]:
            if n < limit: return bytes([(major<<5)|tag])+struct.pack(fmt,n)
        raise ValueError('CBOR integer too large')
    if isinstance(value,int): return head(0,value)
    if isinstance(value,float): return b'\xfb'+struct.pack('>d',value)
    if isinstance(value,str):
        data=value.encode(); return head(3,len(data))+data
    if isinstance(value,list): return head(4,len(value))+b''.join(cbor(x) for x in value)
    raise ValueError(type(value))

def measurement_plan(d):
    config = json.loads((ROOT/'firmware/testboard/measurement-policies.json').read_text())
    policy, = [p for p in config['policies'] for key in p['profiles'] if key == d['id']]
    rules = [[r['from'], r['to'], r['reverseSource']] for r in policy['rules']]
    alias = policy['sourceAlias']
    if config['schema'] != 2 or not 1 <= len(rules) <= 3:
        raise ValueError(d['id'])
    if alias and not any(set(t['nets']) == {alias, rules[0][0]} for t in d['netTies']):
        raise ValueError('Unverified net tie')
    if not re.fullmatch(r'[a-z0-9-]{1,95}', policy['id']):
        raise ValueError('Invalid policy identifier')
    contacts = [pin for c in d['connectors'] for pin in c['pins']]
    def positive(source, target, excluded):
        required = {p['number'] for p in d['socket'] if p['net'] == target}
        forbidden = {p['number'] for p in d['socket'] if p['net'] == excluded}
        masks = [set(pin['expected']) for pin in contacts if pin['net'] == source]
        if not required or not masks or any(not required <= m or forbidden & m for m in masks):
            raise ValueError(f"{d['id']}: invalid positive path {source} -> {target}")
    paths = set()
    for source, target, reverse in rules:
        positive(source, source, target)
        positive(reverse, target, source)
        if alias:
            if source != rules[0][0]:
                raise ValueError('Ambiguous source alias')
            positive(alias, source, target)
        for path in [(source, target), (reverse, source)]:
            if path in paths:
                raise ValueError(f'Duplicate measurement path {path}')
            paths.add(path)
    return [1, d['id'], d['identityRevision'], d['pcbRevision'], policy['id'], alias, rules]

def wire_profile(d,image,plan=None):
    return cbor([2 if plan else 1,d['id'],d['name'],d['identityRevision'],d['pcbRevision'],d['sha256'],d['source'],
        [float(n) for n in d['bounds']],
        [[p['number'],p['net'],float(p['x']),float(p['y'])] for p in d['socket']],
        [[c['id'],c['label'],['gpio','i2c','module','reset'].index(c['pigtail']),
          [[p['number'],p['net'],float(p['x']),float(p['y']),sum(1<<(n-1) for n in p['expected'])] for p in c['pins']]]
         for c in d['connectors']],image,
        [[p['input'],p['reference'],p['pin'],p['diode'],p['anode'],p['cathode']] for p in d.get('referencePaths',[])],
        d.get('sourceCommit','')] + ([plan] if plan else []))

def children(node, key):
    return [x for x in node if isinstance(x, list) and x and x[0] == key]

def child(node, key):
    return next(iter(children(node, key)), [])

def parse(text):
    tokens = re.findall(r'"(?:\\.|[^"\\])*"|\(|\)|[^\s()]+', text)
    def node(i):
        assert tokens[i] == '('
        result, i = [], i + 1
        while tokens[i] != ')':
            if tokens[i] == '(':
                value, i = node(i)
                result.append(value)
            else:
                t = tokens[i]
                result.append(json.loads(t) if t.startswith('"') else t)
                i += 1
        return result, i + 1
    result, end = node(0)
    assert end == len(tokens)
    return result

def without_component_values(text):
    """Remove value fields only in the temporary rendering copy, never the PCB source."""
    pattern = r'\((?:property\s+"Value"|fp_text\s+value)(?=\s)'
    for match in reversed(list(re.finditer(pattern, text))):
        depth, quoted, escaped = 0, False, False
        for end in range(match.start(), len(text)):
            c = text[end]
            if quoted:
                if escaped: escaped = False
                elif c == '\\': escaped = True
                elif c == '"': quoted = False
            elif c == '"': quoted = True
            elif c == '(': depth += 1
            elif c == ')':
                depth -= 1
                if depth == 0:
                    text = text[:match.start()] + text[end + 1:]
                    break
        else:
            raise ValueError('Unterminated component value field')
    return text

def pads(footprint):
    at = child(footprint, 'at')
    x, y = map(float, at[1:3])
    angle = math.radians(float(at[3]) if len(at) > 3 else 0)
    result = []
    for pad in children(footprint, 'pad'):
        if not pad[1].isdigit():
            continue
        px, py = map(float, child(pad, 'at')[1:3])
        net = child(pad, 'net')
        result.append(dict(number=int(pad[1]), net=net[-1] if net else '',
            x=round(x + px * math.cos(angle) + py * math.sin(angle), 5),
            y=round(y - px * math.sin(angle) + py * math.cos(angle), 5)))
    return sorted(result, key=lambda p: p['number'])

def extract_profile_from_pcb(profile):
    source = Path(profile['source'])
    symbol = profile['symbol']
    data = subprocess.check_output(['git','show',profile['commit']+':'+str(source)], cwd=ROOT) if profile.get('commit') else (ROOT / source).read_bytes()
    board = parse(data.decode())
    revision = child(child(board, 'title_block'), 'rev')
    assert revision == ['rev', profile['pcb']], 'PCB revision changed: create a new profile'
    footprints = {next(x[2] for x in children(f, 'property') if x[1] == 'Reference'): f
                  for f in children(board, 'footprint')}
    socket = pads(footprints['U3'])
    assert [p['number'] for p in socket] == list(range(1, 39))
    refs = profile['refs']
    # Only groups explicitly declared as copper net ties may merge net names.
    parents, net_ties = {}, []
    def canonical(net):
        parents.setdefault(net, net)
        if parents[net] != net:
            parents[net] = canonical(parents[net])
        return parents[net]
    for reference, footprint in footprints.items():
        groups = child(footprint, 'net_tie_pad_groups')
        if not groups:
            continue
        pad_nets = {str(p['number']): p['net'] for p in pads(footprint)}
        for group in groups[1:]:
            nets = [pad_nets[number.strip()] for number in group.split(',')]
            assert all(nets)
            for net in nets[1:]:
                parents[canonical(net)] = canonical(nets[0])
            net_ties.append(dict(reference=reference, nets=nets))
    reference_paths = []
    if profile.get('references'):
        reference = {p['number']:p for p in pads(footprints['TP1'])}
        for number, pin, diode, rail, label in [(39,2,'D2','+3V3_SYS','MB_3V3_SYS'),(40,1,'D1','GND','MB_GND')]:
            diode_pads = {p['number']:p for p in pads(footprints[diode])}
            assert diode_pads[2]['net'] == rail
            assert diode_pads[1]['net'] == reference[pin]['net']
            socket.append(dict(**{**reference[pin], 'number':number, 'label':label}))
            reference_paths.append(dict(input=number, reference='TP1', pin=pin,
                diode=diode, anode=rail, cathode=reference[pin]['net'], direction='output-to-input'))
    connectors = []
    for ref in refs:
        pins = pads(footprints[ref])
        kind = 'reset' if ref in profile.get('reset',[]) else 'module' if ref in profile['modules'] else 'i2c' if ref.startswith('I2C') or ref in profile['i2c'] else 'gpio'
        assert len(pins) == (14 if kind == 'module' else 2 if kind == 'reset' else 4)
        for pin in pins:
            pin['expected'] = [s['number'] for s in socket if pin['net'] and canonical(s['net']) == canonical(pin['net'])]
            for path in reference_paths:
                if canonical(pin['net']) == canonical(path['anode']): pin['expected'].append(path['input'])
            pin['expected'] = sorted(set(pin['expected']))
            pin['covered'] = bool(pin['expected'])
        connectors.append(dict(id=ref, label=profile['labels'].get(ref, ref), pigtail=kind, pins=pins))
    points = []
    for item in board:
        if isinstance(item, list) and child(item, 'layer') == ['layer', 'Edge.Cuts']:
            for key in ('start', 'mid', 'end'):
                if child(item, key):
                    points.append(tuple(map(float, child(item, key)[1:3])))
    assert points
    x, y = min(p[0] for p in points) - 1, min(p[1] for p in points) - 1
    width, height = max(p[0] for p in points) + 1 - x, max(p[1] for p in points) + 1 - y
    bounds = [round(v, 5) for v in (x, y, width, height)]
    definition = dict(schema=1, id=profile['id'], name=profile['name'],
        identityRevision=profile['identity'], pcbRevision=profile['pcb'], source=str(source), netTies=net_ties,
        sha256=hashlib.sha256(data).hexdigest(), bounds=bounds,
        socket=socket, connectors=connectors)
    if reference_paths:
        definition['referencePaths'] = reference_paths
        if profile.get('commit'):
            definition['sourceCommit'] = subprocess.check_output(['git','rev-parse',profile['commit']], cwd=ROOT, text=True).strip()
    cli = shutil.which('kicad-cli') or '/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli'
    with tempfile.TemporaryDirectory() as directory:
        output = Path(directory) / 'board.svg'
        rendering_pcb = Path(directory) / 'render.kicad_pcb'
        rendering_pcb.write_text(without_component_values(data.decode()))
        subprocess.run([cli, 'pcb', 'export', 'svg', '--layers', 'F.Silkscreen,F.Fab,Edge.Cuts',
            '--mode-single', '--page-size-mode', '1', '--exclude-drawing-sheet',
            '--output', str(output), str(rendering_pcb)], check=True, capture_output=True)
        svg = output.read_text()
    svg = re.sub(r'<title>.*?</title>', f'<title>{profile["name"]} PCB {profile["pcb"]}; KiCad top view</title>', svg, flags=re.S)
    svg = re.sub(r'width="[^"]*" height="[^"]*" viewBox="[^"]*"',
        f'width="{width}mm" height="{height}mm" viewBox="{x} {y} {width} {height}"', svg, count=1)
    return emit_test_profile(profile, definition, svg)

def generate_profile(profile):
    record = next(r for r in PROFILE_RECORDS if r['id'] == profile['id'])
    svg = (ROOT/'firmware/hardware-profiles/images'/(record['id']+'.svg')).read_text()
    return emit_test_profile(profile, record['testing'], svg)

def emit_test_profile(profile, definition, svg):
    symbol = profile['symbol']
    socket, connectors = definition['socket'], definition['connectors']
    zipped = gzip.compress(svg.encode(), mtime=0)
    header = '// EnvNode: see repository LICENSE. Generated; do not edit.\n'
    plan = measurement_plan(definition)
    rows = ', '.join('{' + ', '.join(map(json.dumps, rule)) + '}' for rule in plan[-1])
    local = f'static const DirectedRule {symbol}Rules[] = {{{rows}}};\n'
    local += f'static const MeasurementPolicy {symbol}Policy = {{"{plan[4]}", {symbol}Rules, {len(plan[-1])}, "{plan[5]}", "{plan[1]}"}};\n'
    model = header + local
    model += f'static const SocketContact {symbol}Socket[] = {{\n'
    for p in socket:
        model += '    {%d, %s, %sf, %sf},\n' % (p['number'], json.dumps(p['net']), float(p['x']), float(p['y']))
    model += '};\n'
    for i, connector in enumerate(connectors):
        model += f'static const Contact {symbol}Contacts{i}[] = {{\n'
        for p in connector['pins']:
            mask = sum(1 << (n - 1) for n in p['expected'])
            model += '    {%d, %s, %sf, %sf, %dULL},\n' % (p['number'], json.dumps(p['net']), float(p['x']), float(p['y']), mask)
        model += '};\n'
    model += f'static const Connector {symbol}Connectors[] = {{\n'
    for i, c in enumerate(connectors):
        kind = dict(gpio='Gpio', i2c='I2c', module='Module', reset='Reset')[c['pigtail']]
        model += f'    {{"{c["id"]}", Pigtail::{kind}, {len(c["pins"])}, {symbol}Contacts{i}}},\n'
    model += f'}};\nstatic const BoardDefinition {symbol}Board{{'
    model += ', '.join(json.dumps(definition[k]) for k in ('id', 'name', 'identityRevision', 'pcbRevision'))
    model += f', {symbol}Socket, {symbol}Connectors, sizeof({symbol}Connectors) / sizeof({symbol}Connectors[0]), {len(socket)}, &{symbol}Policy}};\n'
    payload = gzip.compress(json.dumps(definition, separators=(',', ':')).encode(), mtime=0)
    assets = f'static const uint8_t {symbol}DefinitionJson[] PROGMEM = {{\n'
    assets += '\n'.join(','.join(str(n) for n in payload[i:i+32]) + ',' for i in range(0, len(payload), 32))
    assets += '\n};\n'
    assets += f'static const uint8_t {symbol}SvgGzip[] PROGMEM = {{\n'
    assets += '\n'.join(','.join(str(n) for n in zipped[i:i+32]) + ',' for i in range(0, len(zipped), 32))
    assets += '\n};\n'
    return definition, model, assets, svg

def latest_profiles():
    # Family IDs survive product renames. Compare revision components numerically.
    families = {}
    for record in PROFILE_RECORDS:
        if record['testing'] is None:
            continue
        family = record['boardProfileId']
        revision = tuple(tuple(map(int, record['testing'][key].split('.')))
                         for key in ('identityRevision', 'pcbRevision'))
        entries = families.setdefault(family, {})
        if revision in entries:
            raise ValueError(f'Ambiguous board revision {family} {revision}')
        entries[revision] = record['testGeneration']
    return [entries[max(entries)] for _, entries in sorted(families.items())]

def generate():
    outputs = {}
    header = '// EnvNode: see repository LICENSE. Generated; do not edit.\n'
    assets = header + '#pragma once\n#include <Arduino.h>\nnamespace EnvNode { namespace Testing {\n'
    local = latest_profiles()
    includes = ''.join(f'#include "{p["symbol"]}Definition.inc"\n' for p in local)
    boards = ', '.join(f'&{p["symbol"]}Board' for p in local)
    outputs['firmware/src/testboard/testing/LocalBoards.inc'] = (
        header + includes + 'static const BoardDefinition* const boards[] = {' + boards + '};\n')
    catalogs = {1: [], 2: []}
    if not 1 <= len(PROFILES) <= 8:
        raise ValueError('Remote catalog capacity exceeded')
    for profile in PROFILES:
        definition, model, fragment, svg = generate_profile(profile)
        if not profile.get('references'): model = model.replace(', 38, &', ', SocketPins, &')
        outputs[f'firmware/testboard/boards/{profile["id"]}.json'] = json.dumps(definition, indent=2) + '\n'
        plan = measurement_plan(definition)
        symbol = profile["symbol"]
        outputs[f'firmware/src/testboard/testing/{symbol}Definition.inc'] = model
        if profile in local:
            assets += fragment
        published_svg = svg.replace('</svg>', '<!-- EnvNode: see LICENSE.txt in this directory (LicenseRef-EnvNode-Use-and-Redistribution-1.0). --></svg>')
        published_svg = '\n'.join(line.rstrip() for line in published_svg.splitlines())+'\n'
        image = hashlib.sha256(published_svg.encode()).hexdigest()+'.svg'
        identity = [definition[k] for k in ('id', 'name', 'identityRevision', 'pcbRevision')]
        versions = (1, 2) if definition['id'] in V1_IDS else (2,)
        for version in versions:
            binary = wire_profile(definition, image, plan if version == 2 else None)
            digest = hashlib.sha256(binary).hexdigest()
            filename = definition['id']+'.'+digest+'.cbor'
            prefix = f'docs/site/assets/testboard/v{version}/'
            outputs[prefix+image] = published_svg
            outputs[prefix+filename] = binary
            catalogs[version].append(identity + [filename, len(binary), digest])
    # Each entry pins the profile digest, which in turn pins the SVG filename.
    for version, entries in catalogs.items():
        data = cbor([version, entries])
        if version == 1 and hashlib.sha256(data).hexdigest() != V1_CATALOG_SHA256:
            raise ValueError('Frozen tester v1 catalog changed; keep the six historical profiles intact')
        prefix = f'docs/site/assets/testboard/v{version}/'
        outputs[prefix+'catalog.cbor'] = data
        outputs[prefix+'LICENSE.txt'] = (ROOT/'LICENSE').read_text()
    assets += 'struct BoardAsset { const char* id; const uint8_t* json; size_t jsonSize; const uint8_t* svg; size_t svgSize; };\nstatic const BoardAsset BoardAssets[] = {\n'
    for profile in local:
        symbol = profile['symbol']
        assets += f'    {{"{profile["id"]}", {symbol}DefinitionJson, sizeof({symbol}DefinitionJson), {symbol}SvgGzip, sizeof({symbol}SvgGzip)}},\n'
    assets += '};\n} }\n'
    outputs['firmware/src/testboard/testing/BoardAssets.h'] = assets
    return outputs

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    for name, content in generate().items():
        path = ROOT / name
        if args.check:
            if not path.exists() or (path.read_bytes() if isinstance(content,bytes) else path.read_text()) != content:
                raise SystemExit('Profile assets are out of date: ' + name)
        else:
            path.parent.mkdir(parents=True,exist_ok=True)
            if isinstance(content,bytes): path.write_bytes(content)
            else: path.write_text(content)
        print(('Checked ' if args.check else 'Generated ') + name)
