# SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0
# Host fault injection for the production DMA implementation with mocked ESP APIs.
from pathlib import Path
r=Path(__file__).resolve().parents[3]
s=(r/'firmware/src/EspSctDmaInput.cpp').read_text()
s='\n'.join(x for x in s.splitlines() if not x.startswith('#include'))
h='''#include "AdcChannelMap.h"
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cmath>
#include <algorithm>
#include <string>
#define ENVNODE_SCT_DMA
#include "AcquisitionModeSelection.h"
using esp_err_t=int;
using adc_digi_output_format_t=unsigned;
constexpr int ESP_OK=0,ESP_ERR_TIMEOUT=1,ESP_ERR_INVALID_STATE=259;
constexpr int ADC_ATTEN_DB_12=3,ADC_CONV_SINGLE_UNIT_1=0,ADC_DIGI_OUTPUT_FORMAT_TYPE1=11,ADC_UNIT_1=0,ADC_WIDTH_BIT_12=12;
uint32_t tick=0; uint32_t millis(){return tick;}
int reads=0,starts=0,stops=0,deinits=0,queued=0,readError=0,startError=0;
struct adc_digi_init_config_t{unsigned max_store_buf_size,conv_num_each_intr,adc1_chan_mask;};
struct adc_digi_pattern_config_t{unsigned atten,channel,unit,bit_width;};
struct adc_digi_configuration_t{bool conv_limit_en;unsigned conv_limit_num,sample_freq_hz,conv_mode,format,pattern_num;adc_digi_pattern_config_t* adc_pattern;};
#ifdef SYNTHETIC_FORMAT
// Deliberately different layout and format ID. No SDK bitfields here.
namespace EnvNode { namespace AdcDmaFormat {
struct Sample {uint8_t channel; uint16_t data;};
constexpr unsigned OutputFormat=42, SampleBytes=4;
Sample decode(const uint8_t* b) {
    return {b[0], static_cast<uint16_t>((b[2]<<8)|b[3])};
}
}}
constexpr unsigned expectedFormat=42, width=4, pollLimit=102;
#else
#include "AdcDmaFormat.h"
constexpr unsigned expectedFormat=ADC_DIGI_OUTPUT_FORMAT_TYPE1, width=2, pollLimit=204;
#endif
#include <esp_adc_cal.h>
unsigned mask=0,channel=255;
// I = initialize, C = configure, S = start, T = stop, D = deinitialize.
std::string calls;
int initError=0,configError=0,stopError=0,deinitError=0;
int adc_digi_initialize(adc_digi_init_config_t* cfg){
    calls+='I';
    assert(cfg->max_store_buf_size==8192 && cfg->conv_num_each_intr==256);
    mask=cfg->adc1_chan_mask;
    return initError;
}
int adc_digi_controller_configure(adc_digi_configuration_t* cfg){
    calls+='C';
    assert(cfg->format==expectedFormat);
    assert(cfg->conv_limit_en && cfg->conv_limit_num==250);
    assert(cfg->sample_freq_hz==20000 && cfg->conv_mode==ADC_CONV_SINGLE_UNIT_1);
    assert(cfg->pattern_num==1 && cfg->adc_pattern->unit==0);
    assert(cfg->adc_pattern->atten==ADC_ATTEN_DB_12 && cfg->adc_pattern->bit_width==12);
    channel=cfg->adc_pattern->channel;
    assert(mask==(1U<<channel));
    return configError;
}
int adc_digi_start(){calls+='S';++starts;queued=0;return startError;}
int adc_digi_stop(){calls+='T';++stops;return stopError;}
int adc_digi_deinitialize(){calls+='D';++deinits;return deinitError;}
unsigned sampleChannel=7;
bool truncateBlock=false, emptySuccess=false;
int adc_digi_read_bytes(uint8_t* b,uint32_t len,uint32_t* n,int timeout){
    assert(len==512 && timeout==0 && *n==0);
    ++reads;
    if(emptySuccess)return ESP_OK;
    if(readError)return readError;
    if(!queued)return ESP_ERR_TIMEOUT;
    unsigned count=std::min(unsigned(queued),len/width);
    for(unsigned i=0;i<count;++i){
#ifdef SYNTHETIC_FORMAT
        b[0]=sampleChannel; b[1]=0xa5; b[2]=6; b[3]=64; // 1600
#else
        uint16_t word=(sampleChannel<<12)|1600;
        memcpy(b,&word,sizeof(word));
#endif
        b+=width;
    }
    queued-=count;
    *n=count*width-(truncateBlock ? width/2 : 0);
    return 0;
}
#include "AdcDmaControl.h"
#include "AdcCalibration.h"
namespace EnvNode {
struct SctWindow{bool pausedForUpload=false;unsigned readErrors=0,channelErrors=0,pollErrors=0,lengthErrors=0,recoveryAttempts=0,recoverySuccesses=0,revision=0,endMs=0,timingErrors=0;int lastReadError=0,unexpectedChannel=-1,lastRecoveryError=0;float bias=0,minimum=0,maximum=0,rawMv=0,filteredMv=0;};
class EspSctInput{int channel_=-1;public:static bool pauseForUpload();static void resumeAfterUploadFailure();~EspSctInput();bool begin(uint8_t,uint32_t);bool latest(SctWindow&);};
}
'''
h+='\n#include "'+str(r/'firmware/include/SctSignal/LowPass.h')+'"\n#include "'+str(r/'firmware/include/SctSignal/RmsWindow.h')+'"\n'
t='''
void checkDmaCalibration(){
    using namespace EnvNode;
    EspSctInput probe;
    startError=77;
    assert(!probe.begin(35,200) && !calibrations);
    startError=0;
    assert(probe.begin(35,200) && probe.begin(35,200) && calibrations==1);
    for(unsigned code=0;code<4096;++code){
        resetWindow();
        for(int i=0;i<10;++i)accept(code);
        assert(conversions==code+1 && lastCode==code && lastContext==1);
        assert(full.count==1 && full.mean==testMillivolts(code));
    }
    // Means of 1000.4 and 1000.5 must round before the single conversion.
    for(unsigned extra=4;extra<=5;++extra){
        resetWindow();
        unsigned before=conversions;
        for(int i=0;i<9;++i)accept(800);
        assert(conversions==before);
        accept(2800+extra);
        assert(conversions==before+1 && lastCode==(extra==4 ? 1000 : 1001));
        assert(full.mean==testMillivolts(extra==4 ? 1000 : 1001));
    }
}
void checkDmaControl(){
    using namespace EnvNode;
    for(int fault=0;fault<3;++fault){
        calls.clear();
        {
            EspSctInput probe;
            int& error=fault==0 ? initError : fault==1 ? configError : startError;
            error=77;
            assert(!probe.begin(35,200));
            assert(calls==(fault==0 ? "I" : fault==1 ? "ICD" : "ICSD"));
            error=0;
            calls.clear();
            assert(probe.begin(35,200) && probe.begin(35,200));
            assert(calls=="ICS");
        }
        assert(calls=="ICSTD");
    }
    for(int fault=0;fault<3;++fault){
        calls.clear();
        {
            EspSctInput probe;
            assert(probe.begin(35,200));
            stopError=fault==0 ? 77 : fault==1 ? ESP_ERR_INVALID_STATE : 0;
            deinitError=fault==2 ? 78 : 0;
            assert(EspSctInput::pauseForUpload()==(fault==1));
            assert(calls==(fault==0 ? "ICST" : "ICSTD"));
            stopError=deinitError=0;
            calls.clear();
            EspSctInput::resumeAfterUploadFailure();
            SctWindow w;
            probe.latest(w);
            assert(w.recoverySuccesses==1 && w.timingErrors);
            assert(calls==(fault==0 ? "TDICS" : fault==1 ? "ICS" : "DICS"));
            calls.clear();
        }
        assert(calls=="TD");
    }
    calls.clear();
    {
        EspSctInput probe;
        SctWindow w;
        assert(probe.begin(35,200));
        readError=77;
        probe.latest(w);
        readError=0;
        configError=78;
        probe.latest(w);
        assert(calls=="ICSTDIC" && w.lastRecoveryError==78);
        configError=0;
        tick+=4999;
        probe.latest(w);
        assert(calls=="ICSTDIC");
        ++tick;
        probe.latest(w);
        assert(calls=="ICSTDICDICS" && w.recoverySuccesses==1);
    }
    assert(calls=="ICSTDICDICSTD");
    tick=0;
}
void checkDmaReads(){
    using namespace EnvNode;
    EspSctInput probe;
    SctWindow w;
    assert(probe.begin(35,200));
    const int initialReads=reads;

    // Timeout and successful zero-byte read both stop polling without recovery.
    assert(!probe.latest(w) && reads==initialReads+1);
    emptySuccess=true;
    assert(!probe.latest(w) && reads==initialReads+2);
    emptySuccess=false;
    assert(!w.readErrors && !w.lengthErrors && !w.timingErrors && !w.recoveryAttempts);

    // One sample beyond the per-poll budget must remain for the next poll.
    queued=32*(512/width)+1;
    assert(!probe.latest(w) && reads==initialReads+34 && queued==1);
    assert(!probe.latest(w) && reads==initialReads+36 && !queued);
    assert(!w.readErrors && !w.lengthErrors && !w.timingErrors && !w.recoveryAttempts);

    readError=73;
    assert(probe.latest(w) && reads==initialReads+37);
    assert(w.readErrors==1 && w.lastReadError==73 && w.timingErrors);
    readError=0;
    probe.latest(w);
    assert(w.recoverySuccesses==1 && reads==initialReads+37);

    // A nonempty partial sample is a length error, not an empty read.
    truncateBlock=true;
    queued=1;
    assert(probe.latest(w) && w.timingErrors);
    assert(w.lengthErrors==1 && w.readErrors==1 && w.lastReadError==73);
    truncateBlock=false;
}
int main(){using namespace EnvNode;
checkDmaCalibration();
checkDmaControl();
checkDmaReads();
#ifndef SYNTHETIC_FORMAT
// Compare all Classic words with the former SDK bitfield access.
for(unsigned word=0;word<65536;++word){
    const uint16_t raw=word;
    uint8_t bytes[3]={};
    memcpy(bytes+1,&raw,sizeof(raw));
    adc_digi_output_data_t old;
    memcpy(&old,bytes+1,sizeof(old));
    const auto sample=AdcDmaFormat::decode(bytes+1);
    assert(sample.channel==old.type1.channel && sample.data==old.type1.data);
    assert(sample.channel==(word>>12) && sample.data==(word&4095));
}
#endif
for(int fault=0;fault<3;++fault){
    EspSctInput probe;
    SctWindow w;
    tick=0;
    assert(probe.begin(35,200));
    tick=pollLimit-1;
    queued=3;
    probe.latest(w);
    assert(!w.pollErrors && !w.channelErrors && !w.lengthErrors);
    sampleChannel=fault==0 ? 6 : 7;
    truncateBlock=fault==1;
    tick+=fault==2 ? pollLimit : 1;
    queued=2;
    assert(probe.latest(w) && w.timingErrors);
    assert(w.channelErrors==(fault==0) && w.lengthErrors==(fault==1) && w.pollErrors==(fault==2));
    if(fault==0)assert(w.unexpectedChannel==6);
    sampleChannel=7; truncateBlock=false;
    probe.latest(w);
    assert(w.recoverySuccesses==1 && w.timingErrors);
    for(int i=0;i<10;++i){
        tick+=100;
        queued=i==9 ? 1999 : 2000;
        probe.latest(w);
        assert(!queued && w.timingErrors);
    }
    // Discard the partial group from before the error. Require 20000 fresh samples.
    queued=1;
    probe.latest(w);
    assert(!queued && !w.timingErrors && w.bias==1600);
}
tick=0;
starts=stops=deinits=0;
#ifdef SYNTHETIC_FORMAT
return 0;
#else
const unsigned pins[]={34,35,36,39}, expected[]={6,7,0,3};
for(unsigned i=0;i<4;++i){
    EspSctInput probe;
    assert(probe.begin(pins[i],200));
    assert(channel==expected[i] && mask==(1U<<expected[i]));
    assert(probe.begin(pins[i],200) && !probe.begin(pins[i],300));
    assert(!probe.begin(pins[(i+1)%4],200));
}
starts=stops=deinits=0;
EspSctInput input;
assert(!input.begin(32,200) && starts==0);
SctWindow w;assert(input.begin(35,200));
readError=259;input.latest(w);assert(w.timingErrors && w.readErrors==1);int oldReads=reads;
startError=259;input.latest(w);assert(w.recoveryAttempts==1 && w.recoverySuccesses==0);
for(int i=0;i<100;++i){tick+=10;input.latest(w);}assert(starts==2 && reads==oldReads);
tick=5000;startError=0;readError=0;input.latest(w);assert(w.recoveryAttempts==2 && w.recoverySuccesses==1 && w.timingErrors);
queued=10000;for(int i=0;i<2;++i){tick+=100;input.latest(w);}assert(w.timingErrors);
queued=10000;for(int i=0;i<2;++i){tick+=100;input.latest(w);}assert(!w.timingErrors && w.bias==1600);
tick+=300;input.latest(w);assert(w.timingErrors && w.pollErrors==1);
input.latest(w);assert(w.recoveryAttempts==2);tick=10000;input.latest(w);assert(w.recoveryAttempts==3 && w.timingErrors);
queued=10000;for(int i=0;i<2;++i){tick+=100;input.latest(w);}
assert(EspSctInput::pauseForUpload());int pausedStarts=starts,pausedReads=reads;
for(int i=0;i<20;++i){tick+=1000;input.latest(w);assert(w.pausedForUpload && w.timingErrors);}
assert(starts==pausedStarts && reads==pausedReads);
EspSctInput::resumeAfterUploadFailure();input.latest(w);assert(!w.pausedForUpload && w.timingErrors && starts==pausedStarts+1);
queued=10000;for(int i=0;i<2;++i){tick+=100;input.latest(w);}assert(w.timingErrors);
queued=10000;for(int i=0;i<2;++i){tick+=100;input.latest(w);}assert(!w.timingErrors);
EspSctInput::resumeAfterUploadFailure();assert(starts==pausedStarts+1);
#endif
}
'''
import subprocess
import tempfile
with tempfile.TemporaryDirectory(prefix="sct-dma-test-") as d:
    source=Path(d)/"test.cpp"
    binary=Path(d)/"test"
    source.write_text(h+s+t)
    driver=Path(d)/"driver"
    driver.mkdir()
    (driver/"adc.h").write_text("""
#pragma once
#define CONFIG_IDF_TARGET_ESP32 1
struct adc_digi_output_data_t{struct {uint16_t data:12;uint16_t channel:4;} type1;};
""")
    for flags in ([], ["-DSYNTHETIC_FORMAT"]):
        subprocess.run(["c++", "-std=c++17", "-DENVNODE_NATIVE_CLASSIC", *flags, "-I", d, "-I", str(r/"firmware/test/tools/sct_sdk"), "-I",
                        str(r/"firmware/lib/EnvNodePlatform/include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
print("DMA control, reads, Classic decoding, synthetic format and recovery checks passed")
