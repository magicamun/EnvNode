// EnvNode: see repository LICENSE.
#include "FixtureRouting.h"
#include <cstring>
#include <algorithm>
namespace EnvNode { namespace Testing {
#include "FixtureRevision01.inc"
#include "Esp32Adapter03.inc"
#include "Controller02.inc"
#include "Esp32S3Adapter01.inc"
namespace {
const ControllerProfile Controllers[]={{"controller-0.1","Test-Controller 0.1 (Legacy)",false,&FixtureRevision01},{"controller-0.2","Test-Controller 0.2 (TP2)",true,&FixtureRevision02}};
template<size_t N>
AdapterProfile adapterProfile(const char* id, const char* name, const char* ref, const MuxAddress (&inputs)[N]) {
    static_assert(N <= FixtureRouting::Capacity, "Adapter exceeds fixture capacity");
    return {id, name, ref, inputs, N};
}
const AdapterProfile Adapters[] = {
    {"input-0.1","Input-Adapter 0.1 (Legacy)","J4",FixtureRevision01.routing.socket,FixtureRevision01.inputCount},
    adapterProfile("esp32-devkitc-0.3","ESP32 DevKitC Adapter 0.3","J2",Esp32Adapter03Inputs),
    adapterProfile("esp32-s3-devkitc-0.1","ESP32-S3 DevKitC Adapter 0.1","J3",Esp32S3Adapter01Inputs)
};
// Array indexes are persisted in NVS. Append only supported combinations.
struct Combination { unsigned controller, adapter; const char* id; };
const Combination Combinations[] = {
    {0,0,"controller0.1-input0.1-module0.1"},
    {0,1,"controller0.1-esp32-devkitc0.3"},
    {1,0,"controller0.2-input0.1"},
    {1,1,"controller0.2-esp32-devkitc0.3"},
    {1,2,"controller0.2-esp32-s3-devkitc0.1"}
};
constexpr unsigned CombinationCount = sizeof(Combinations)/sizeof(Combinations[0]);
}
FixtureSelection::FixtureSelection():definition_(FixtureRevision01) {}
const ControllerProfile& FixtureSelection::controller() const {return Controllers[controller_];}
const AdapterProfile& FixtureSelection::adapter() const {return Adapters[adapter_];}
bool FixtureSelection::validCode(unsigned code) { return code<CombinationCount; }
bool FixtureSelection::selectCode(unsigned code) {
    if(!validCode(code)) return false;
    const auto& pair=Combinations[code];
    controller_=pair.controller;
    adapter_=pair.adapter;
    code_=code;
    definition_=*controller().wiring;
    definition_.id=pair.id;
    definition_.inputCount=adapter().inputCount;
    std::copy_n(adapter().inputs,definition_.inputCount,definition_.routing.socket);
    return true;
}
bool FixtureSelection::select(const char* controller,const char* adapter) {
    if(!controller || !adapter) return false;
    for(unsigned code=0;code<CombinationCount;++code) {
        const auto& pair=Combinations[code];
        if(!strcmp(controller,Controllers[pair.controller].id) && !strcmp(adapter,Adapters[pair.adapter].id))
            return selectCode(code);
    }
    return false;
}
const FixtureDefinition& fixtureRevision01() { return FixtureRevision01; }
bool resolveFixturePath(Pigtail pigtail, uint8_t contact, uint8_t input,
                        MuxAddress& source, MuxAddress& destination) {
    return resolveFixturePath(fixtureRevision01(),pigtail,contact,input,source,destination);
}
bool resolveFixturePath(const FixtureDefinition& fixture,Pigtail pigtail,uint8_t contact,uint8_t input,MuxAddress& source,MuxAddress& destination) {
    if (!input || input > fixture.inputCount || !contact) return false;
    const auto& routing = fixture.routing;
    const MuxAddress* outputs;
    size_t count;
    switch (pigtail) {
    case Pigtail::Gpio: outputs = routing.gpio; count = 4; break;
    case Pigtail::I2c: outputs = routing.i2c; count = 4; break;
    case Pigtail::Module: outputs = routing.module; count = MaxContacts; break;
    case Pigtail::Reset: outputs = routing.reset; count = 2; break;
    default: return false;
    }
    if (contact > count || outputs[contact-1].device > 1 || outputs[contact-1].channel > 15) return false;
    source = outputs[contact - 1]; destination = routing.socket[input - 1];
    return true;
}
} }
