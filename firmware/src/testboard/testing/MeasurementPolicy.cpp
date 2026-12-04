// EnvNode: see repository LICENSE.
#include "MeasurementPolicy.h"
#include <cstring>
namespace EnvNode { namespace Testing {
namespace {
const DirectedRule Rules[]={{"GND","I2C0_SDA","I2C0_SDA"},{"GND","I2C0_SCL","I2C0_SCL"}};
// The measured GND -> SYS rail conducts, reverse blocks. D2 carries
// that forward path to input 39; reverse drive comes from a SYS pigtail pin.
const DirectedRule RailRules[]={
    {"GND","I2C0_SDA","I2C0_SDA"},{"GND","I2C0_SCL","I2C0_SCL"},
    {"GND","Net-(D2-K)","+3V3_SYS"}
};
const MeasurementPolicy WeatherPolicy={"weather-ground-clamps-v2",RailRules,3,nullptr};
const MeasurementPolicy Mini010Policy={"mini010-ground-clamps-v3",RailRules,3,"EEPROM_A0_A"};
// New reset headers are passive. EEPROM/reference-diode topology is unchanged
// on reviewed Mini 0.10.0 and Weather 0.4; physical acceptance remains open.
const char* const ReviewedProfiles[]={"weather-0.2-pcb0.2.1","mini-0.8-pcb0.8.1","weather-0.3-pcb0.3.0","mini-0.9-pcb0.9.0","mini-0.10-pcb0.10.0","weather-0.4-pcb0.4"};
const MeasurementPolicy Policy={"eeprom-ground-clamp-v1",Rules,2,nullptr};
bool equal(const char* a,const char* b){return a&&b&&!strcmp(a,b);}
}
const MeasurementPolicy* measurementPolicy(const BoardDefinition& b) {
    // New profiles never inherit semiconductor exceptions just by joining BoardCatalog.
    bool reviewed=false;
    for(const char* id:ReviewedProfiles)reviewed|=equal(b.id,id);
    if(!reviewed)return nullptr;
    const auto* c=findBoard(b.id);
    if(!c||!equal(b.identityRevision,c->identityRevision)||!equal(b.pcbRevision,c->pcbRevision)||
        !b.socket||!b.connectors||b.inputCount!=c->inputCount||b.count!=c->count)return nullptr;
    for(size_t i=0;i<b.inputCount;++i)
        if(b.socket[i].number!=c->socket[i].number||!equal(b.socket[i].net,c->socket[i].net))return nullptr;
    // Catalog and built-in profiles can list the same connectors in a different order.
    for (size_t i = 0; i < c->count; ++i) {
        const auto& expected = c->connectors[i];
        const Connector* actual = nullptr;
        for (size_t j = 0; j < b.count; ++j) {
            if (equal(b.connectors[j].id, expected.id)) {
                actual = &b.connectors[j];
                break;
            }
        }
        if (!actual || actual->pigtail != expected.pigtail ||
            actual->count != expected.count || !actual->contacts) return nullptr;
        for (size_t j = 0; j < expected.count; ++j) {
            const auto& x = actual->contacts[j];
            const auto& y = expected.contacts[j];
            if (x.number != y.number || x.expected != y.expected || !equal(x.net, y.net)) return nullptr;
        }
    }
    if(equal(b.id,"mini-0.10-pcb0.10.0"))return &Mini010Policy;
    return (equal(b.id,"weather-0.3-pcb0.3.0")||equal(b.id,"weather-0.4-pcb0.4"))?&WeatherPolicy:&Policy;
}
int forwardRule(const MeasurementPolicy* p,const char* a,const char* b){
    if(!p||!a||!b)return -1;
    // Mini 0.10 J1/3 is tied to GND by NT1. Its direct paths are still checked.
    if(equal(a,p->groundedSourceNet))a="GND";
    for(size_t i=0;i<p->count;++i)if(equal(a,p->rules[i].from)&&equal(b,p->rules[i].to))return int(i);
    return -1;
}
int reverseRule(const MeasurementPolicy* p,const char* a,const char* b){
    if(p&&a&&b)for(size_t i=0;i<p->count;++i)
        if(equal(a,p->rules[i].reverseSource)&&equal(b,p->rules[i].from))return int(i);
    return -1;
}
} }
