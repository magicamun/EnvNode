# EnvNode: see repository LICENSE.
"""Compile the production rain input with a simulated Classic PCNT and clock."""
from pathlib import Path
import argparse
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument('--trace', type=Path, help='Write SDK call trace for revision comparisons')
args = parser.parse_args()
firmware = Path(__file__).resolve().parents[2]
source = r'''
#include <initializer_list>
#include "Esp32RainFrequencyInput.cpp"
using namespace EnvNode;
using namespace Mock;
using Input = Esp32RainFrequencyInput;
using Poll = RainFrequencyPoll;
using Fault = RainFrequencyFault;

void checkUnits() {
    Input inputs[9];
    RainFrequencyWindow w;
    assert(!inputs[0].begin(255));
    PCNT.int_raw.val=255;
    for (int i=0;i<8;++i) {
        assert(inputs[i].begin(12+i) && lastUnit==i);
        assert(PCNT.int_raw.val==(255U & ~((2U<<i)-1)));
        counts[i]=100+i;
    }
    assert(!inputs[8].begin(21));
    for (int i=0;i<8;++i) {
        PCNT.int_raw.val=1U<<i;
        now+=250000;
        for (int j=0;j<8;++j) {
            assert(inputs[j].poll(w)==Poll::Window);
            assert(w.fault==(i==j ? Fault::CounterOverflow : Fault::None));
            assert(w.pulseCount==unsigned(100+j));
            assert(w.frequencyHz==(i==j ? 0 : 4*(100+j)));
        }
        // Completed gates stay closed until the following service pass.
        assert(PCNT.int_raw.val==(1U<<i));
        for (int j=0;j<8;++j) {
            assert(inputs[j].poll(w)==Poll::Pending);
            assert(PCNT.int_raw.val==(j<i ? 1U<<i : 0));
            counts[j]=100+j;
        }
    }
    PCNT.int_raw.val=255;
    inputs[3].stop();
    inputs[3].stop();
    assert(PCNT.int_raw.val==247 && inputs[3].poll(w)==Poll::Failed);
    assert(inputs[8].begin(21) && lastUnit==3);
    assert(!inputs[3].begin(15));
}

void checkWindows() {
    Input input;
    RainFrequencyWindow w;
    const auto start=now;
    assert(input.begin(4) && lastUnit==0);
    counts[0]=10000;
    now+=249999;
    assert(input.poll(w)==Poll::Pending);
    ++now;
    assert(input.poll(w)==Poll::Window && w.valid() && w.frequencyHz==40000);
    assert(w.startUs==uint64_t(start) && w.endUs==uint64_t(now));
    now+=50000;
    assert(input.poll(w)==Poll::Pending);
    now+=250000;
    assert(input.poll(w)==Poll::Window && w.fault==Fault::NoSignal);
    assert(input.poll(w)==Poll::Pending);
    now+=1500001;
    assert(input.poll(w)==Poll::Window && w.fault==Fault::InvalidWindow);
}

void checkFailures() {
    Input input;
    RainFrequencyWindow w;
    for (char op : {'C','P','G','F','I','E','Z','R'}) {
        fail=op;
        assert(!input.begin(4) && !fail && input.poll(w)==Poll::Failed);
        assert(input.begin(4) && lastUnit==0);
        input.stop();
    }
    for (char op : {'P','V','N','Z','R'}) {
        assert(input.begin(4) && lastUnit==0);
        now+=250000;
        if (op=='Z' || op=='R') assert(input.poll(w)==Poll::Window);
        if (op=='N') counts[0]=-1;
        else fail=op;
        assert(input.poll(w)==Poll::Failed && !fail && w.fault==Fault::DriverError);
        assert(input.poll(w)==Poll::Failed);
    }
    assert(input.begin(4) && lastUnit==0);
}
int main() { checkUnits(); checkWindows(); checkFailures(); }
'''
with tempfile.TemporaryDirectory(prefix='rain-pcnt-') as tmp:
    root = Path(tmp)
    for name in ('driver/pcnt.h', 'soc/pcnt_struct.h', 'sdkconfig.h', 'esp_timer.h'):
        path = root/name
        path.parent.mkdir(exist_ok=True)
        path.touch()
    (root/'driver/pcnt.h').write_text('#include "MockPcnt.h"\n')
    binary = root/'rain'
    includes = [root, firmware/'test/tools/pcnt_sdk', firmware/'src', firmware/'include', firmware/'lib/EnvNodePlatform/include']
    subprocess.run(['c++', '-std=c++11', '-DARDUINO_ARCH_ESP32', '-DCONFIG_IDF_TARGET_ESP32',
                    *[f'-I{x}' for x in includes], '-x', 'c++', '-', '-o', str(binary)],
                   input=source, text=True, check=True)
    trace = subprocess.check_output([str(binary)])
    if args.trace:
        args.trace.write_bytes(trace)
    print('Classic PCNT checks passed:', len(trace.splitlines()), 'events')
