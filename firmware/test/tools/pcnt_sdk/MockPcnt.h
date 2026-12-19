// EnvNode: see repository LICENSE.
#pragma once
#include <cassert>
#include <cstdint>
#include <cstdio>

using pcnt_unit_t = int;
using gpio_num_t = int;
constexpr int PCNT_UNIT_MAX=8, PCNT_CHANNEL_0=0, PCNT_PIN_NOT_USED=-1;
constexpr int PCNT_COUNT_INC=1, PCNT_COUNT_DIS=2, PCNT_MODE_KEEP=3;
constexpr int GPIO_FLOATING=4, PCNT_EVT_H_LIM=5, ESP_OK=0;
struct pcnt_config_t {
    int pulse_gpio_num, ctrl_gpio_num, unit, channel, pos_mode, neg_mode;
    int lctrl_mode, hctrl_mode, counter_h_lim, counter_l_lim;
};

namespace Mock {
int64_t now=5000000000LL;
int16_t counts[PCNT_UNIT_MAX]{};
int lastUnit=-1;
char fail=0;
int call(char op, int unit) {
    std::printf("%c %d\n", op, unit);
    if (fail!=op) return ESP_OK;
    fail=0;
    return -1;
}
struct ClearBits {
    void operator=(uint32_t mask);
};
}
struct {
    struct { uint32_t val; } int_raw;
    struct { Mock::ClearBits val; } int_clr;
} PCNT;
void Mock::ClearBits::operator=(uint32_t mask) {
    assert(mask && mask<=128 && !(mask & (mask-1)));
    call('L',mask);
    PCNT.int_raw.val &= ~mask;
}
int64_t esp_timer_get_time() { Mock::call('t',0); return Mock::now; }
bool GPIO_IS_VALID_GPIO(int pin) { return pin>=0 && pin<40; }
int pcnt_unit_config(const pcnt_config_t* c) {
    assert(c->ctrl_gpio_num==PCNT_PIN_NOT_USED && c->channel==PCNT_CHANNEL_0);
    assert(c->pos_mode==PCNT_COUNT_INC && c->neg_mode==PCNT_COUNT_DIS);
    assert(c->lctrl_mode==PCNT_MODE_KEEP && c->hctrl_mode==PCNT_MODE_KEEP);
    assert(c->counter_h_lim==32767 && c->counter_l_lim==-1);
    assert(c->unit>=0 && c->unit<PCNT_UNIT_MAX);
    Mock::lastUnit=c->unit;
    Mock::call('g',c->pulse_gpio_num);
    return Mock::call('C',c->unit);
}
int pcnt_counter_pause(int u) { return Mock::call('P',u); }
int gpio_set_pull_mode(int pin,int mode) { assert(mode==GPIO_FLOATING); return Mock::call('G',pin); }
int pcnt_filter_disable(int u) { return Mock::call('F',u); }
int pcnt_intr_disable(int u) { return Mock::call('I',u); }
int pcnt_event_enable(int u,int e) { assert(e==PCNT_EVT_H_LIM); return Mock::call('E',u); }
int pcnt_event_disable(int u,int e) { assert(e==PCNT_EVT_H_LIM); return Mock::call('D',u); }
int pcnt_set_pin(int u,int ch,int pin,int ctrl) {
    assert(ch==PCNT_CHANNEL_0 && pin==PCNT_PIN_NOT_USED && ctrl==PCNT_PIN_NOT_USED);
    return Mock::call('U',u);
}
int pcnt_counter_clear(int u) { Mock::counts[u]=0; return Mock::call('Z',u); }
int pcnt_counter_resume(int u) { return Mock::call('R',u); }
int pcnt_get_counter_value(int u,int16_t* count) {
    *count=Mock::counts[u];
    return Mock::call('V',u);
}
