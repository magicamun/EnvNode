// SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0
// One SCT slot owns the classic ESP32 ADC DMA / I2S0.
#ifdef ENVNODE_SCT_DMA
#include "Sct013Sensor.h"
#include "AdcChannelMap.h"
#include "SctSignal/LowPass.h"
#include "SctSignal/RmsWindow.h"
#include <driver/adc.h>
#include <esp_adc_cal.h>
#include "AdcDmaFormat.h"
#include "AdcDmaControl.h"
namespace EnvNode {
namespace {
constexpr unsigned Rate=20000, Group=10;
constexpr uint32_t PoolBytes=8192;
EspSctInput* owner=nullptr;
bool uploadPaused=false;
esp_adc_cal_characteristics_t calibration;
uint32_t cutoff, sum, n, lastPoll, lastErrorReport;
constexpr uint32_t RecoveryIntervalMs=5000;
AdcDmaControl dma;
bool recovering=false, attemptedRecovery=false;
uint32_t lastRecovery=0;
esp_err_t startDma(uint8_t channel) {
    return dma.start(channel, Rate, PoolBytes, AdcDmaFormat::OutputFormat);
}
RmsWindow full,raw,filtered;
LowPass lp(200,2000);
double first;
SctWindow result;
void resetWindow() {
    sum=n=0;full={};raw={};filtered={};lp=LowPass(cutoff?cutoff:200,2000);
}
void invalidate() {
    const uint32_t now=millis();
    if (!result.timingErrors || uint32_t(now-lastErrorReport)>=1000) {
        ++result.revision; result.endMs=lastErrorReport=now;
    }
    result.timingErrors=1;
    resetWindow();
}
void accept(uint16_t code) {
    sum+=code;
    if(++n<Group)return;
    const double mv=esp_adc_cal_raw_to_voltage((sum+Group/2)/Group,&calibration);
    n=sum=0;
    if(!full.count)first=mv;
    full.add(mv);
    const double ac=mv-first, y=cutoff?lp.add(ac):ac;
    if(full.count>200){raw.add(ac);filtered.add(y);}
    if(full.count==2000){
        ++result.revision;result.endMs=millis();result.timingErrors=0;
        result.bias=full.mean;result.minimum=full.minimum;result.maximum=full.maximum;
        result.rawMv=raw.acRmsMv();result.filteredMv=filtered.acRmsMv();resetWindow();
    }
}
}
bool EspSctInput::pauseForUpload() {
    uploadPaused=true;
    if(owner) {
        invalidate();
        result.pausedForUpload=true;
        ++result.revision;
    }
    return dma.release()==ESP_OK;
}
void EspSctInput::resumeAfterUploadFailure() {
    if(!uploadPaused)return;
    uploadPaused=false;
    if(owner) {
        invalidate();
        result.pausedForUpload=false;
        // A controlled resume must not wait for an earlier recovery's backoff.
        recovering=true;attemptedRecovery=false;
        ++result.revision;
    }
}
EspSctInput::~EspSctInput(){
    if(owner==this){dma.release();owner=nullptr;}
}
bool EspSctInput::begin(uint8_t gpio,uint32_t hz){
    AdcChannel adc;
    if (!resolveAdcChannel(gpio, adc) || adc.unit != 1) return false;
    const int ch = adc.channel;
    if(owner)return owner==this && channel_==ch && cutoff==hz;
    if(!uploadPaused && startDma(ch)!=ESP_OK){dma.release();return false;}
    recovering=attemptedRecovery=false;lastRecovery=lastErrorReport=0;
    esp_adc_cal_characterize(ADC_UNIT_1,ADC_ATTEN_DB_12,ADC_WIDTH_BIT_12,1100,&calibration);
    channel_=ch;cutoff=hz;owner=this;result={};resetWindow();lastPoll=millis();
    if(uploadPaused){invalidate();result.pausedForUpload=true;}
    return true;
}
bool EspSctInput::latest(SctWindow& w){
    if(owner!=this)return false;
    const uint32_t now=millis();
    if(uploadPaused){invalidate();w=result;return true;}
    if(recovering) {
        invalidate();
        if(!attemptedRecovery || uint32_t(now-lastRecovery)>=RecoveryIntervalMs) {
            attemptedRecovery=true;lastRecovery=now;
            ++result.recoveryAttempts;
            result.lastRecoveryError=startDma(channel_);
            if(result.lastRecoveryError==ESP_OK) {
                ++result.recoverySuccesses;recovering=false;lastPoll=millis();
            }
            // Publish recovery diagnostics, but remain invalid until a full new window.
            ++result.revision;result.endMs=lastErrorReport=millis();
        }
        w=result;return true;
    }
    // Never wait on the main loop. If the consumer fell behind, discard
    // queued frames and the partial window rather than publishing stale data.
    alignas(4) uint8_t buf[512];
    bool discard=uint32_t(now-lastPoll)>=PoolBytes*1000/(Rate*AdcDmaFormat::SampleBytes);
    if (discard) ++result.pollErrors;
    lastPoll=now;
    for(unsigned i=0;i<32;++i){
        const auto block = dma.readAvailable(buf, sizeof(buf));
        if (block.status == AdcDmaControl::ReadStatus::NoData) break;
        if (block.status == AdcDmaControl::ReadStatus::Error) {
            ++result.readErrors;
            result.lastReadError = block.code;
            discard = true;
            break;
        }
        const auto bytes = block.bytes;
        if(bytes%AdcDmaFormat::SampleBytes){++result.lengthErrors;discard=true;}
        if(discard)continue;
        for(unsigned j=0;j<bytes;j+=AdcDmaFormat::SampleBytes){
            const auto sample = AdcDmaFormat::decode(buf + j);
            if(sample.channel!=channel_){++result.channelErrors;result.unexpectedChannel=sample.channel;discard=true;break;}
            accept(sample.data);
        }
    }
    if(discard){invalidate();recovering=true;}
    w=result;return w.revision!=0;
}
}
#endif
