# EnvNode: see repository LICENSE.
"""Exercise the Classic timer driver on the host with a simulated ADC and clock."""
from pathlib import Path
import subprocess
import tempfile

firmware = Path(__file__).resolve().parents[2]
source = r'''
#include <cassert>
#include <cstdint>
using SemaphoreHandle_t = void*;
constexpr int portMAX_DELAY = -1, pdTRUE = 1, ESP_OK = 0;
SemaphoreHandle_t xSemaphoreCreateMutex() { static int lock; return &lock; }
bool xSemaphoreTake(SemaphoreHandle_t, int) { return true; }
void xSemaphoreGive(SemaphoreHandle_t) {}
struct esp_timer_create_args_t {
    void (*callback)(void*);
    void* arg;
    const char* name;
    bool skip_unhandled_events;
};
using esp_timer_handle_t = void*;
int esp_timer_create(esp_timer_create_args_t* args, esp_timer_handle_t* timer) { *timer=args->arg; return ESP_OK; }
int esp_timer_start_periodic(esp_timer_handle_t, int period) { assert(period==500); return ESP_OK; }
void esp_timer_stop(esp_timer_handle_t) {}
int64_t esp_timer_get_time() { static int64_t now=0; return now+=500; }

using adc1_channel_t = int;
constexpr int ADC_UNIT_1=1, ADC_ATTEN_DB_12=3, ADC_WIDTH_BIT_12=12;
int code, configError;
int adc1_get_raw(int) { return code; }
int adc1_config_width(int width) { assert(width==ADC_WIDTH_BIT_12); return ESP_OK; }
int adc1_config_channel_atten(int, int atten) { assert(atten==ADC_ATTEN_DB_12); return configError; }

#include "EspSctInput.cpp"

int main() {
    EnvNode::EspSctInput firstInput, secondInput;
    configError=1;
    assert(!firstInput.begin(34,200) && !calibrations);
    configError=0;
    assert(firstInput.begin(34,200) && firstInput.begin(34,200) && calibrations==1);
    assert(secondInput.begin(35,200) && calibrations==2);
    for(code=0;code<4096;++code) {
        auto& c=channels[code%2];
        c.full={};
        acquire(&c);
        assert(conversions==unsigned(code+1) && lastCode==unsigned(code));
        assert(lastContext==unsigned(code%2+1));
        assert(c.full.count==1 && c.full.mean==testMillivolts(code));
    }
    code=-1;
    acquire(&channels[0]);
    assert(conversions==4097 && lastCode==0);
}
'''
with tempfile.TemporaryDirectory(prefix='sct-timer-') as tmp:
    root = Path(tmp)
    (root/'driver').mkdir()
    (root/'driver/adc.h').touch()
    (root/'sdkconfig.h').write_text('#define CONFIG_IDF_TARGET_ESP32 1\n')
    includes = [root, firmware/'test/tools/sct_sdk', firmware/'test/support',
                firmware/'src', firmware/'include', firmware/'lib/EnvNodePlatform/include']
    binary = root/'timer'
    subprocess.run(['c++', '-std=c++11', '-DARDUINO_ARCH_ESP32', *[f'-I{x}' for x in includes],
                    '-x', 'c++', '-', '-o', str(binary)], input=source, text=True, check=True)
    subprocess.run([str(binary)], check=True)
print('SCT timer calibration checks passed')
