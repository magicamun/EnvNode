// EnvNode: see repository LICENSE.
#include "MeasurementPolicy.h"
#include <cstring>
namespace EnvNode { namespace Testing {
namespace {
bool equal(const char* a,const char* b){return a&&b&&!strcmp(a,b);}
}
const MeasurementPolicy* measurementPolicy(const BoardDefinition& b) {
    const auto* c=findBoard(b.id);
    if(!c) return validPlan(b) ? b.plan : nullptr;
    if(!equal(b.identityRevision,c->identityRevision)||!equal(b.pcbRevision,c->pcbRevision)||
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
    if(b.plan==c->plan) return validPlan(b) ? c->plan : nullptr;
    if(!validPlan(b))return nullptr;
    const auto& p=*b.plan;
    const auto& local=*c->plan;
    if(p.count!=local.count || !equal(p.id,local.id) || !equal(p.sourceAlias,local.sourceAlias))return nullptr;
    for(size_t i=0;i<p.count;++i){
        const auto& x=p.rules[i];
        const auto& y=local.rules[i];
        if(!equal(x.from,y.from)||!equal(x.to,y.to)||!equal(x.reverseSource,y.reverseSource))return nullptr;
    }
    return b.plan;
}
bool validPlan(const BoardDefinition& b) {
    const auto* p=b.plan;
    if(!p || !equal(p->boardId,b.id) || !p->count || p->count>MaxDirectedRules || !p->rules || !p->sourceAlias)return false;
    auto inputs=[&](const char* net){
        uint64_t mask=0;
        for(size_t i=0;i<b.inputCount;++i)
            if(equal(b.socket[i].net,net))mask|=uint64_t(1)<<i;
        return mask;
    };
    auto positive=[&](const char* net,uint64_t required,uint64_t excluded){
        bool found=false;
        for(size_t i=0;i<b.count;++i){
            const auto& c=b.connectors[i];
            for(size_t j=0;j<c.count;++j)if(equal(c.contacts[j].net,net)){
                const auto mask=c.contacts[j].expected;
                if((mask&required)!=required || (mask&excluded))return false;
                found=true;
            }
        }
        return found;
    };
    for(size_t i=0;i<p->count;++i){
        const auto& r=p->rules[i];
        const auto a=inputs(r.from),z=inputs(r.to);
        if(!a || !z || !positive(r.from,a,z) || !positive(r.reverseSource,z,a)
            || forwardRule(p,r.from,r.to)!=int(i) || reverseRule(p,r.reverseSource,r.from)!=int(i)
            || forwardRule(p,r.reverseSource,r.from)>=0 || reverseRule(p,r.from,r.to)>=0)return false;
        if(*p->sourceAlias && (!equal(r.from,p->rules[0].from) || equal(p->sourceAlias,r.from)
            || !positive(p->sourceAlias,a,z)))return false;
    }
    return true;
}
int forwardRule(const MeasurementPolicy* p,const char* a,const char* b){
    if(!p||!a||!b)return -1;
    if(*p->sourceAlias && equal(a,p->sourceAlias))a=p->rules[0].from;
    for(size_t i=0;i<p->count;++i)if(equal(a,p->rules[i].from)&&equal(b,p->rules[i].to))return int(i);
    return -1;
}
int reverseRule(const MeasurementPolicy* p,const char* a,const char* b){
    if(p&&a&&b)for(size_t i=0;i<p->count;++i)
        if(equal(a,p->rules[i].reverseSource)&&equal(b,p->rules[i].from))return int(i);
    return -1;
}
} }
