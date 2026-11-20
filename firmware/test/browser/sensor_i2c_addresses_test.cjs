// EnvNode: see repository LICENSE.
const fs = require('node:fs'), path = require('node:path'), vm = require('node:vm'), assert = require('node:assert/strict');
const source = fs.readFileSync(path.resolve(__dirname, '../../src/WebService.cpp'), 'utf8');
const match = source.match(/c \+= "(<script>function sensorFields\(reset\).*?<\/script>)";/);
assert.ok(match, 'sensor form script exists');
const elements = new Map();
function element(id) {
  if (!elements.has(id)) elements.set(id, {style:{}, parentElement:{style:{}}, addEventListener(){}, options:[], dataset:{}});
  return elements.get(id);
}
const impl = element('sensorImplementation'), address = element('i2cAddress');
impl.options = [{textContent:'Sensor', dataset:{kind:'ads1115', interface:'I2C', requires:'0', interval:'1000'}}];
impl.selectedIndex = 0;
address.options = ['68','72','73','74','75','112','118','119'].map(value => ({value}));
address.value = '73';
const gpio = {options:[], selectedOptions:[]};
const context = {document:{getElementById:element, querySelector(){return gpio;}}};
vm.createContext(context);
vm.runInContext(JSON.parse('"'+match[1]+'"').replace(/^<script>|<\/script>$/g,''),context);
for (const [kind, before, after, visible] of [
  ['ads1115','118','72',['72','73','74','75']],
  ['ads1115','73','73',['72','73','74','75']],
  ['bme280','72','118',['118','119']],
  ['bme280','119','119',['118','119']],
  ['sht4x','73','68',['68']],
  ['shtc3','74','112',['112']]
]) {
  impl.options[0].dataset.kind = kind; address.value = before;
  context.sensorFields(true);
  assert.equal(address.value, after, kind+' selected address');
  assert.deepEqual(address.options.filter(o=>!o.hidden).map(o=>o.value),visible,kind+' visible addresses');
}
impl.options[0].dataset = {kind:'sct013', interface:'ADC', requires:'4', interval:'5000'};
gpio.options = [
  {value:'gpio-only', dataset:{capabilities:'0', sct:'1'}},
  {value:'unsupported-adc', dataset:{capabilities:'4', sct:'0'}},
  {value:'sct-adc', dataset:{capabilities:'4', sct:'1'}}
];
gpio.selectedOptions = [gpio.options[0]];
context.sensorFields(true);
assert.equal(element('sensorPortKind').textContent, 'ADC-Port');
assert.equal(element('ctFields').disabled, false);
assert.equal(element('gpioConfiguration').style.display, 'block');
assert.equal(element('i2cConfiguration').style.display, 'none');
assert.equal(gpio.value, 'sct-adc');
assert.deepEqual(gpio.options.filter(o=>!o.hidden).map(o=>o.value), ['sct-adc']);

impl.options[0].dataset = {kind:'ads1115', interface:'I2C', requires:'0', interval:'1000'};
context.sensorFields(true);
assert.equal(element('ctFields').disabled, true);
assert.equal(element('gpioConfiguration').style.display, 'none');
assert.equal(element('i2cConfiguration').style.display, 'block');

console.log('PASS I2C sensor form: all ADS1115 addresses and transitions to existing sensors');
