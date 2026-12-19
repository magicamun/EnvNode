# EnvNode: see repository LICENSE.
"""Generate runtime/identity tables and downloadable records from hardware-profiles."""
import argparse
import re
import sys
import hashlib
import json
import importlib.util
from pathlib import Path

if __package__:
    from .hardware_targets import HEADER_PATH, load_targets, target_header
else:
    from hardware_targets import HEADER_PATH, load_targets, target_header

ROOT = Path(__file__).resolve().parents[2]
HEADER = '// EnvNode: see repository LICENSE. Generated; do not edit.\n'
ORDER = [('EnvNodeMainboard','0.3'),('EnvNodeWeather','0.2'),('EnvNodeMini','0.8'),('EnvNodeWeather','0.3'),('EnvNodeMini','0.9'),('EnvNodeMini','0.10'),('EnvNodeWeather','0.4')]

TARGETS = load_targets()


def resolve_target(record, targets):
    key = record.get('hardwareTarget')
    if not isinstance(key, str) or key not in targets:
        raise ValueError(f"{record['id']}: unknown hardware target {key!r}")
    return targets[key]


def target_groups(profiles, targets):
    groups = {}
    for record in profiles:
        key = resolve_target(record, targets).id
        groups.setdefault(key, []).append(record)
    return groups


def gpio_roles(record, targets=TARGETS):
    """Check pin directions like boardPortMapRuntimeSupported, retaining shared roles."""
    target = resolve_target(record, targets)
    platform = target.processor
    roles = {}

    def add(pin, role, output):
        context = f"{record['id']} GPIO {pin} ({role})"
        if type(pin) is not int or pin not in platform.inputs:
            raise ValueError(f"{context}: invalid {platform.name} GPIO")
        if output and pin not in platform.outputs:
            raise ValueError(f"{context}: {platform.name} GPIO is input-only")
        if pin not in target.allowed:
            raise ValueError(f"{context}: outside {target.policy} port-map permissions")
        roles.setdefault(pin, []).append(role)

    p = record['provisioning']
    codes = {'DigitalInput': 'I', 'DigitalOutput': 'O', 'AnalogInput': 'A',
             'Interrupt': 'T', 'InternalPullup': 'P', 'SctInput': 'S'}
    for gpio in p['gpios']:
        names = gpio['capabilities']
        caps = {name.removeprefix('GpioCapability::') for name in names
                if isinstance(name, str) and name.startswith('GpioCapability::')}
        if not caps or len(caps) != len(names) or not caps.issubset(codes):
            raise ValueError(f"{record['id']} GPIO {gpio['gpio']}: invalid capabilities")
        if 'AnalogInput' in caps and type(gpio['gpio']) is int and gpio['gpio'] not in platform.analog:
            raise ValueError(f"{record['id']} GPIO {gpio['gpio']}: outside {target.policy} analog range")
        if 'SctInput' in caps and ('AnalogInput' not in caps or gpio['gpio'] not in platform.adc[0]):
            raise ValueError(f"{record['id']} GPIO {gpio['gpio']}: SCT requires ADC1 analog input")
        label = ''.join(code for cap, code in codes.items() if cap in caps)
        pin = gpio['gpio']
        add(pin, label, 'DigitalOutput' in caps)
        if 'InternalPullup' in caps and pin not in platform.pullups:
            raise ValueError(f"{record['id']} GPIO {pin} ({label}): no internal pull-up")
    buses = [b['bus'] for b in p['i2cBuses']]
    if any(bus not in ('I2C0', 'I2C1') for bus in buses) or buses.count('I2C1') > 1:
        raise ValueError(f"{record['id']}: invalid or duplicate I2C bus")
    for bus in p['i2cBuses']:
        for key in ('sda', 'scl'):
            add(bus[key], f"{bus['bus']}.{key.upper()}", True)
    identity = [(b['sda'], b['scl']) for b in p['i2cBuses'] if b['bus'] == 'I2C0']
    if (p.get('identityBus') != 'I2C0' or type(p.get('identityAddress')) is not int
            or p['identityAddress'] != 0x50 or identity != [(target.sda, target.scl)]):
        raise ValueError(f"{record['id']}: identity I2C0 does not match {target.id} at 0x50")
    for slot in p['moduleSlots']:
        for key in ('aux1', 'aux2', 'cs'):
            add(slot[key], f"{slot['slot']}.{key.upper()}", key == 'cs')
    for key in ('clock', 'miso', 'mosi'):
        add(p['spiBus'][key], 'SPI.' + key.upper(), key != 'miso')
    return roles


def gpio_matrix(profiles, targets=TARGETS):
    groups = target_groups(profiles, targets)
    return '\n\n'.join((f'## {key}\n\n' if len(groups) > 1 else '') +
                        _gpio_matrix(records, targets, targets[key]) for key, records in groups.items())


def _gpio_matrix(profiles, targets, target):
    platform = target.processor
    columns, groups = [], []
    for record in profiles:
        roles = gpio_roles(record, targets)
        if roles not in columns:
            columns.append(roles)
            groups.append([])
        groups[columns.index(roles)].append(record['id'])
    used = set().union(*columns)
    labels = [f"G{i+1}" for i in range(len(groups))]
    lines = [f'| GPIO | Chip | {target.policy} | ' + ' | '.join(labels) + ' |',
             '| ---: | --- | --- |' + ' --- |' * len(columns)]
    for pin in sorted(platform.inputs):
        chip = 'IO' if pin in platform.outputs else 'I'
        cells = [', '.join(c.get(pin, [])) or '–' for c in columns]
        lines.append(f"| {pin} | {chip} | {chip if pin in target.allowed else '–'} | " +
                     ' | '.join(cells) + ' |')
    lines.append('')
    for label, ids in zip(labels, groups):
        lines.append(f"- **{label}** " + ', '.join(f"`{name}`" for name in ids))
    unused = ', '.join(map(str, sorted(target.allowed - used))) or 'keine'
    lines.extend(['', f"Belegt sind {len(used)} von {len(target.allowed)} GPIOs. "
                  f"Unbelegt bleiben {unused}."])
    return '\n'.join(lines)


def socket_nc_gpios(record):
    """Return explicit GPIO -> socket contacts, or None without socket data."""
    socket = (record.get('testing') or {}).get('socket')
    if not socket:
        return None
    pins = {}
    for contact in socket:
        net = contact.get('net', '')
        if not net.startswith('unconnected-('):
            continue
        # KiCad escapes slashes between pin functions. Never infer a GPIO
        # from a pad number, connector label or an alias such as CMD.
        for value in re.findall(r'\bGPIO([0-9]+)\b', net.replace('{slash}', '/')):
            pins.setdefault(int(value), set()).add(contact['number'])
    return pins


def gpio_nc_report(profiles, targets=TARGETS):
    groups = target_groups(profiles, targets)
    matrices, conflicts = [], []
    for key, records in groups.items():
        matrix, errors = _gpio_nc_report(records, targets, targets[key].processor)
        matrices.append((f'## {key}\n\n' if len(groups) > 1 else '') + matrix)
        conflicts.extend(errors)
    return '\n\n'.join(matrices), conflicts


def _gpio_nc_report(profiles, targets, platform):
    columns, conflicts = [], []
    pins = set(platform.inputs)
    for record in profiles:
        nc = socket_nc_gpios(record)
        roles = gpio_roles(record, targets)
        columns.append((nc, roles))
        if nc is None:
            continue
        pins.update(nc)
        for pin in sorted(nc.keys() & roles.keys()):
            contacts = ', '.join(map(str, sorted(nc[pin])))
            conflicts.append(f"{record['id']} GPIO {pin} (socket {contacts}): "
                             f"NC vs {', '.join(roles[pin])}")

    labels = [f"P{i+1}" for i in range(len(columns))]
    lines = ['| GPIO | ' + ' | '.join(labels) + ' |',
             '| ---: |' + ' :---: |' * len(columns)]
    for pin in sorted(pins):
        cells = []
        for nc, roles in columns:
            status = 'NC' if nc is not None and pin in nc else '?'
            if pin in roles:
                status += '+P'
            cells.append(status)
        lines.append(f"| {pin} | " + ' | '.join(cells) + ' |')
    lines.append('')
    for label, record, (nc, _) in zip(labels, profiles, columns):
        count = 'keine Sockeldaten' if nc is None else f'{len(nc)} NC-GPIOs'
        lines.append(f"- **{label}** `{record['id']}` ({count})")
    lines.extend(['', 'NC = ausdrücklich unbeschaltet, ? = kein eindeutiger NC-Nachweis, '
                  '+P = im Profil belegt. **NC+P** kennzeichnet einen Widerspruch.'])
    return '\n'.join(lines), conflicts


def records(targets=TARGETS):
    values = [json.loads(p.read_text()) for p in sorted((ROOT/'firmware/hardware-profiles').glob('*.json'))]
    values.sort(key=lambda r: ORDER.index((r['boardProfile'],r['identityRevision'])) if (r['boardProfile'],r['identityRevision']) in ORDER else len(ORDER))
    ids, identities = set(), set()
    for r in values:
        identity = (r['boardProfileId'],r['identityRevision'])
        if type(r['boardProfileId']) is not int or not 0<=r['boardProfileId']<=254: raise ValueError('Invalid board family ID')
        if r['schemaVersion'] != 1 or r['id'] in ids or identity in identities:
            raise ValueError('Invalid/duplicate hardware profile')
        ids.add(r['id']); identities.add(identity)
        version = r['minimumRuntimeFirmwareVersion'].split('.')
        if len(version)!=3 or any(not x.isdigit() or int(x)>65535 for x in version):
            raise ValueError('Invalid runtime version')
        p = r['provisioning']
        gpio_roles(r, targets)
        gpios = [g['gpio'] for g in p['gpios']]
        if len(gpios)!=len(set(gpios)): raise ValueError('Duplicate GPIO in '+r['id'])
        test = r['testing']
        if test is not None:
            if test['id']!=r['id'] or test['name']!=r['name'] or test['identityRevision']!=r['identityRevision']:
                raise ValueError('Test and provisioning identities differ')
        image = r['image']
        if image:
            origin = 'https://docs.envnode.de/assets/'
            if not image.startswith(origin): raise ValueError('Invalid image origin')
            relative = Path(image[len(origin):])
            if '..' in relative.parts or relative.is_absolute(): raise ValueError('Invalid image path')
            if not (ROOT/'docs/site/assets'/relative).is_file(): raise ValueError('Missing documentation image')
    return values

def port_map_bytes(r, targets=TARGETS):
    spec = importlib.util.spec_from_file_location('test_cbor', ROOT/'firmware/scripts/generate_testboard_profile.py')
    helper = importlib.util.module_from_spec(spec); spec.loader.exec_module(helper)
    # The legacy test encoder distinguishes bools as integers; encode these explicitly.
    def cbor(v):
        if isinstance(v,bool): return b'\xf5' if v else b'\xf4'
        if isinstance(v,list):
            n=len(v)
            head=bytes([0x80+n]) if n<24 else bytes([0x98,n])
            return head+b''.join(cbor(x) for x in v)
        return helper.cbor(v)
    p=r['provisioning'];capabilities={'DigitalInput':1,'DigitalOutput':2,'Interrupt':4,'InternalPullup':8,'AnalogInput':16,'SctInput':32}
    return cbor([3,r['boardProfileId'],[int(x) for x in r['identityRevision'].split('.')],r['name'],
        [int(x) for x in r['minimumRuntimeFirmwareVersion'].split('.')],'',
        [[g['gpio'],sum(capabilities[x.split('::')[1]] for x in g['capabilities'])] for g in p['gpios']],
        [[int(b['bus'][-1]),b['sda'],b['scl']] for b in p['i2cBuses']],
        [[0 if x['slot']=='A' else 1,x['identityAddress'],x['aux1'],x['aux2'],x['cs'],x['fiveVolt']] for x in p['moduleSlots']],
        [p['spiBus'][k] for k in ('clock','miso','mosi')], ['', ''], resolve_target(r, targets).target_id])

def validate_module_slots(record):
    """Check board declarations after gpio_roles has checked platform constraints."""
    p = record['provisioning']
    caps = {g['gpio']: set(g['capabilities']) for g in p['gpios']}
    addresses = {'A': 0x52, 'B': 0x53}
    slots, pins = {}, {}
    for slot in p['moduleSlots']:
        name = slot['slot']
        context = f"{record['id']} slot {name}"
        if name not in addresses or name in slots:
            raise ValueError(f"{context}: invalid or duplicate slot")
        slots[name] = slot
        address = slot.get('identityAddress')
        if type(address) is not int or address != addresses[name]:
            raise ValueError(f"{context}: expected identityAddress {addresses[name]:#04x}")
        if type(slot.get('fiveVolt')) is not bool:
            raise ValueError(f"{context}: expected boolean fiveVolt")
        for role in ('aux1', 'aux2', 'cs'):
            pin = slot[role]
            label = f"{name}.{role}"
            if pin in pins:
                raise ValueError(f"{context}: GPIO {pin} shared by {pins[pin]} and {label}")
            pins[pin] = label
            if role != 'cs' and pin not in caps:
                raise ValueError(f"{context}: {role} GPIO {pin} lacks capabilities")
        cs = slot['cs']
        if cs in caps and 'GpioCapability::DigitalOutput' not in caps[cs]:
            raise ValueError(f"{context}: CS GPIO {cs} lacks DigitalOutput")

    if 'B' in slots and 'A' not in slots:
        raise ValueError(f"{record['id']}: slot B requires slot A")
    if len(slots) == 2:
        a, b = slots['A'], slots['B']
        if a['fiveVolt'] != b['fiveVolt']:
            raise ValueError(f"{record['id']}: slots A/B differ in fiveVolt")
        for role in ('aux1', 'aux2'):
            if caps[a[role]] != caps[b[role]]:
                raise ValueError(f"{record['id']}: {role} capabilities differ "
                                 f"(A GPIO {a[role]}, B GPIO {b[role]})")


def generate(profiles=None, targets=TARGETS):
    if profiles is None:
        profiles = records(targets)
    _, conflicts = gpio_nc_report(profiles, targets)
    if conflicts:
        raise ValueError('GPIO conflict: ' + '\nGPIO conflict: '.join(conflicts))
    for record in profiles:
        validate_module_slots(record)
    runtime, identity, maps = HEADER, HEADER, HEADER
    outputs, catalog, provisioning_catalog = {}, [], []
    resource_symbols = {}
    for i,r in enumerate(profiles):
        symbol = f'Hardware{i}'
        p=r['provisioning']
        resource_start=len(runtime)
        runtime+=f'const BoardGpioCapability {symbol}Gpios[] = {{\n'
        for g in p['gpios']:
            runtime+='    {GpioResource(%d), %s, %s},\n' % (g['gpio'],json.dumps(g['name']),' | '.join(g['capabilities']))
        runtime+='};\n'+f'const BoardI2CBusCapability {symbol}Buses[] = {{\n'
        for b in p['i2cBuses']:
            runtime+='    {I2CBus::%s, GpioResource(%d), GpioResource(%d)},\n'%(b['bus'],b['sda'],b['scl'])
        runtime+='};\n'+f'const BoardModuleSlotCapability {symbol}Slots[] = {{\n'
        for slot in p['moduleSlots']:
            runtime+='    {ModuleSlot::%s, %d, GpioResource(%d), GpioResource(%d), GpioResource(%d), %s},\n'%(slot['slot'],slot['identityAddress'],slot['aux1'],slot['aux2'],slot['cs'],str(slot['fiveVolt']).lower())
        version='{'+r['minimumRuntimeFirmwareVersion'].replace('.',',')+'}'
        rev='{'+r['identityRevision'].replace('.',',')+'}'
        image=json.dumps(r['image']) if r['image'] else 'nullptr'
        runtime+='};\n'
        resource_key=json.dumps(p,sort_keys=True)
        if resource_key in resource_symbols:
            runtime=runtime[:resource_start]
        else:
            resource_symbols[resource_key]=symbol
        resource_symbol=resource_symbols[resource_key]
        runtime+=f'const BoardProfile {symbol}Profile = {{static_cast<BoardProfileId>({r["boardProfileId"]}), {json.dumps(r["name"])}, {rev}, {resource_symbol}Gpios, {len(p["gpios"])}, {resource_symbol}Buses, {len(p["i2cBuses"])}, {resource_symbol}Slots, {len(p["moduleSlots"])}, GpioResource({p["spiBus"]["clock"]}), GpioResource({p["spiBus"]["miso"]}), GpioResource({p["spiBus"]["mosi"]})}};\n'
        data=port_map_bytes(r, targets)
        maps+=f'const uint8_t {symbol}PortMap[] = {{'+','.join(str(b) for b in data)+'};\n'
        map_hash=hashlib.sha256(data).hexdigest()
        map_name=r['id']+'.'+map_hash+'.portmap.cbor'
        outputs['docs/site/assets/hardware/v1/'+map_name]=data
        identity+=f'    {{static_cast<BoardProfileId>({r["boardProfileId"]}),{json.dumps(r["name"])},{rev},{version},{image},{symbol}PortMap,sizeof({symbol}PortMap)}} ,\n'
        public={k:v for k,v in r.items() if k not in ('testGeneration', 'hardwareTarget')}
        public['hardwareTargetId'] = resolve_target(r, targets).target_id
        content=json.dumps(public,ensure_ascii=False,sort_keys=True,separators=(',',':'))+'\n'
        digest=hashlib.sha256(content.encode()).hexdigest()
        name=r['id']+'.'+digest+'.json'
        outputs['docs/site/assets/hardware/v1/'+name]=content
        catalog.append({'id':r['id'],'filename':name,'sha256':digest,'portMap':map_name,'portMapSha256':map_hash,'portMapBytes':len(data)})
        provisioning_catalog.append([r['id'],r['name'],0,[int(x) for x in r['identityRevision'].split('.')],
            [int(x) for x in r['minimumRuntimeFirmwareVersion'].split('.')],
            r['image'].removeprefix('https://docs.envnode.de/') if r['image'] else '',map_name,len(data),map_hash])
    spec = importlib.util.spec_from_file_location('descriptor_cbor', ROOT/'tools/measure_descriptor_encoding.py')
    encoder = importlib.util.module_from_spec(spec); spec.loader.exec_module(encoder)
    encoder.validate_encoder()
    for path in sorted((ROOT/'firmware/hardware-profiles/modules').glob('*.json')):
        module=json.loads(path.read_text());d=module['provisioning']
        if module['schemaVersion']!=1 or d['objectKind']!='module' or module['name']!=d['description']['name']:
            raise ValueError('Invalid module profile')
        if any(x[0]==module['id'] for x in provisioning_catalog): raise ValueError('Duplicate profile ID')
        data=encoder.encode_cbor(encoder.compact_value(None,d))
        if len(data)>2016 or d['identity']['instanceId']!='00000000-0000-0000-0000-000000000000': raise ValueError('Invalid module template')
        digest=hashlib.sha256(data).hexdigest();filename=module['id']+'.'+digest+'.module.cbor'
        outputs['docs/site/assets/hardware/v1/'+filename]=data
        if module['id']=='analog-hydro-pressure-0.6':
            outputs['firmware/lib/EnvNodeIdentity/src/AnalogHydroPressureProfile.generated.inc']=HEADER+'const uint8_t AnalogHydroPressureProfileTemplate[] = {'+','.join(str(b) for b in data)+'};\n'
        if module['id']=='analog-hydro-pressure-0.8':
            outputs['firmware/lib/EnvNodeIdentity/src/AnalogHydroPressureRev08Profile.generated.inc']=HEADER+'const uint8_t AnalogHydroPressureRev08ProfileTemplate[] = {'+','.join(str(b) for b in data)+'};\n'
        if module['id']=='duo-relay-0.3':
            outputs['firmware/lib/EnvNodeIdentity/src/DuoRelayProfile.generated.inc']=HEADER+'const uint8_t DuoRelayProfileTemplate[] = {'+','.join(str(b) for b in data)+'};\n'
        provisioning_catalog.append([module['id'],module['name'],1,[d['identity']['hardwareRevision'][k] for k in ('major','minor')],
            [int(x) for x in d['compatibility']['minimumFirmwareVersion'].split('.')],
            module['image'].removeprefix('https://docs.envnode.de/') if module['image'] else '',filename,len(data),digest])
    outputs['docs/site/assets/hardware/v1/provisioning-catalog.cbor']=encoder.encode_cbor([1,provisioning_catalog])
    runtime+='const BoardProfile* const BoardProfiles[] = {&Hardware0Profile,&Hardware1Profile,&Hardware2Profile};\n'
    runtime+='const BoardProfile* const RevisionProfiles[] = {'+','.join('&Hardware%dProfile'%i for i in range(len(catalog)))+'};\n'
    outputs['firmware/src/HardwareProfiles.generated.inc']=runtime
    outputs['firmware/lib/EnvNodeIdentity/src/HardwareIdentityProfiles.generated.inc']=identity
    outputs['firmware/lib/EnvNodeIdentity/src/HardwarePortMaps.generated.inc']=maps
    outputs['docs/site/assets/hardware/v1/LICENSE.txt']=(ROOT/'LICENSE').read_text()
    outputs['docs/site/assets/hardware/v1/catalog.json']=json.dumps({'schemaVersion':1,'profiles':catalog},indent=2)+'\n'
    spec = importlib.util.spec_from_file_location('test_profiles', ROOT/'firmware/scripts/generate_testboard_profile.py')
    test_profiles = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(test_profiles)
    outputs.update(test_profiles.generate())
    spec = importlib.util.spec_from_file_location('browser_profiles', ROOT/'firmware/scripts/generate_browser_profile_assets.py')
    browser_profiles = importlib.util.module_from_spec(spec);spec.loader.exec_module(browser_profiles)
    outputs.update({str(path.relative_to(ROOT)): content for path,content in browser_profiles.generate().items()})
    outputs[HEADER_PATH] = target_header(targets)
    return outputs

if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--check', action='store_true')
    mode.add_argument('--targets-only', action='store_true', help='Write only the C++ hardware target header')
    mode.add_argument('--gpio-matrix', action='store_true',
                      help='Validate GPIO assignments and print Markdown without writing files')
    mode.add_argument('--gpio-nc-matrix', action='store_true',
                      help='Print socket NC and provisioning matrix without writing files')
    mode.add_argument('--check-gpio-nc', action='store_true',
                      help='Fail on socket NC conflicts without writing files')
    mode.add_argument('--check-module-slots', action='store_true',
                      help='Check module slot declarations without writing files')
    args = parser.parse_args()
    profiles = records()
    if args.targets_only:
        (ROOT / HEADER_PATH).write_text(target_header(TARGETS))
        raise SystemExit(0)
    if args.gpio_matrix:
        print(gpio_matrix(profiles))
        raise SystemExit(0)
    if args.gpio_nc_matrix or args.check_gpio_nc:
        matrix, conflicts = gpio_nc_report(profiles)
        for conflict in conflicts:
            print('GPIO conflict:', conflict, file=sys.stderr)
        if args.gpio_nc_matrix:
            print(matrix)
        raise SystemExit(1 if args.check_gpio_nc and conflicts else 0)
    try:
        if args.check_module_slots:
            for record in profiles:
                validate_module_slots(record)
            print(f'Module slots checked for {len(profiles)} profiles')
            raise SystemExit(0)
        outputs = generate(profiles)
    except ValueError as error:
        raise SystemExit(str(error)) from error
    for name,content in outputs.items():
        path=ROOT/name
        if args.check:
            if not path.exists() or (path.read_bytes() if isinstance(content,bytes) else path.read_text())!=content: raise SystemExit('Out of date: '+name)
        else:
            path.parent.mkdir(parents=True,exist_ok=True)
            if isinstance(content,bytes): path.write_bytes(content)
            else: path.write_text(content)
    print('Hardware profiles checked' if args.check else 'Hardware profiles generated')
