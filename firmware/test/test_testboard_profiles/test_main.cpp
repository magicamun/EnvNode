// EnvNode: see repository LICENSE.
#include <unity.h>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstring>
#include "HistoricalBoards.h"
#include <limits>
#include <map>
#include "profiles/ProfileRepository.h"
#include "testing/TestWebRoutes.h"
#include "Update.h"
using namespace EnvNode;
using namespace EnvNode::Testing;
UpdateClass Update;
HardwareSerial Serial;
void HardwareSerial::begin(unsigned long) {}
void HardwareSerial::println(const char*) {}
size_t HardwareSerial::write(const uint8_t*,size_t n) { return n; }
void setUp() {}
void tearDown() {}
std::vector<uint8_t> file(const char* name) {
    std::ifstream input(std::string("../docs/site/assets/testboard/v2/")+name,std::ios::binary);
    return {std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
}
RemoteCatalog catalog() {
    auto data=file("catalog.cbor");RemoteCatalog c{};
    TEST_ASSERT_TRUE(decodeCatalog(data.data(),data.size(),c));return c;
}
std::vector<uint8_t> encodedCatalog(const RemoteCatalog& c) {
    std::vector<uint8_t> bytes(MaximumCatalogBytes);CompactCborWriter w(bytes.data(),bytes.size());
    w.beginArray(2);w.writeUnsigned(2);w.beginArray(c.count);
    for(size_t i=0;i<c.count;++i) {
        const auto& e=c.entries[i];w.beginArray(7);w.writeText(e.id);w.writeText(e.name);w.writeText(e.identity);
        w.writeText(e.pcb);w.writeText(e.filename);w.writeUnsigned(e.bytes);w.writeText(e.sha256);
    }
    TEST_ASSERT_EQUAL(CompactCborStatus::Success,w.status());bytes.resize(w.size());return bytes;
}
struct Transport : IProfileTransport {
    int calls=0;bool offline=false, badHash=false, badCatalog=false;String expectedHash;
    std::map<std::string,std::vector<uint8_t>> replacements;
    bool fetch(const char* name,size_t maximum,const char* hash,std::unique_ptr<uint8_t[]>& out,size_t& size) override {
        ++calls;out.reset();size=0;expectedHash=hash?hash:"";
        if(offline || (hash && badHash))return false;
        auto data=replacements.count(name)?replacements[name]:file(name);if(data.empty() || data.size()>maximum)return false;
        if(badCatalog && !strcmp(name,"catalog.cbor"))data[1]=3;
        size=data.size();out.reset(new uint8_t[size]);memcpy(out.get(),data.data(),size);return true;
    }
};
void finish(TestRunner& runner,uint32_t& now) {
    for(size_t i=0;i<600 && runner.phase()==Phase::Running;++i) { now+=20;runner.tick(now); }
    TEST_ASSERT_EQUAL(Phase::Review,runner.phase());
}
void test_new_revisions_use_40_inputs_and_forward_reference_paths() {
    for(const char* id:{"mini-0.9-pcb0.9.0","weather-0.3-pcb0.3.0"}) {
        const auto* b=Historical::reference(id);TEST_ASSERT_NOT_NULL(b);TEST_ASSERT_EQUAL(40,b->inputCount);
        SimulatedFixture fixture;TestRunner runner(fixture);uint32_t now=0;size_t total=0;
        TEST_ASSERT_TRUE(runner.load(*b));
        for(size_t i=0;i<b->count;++i) {
            const auto& c=b->connectors[i];fixture.connect(*b,i,SimulatedFault::None);TEST_ASSERT_TRUE(runner.start(now));finish(runner,now);
            for(size_t p=0;p<c.count;++p) {
                TEST_ASSERT_NOT_EQUAL_UINT64(0,c.contacts[p].expected);
                if(!strcmp(c.contacts[p].net,"GND")) TEST_ASSERT_TRUE((c.contacts[p].expected>>39)&1);
                if(!strcmp(c.contacts[p].net,"+3V3_SYS")) TEST_ASSERT_TRUE((c.contacts[p].expected>>38)&1);
            }
            total+=runner.completed();
            TEST_ASSERT_NOT_EQUAL(Verdict::Failed,runner.verdict(i));runner.next();
        }
        TEST_ASSERT_EQUAL(Verdict::Passed,runner.overall());
        for(size_t i=0;i<b->count;++i) TEST_ASSERT_EQUAL(Verdict::Passed,runner.verdict(i));
        TEST_ASSERT_EQUAL(b->count==8?2080:3440,total);
    }
    const auto* mini=Historical::reference("mini-0.9-pcb0.9.0");
    TEST_ASSERT_EQUAL_STRING("J8",mini->connectors[2].id);TEST_ASSERT_EQUAL_STRING("J10",mini->connectors[5].id);
    TEST_ASSERT_TRUE((mini->connectors[6].contacts[2].expected>>38)&1); // Slot B address strap
}
void test_new_board_revisions_have_explicit_reset_profiles_and_preserve_legacy() {
    FixtureSelection selection;TEST_ASSERT_TRUE(selection.selectCode(3));
    for(const char* id:{"mini-0.10-pcb0.10.0","weather-0.4-pcb0.4","flex-duo-0.11-pcb0.11.0","sense-uno-0.5-pcb0.5"}) {
        const auto* b=Historical::reference(id);TEST_ASSERT_NOT_NULL(b);TEST_ASSERT_EQUAL(40,b->inputCount);
        const auto& reset=b->connectors[b->count-1];
        TEST_ASSERT_EQUAL_STRING("RST1",reset.id);TEST_ASSERT_EQUAL(unsigned(Pigtail::Reset),unsigned(reset.pigtail));
        TEST_ASSERT_EQUAL(2,reset.count);TEST_ASSERT_EQUAL_STRING("GND",reset.contacts[0].net);
        TEST_ASSERT_EQUAL_UINT64(uint64_t(1)<<1,reset.contacts[1].expected);
        TEST_ASSERT_EQUAL_UINT64((uint64_t(1)<<13)|(uint64_t(1)<<31)|(uint64_t(1)<<37)|(uint64_t(1)<<39),reset.contacts[0].expected);
        SimulatedFixture fixture(&selection);TestRunner runner(fixture);uint32_t now=0;
        TEST_ASSERT_TRUE(runner.load(*b));
        for(size_t i=0;i<b->count;++i) {
            fixture.connect(*b,i,SimulatedFault::None);TEST_ASSERT_TRUE(runner.start(now));finish(runner,now);runner.next();
        }
        TEST_ASSERT_EQUAL(Verdict::Passed,runner.overall());
    }
    TEST_ASSERT_EQUAL(8,Historical::reference("mini-0.9-pcb0.9.0")->count);
    TEST_ASSERT_EQUAL(19,Historical::reference("weather-0.3-pcb0.3.0")->count);
}

void test_published_profiles_decode_to_exact_builtin_expectations_and_positions() {
    auto c=catalog();TEST_ASSERT_EQUAL(8,c.count);
    for(size_t i=0;i<c.count;++i) {
        const auto& e=c.entries[i];auto data=file(e.filename);auto p=std::unique_ptr<OwnedProfile>(new OwnedProfile());
        TEST_ASSERT_TRUE(decodeProfile(data.data(),data.size(),e,*p));
        const auto* b=Historical::reference(e.id);TEST_ASSERT_NOT_NULL(b);TEST_ASSERT_EQUAL(b->count,p->board.count);TEST_ASSERT_EQUAL(b->inputCount,p->board.inputCount);
        TEST_ASSERT_NOT_NULL(measurementPolicy(p->board));
        for(size_t n=0;n<b->inputCount;++n) {
            TEST_ASSERT_EQUAL_STRING(b->socket[n].net,p->inputs[n].net);
            TEST_ASSERT_FLOAT_WITHIN(.0001,b->socket[n].x,p->inputs[n].x);
        }
        for(size_t n=0;n<b->count;++n)for(size_t j=0;j<b->connectors[n].count;++j) {
            TEST_ASSERT_EQUAL_STRING(b->connectors[n].id,p->connectors[n].id);
            TEST_ASSERT_EQUAL_UINT64(b->connectors[n].contacts[j].expected,p->connectors[n].contacts[j].expected);
        }
        const String json=profileJson(*p);
        std::ofstream(std::string("/private/tmp/envnode-decoded-")+e.id+".json") << json.c_str();
        TEST_ASSERT_NOT_NULL(strstr(json.c_str(),"https://docs.envnode.de/assets/testboard/v2/"));
        TEST_ASSERT_NOT_NULL(strstr(json.c_str(),"\"profileOrigin\":\"remote\""));
        if(b->inputCount==40) {
            TEST_ASSERT_NOT_NULL(strstr(json.c_str(),"\"label\":\"MB_3V3_SYS\""));
            TEST_ASSERT_NOT_NULL(strstr(json.c_str(),"\"direction\":\"output-to-input\""));
        }
    }
}
void test_catalog_and_filename_limits_reject_unknown_schema_truncation_and_paths() {
    auto data=file("catalog.cbor");RemoteCatalog c{};
    TEST_ASSERT_FALSE(decodeCatalog(nullptr,0,c));
    auto oversized=data;oversized[2]=0x89;
    TEST_ASSERT_FALSE(decodeCatalog(oversized.data(),oversized.size(),c));
    data[1]=3;TEST_ASSERT_FALSE(decodeCatalog(data.data(),data.size(),c));data[1]=2;
    TEST_ASSERT_FALSE(decodeCatalog(data.data(),data.size()-1,c));
    data.push_back(0);TEST_ASSERT_FALSE(decodeCatalog(data.data(),data.size(),c));
    TEST_ASSERT_FALSE(safeProfileFilename(nullptr));
    for(const char* path:{"","../test.cbor","https://evil/profile.cbor","a/b.cbor","a\\b.cbor",".secret","abc?x=1"}) TEST_ASSERT_FALSE(safeProfileFilename(path));
    TEST_ASSERT_TRUE(safeProfileFilename("mini-0.9-pcb0.9.0.cbor"));
}
void test_pcb_revisions_allow_actual_two_or_three_part_cad_versions_only() {
    for(const char* revision:{"0.4","0.4.0"}) {
        auto c=catalog();strcpy(c.entries[c.count-1].pcb,revision);
        auto bytes=encodedCatalog(c);RemoteCatalog decoded;
        TEST_ASSERT_TRUE(decodeCatalog(bytes.data(),bytes.size(),decoded));
    }
    for(const char* revision:{"0","0.4.","0..4","0.4.0.0","0.256","256.4","0.4x"}) {
        auto c=catalog();strcpy(c.entries[c.count-1].pcb,revision);
        auto bytes=encodedCatalog(c);RemoteCatalog decoded;
        TEST_ASSERT_FALSE(decodeCatalog(bytes.data(),bytes.size(),decoded));
    }
}

void test_profile_rejects_truncation_metadata_conflicts_and_unknown_schema() {
    auto c=catalog();auto e=c.entries[2];auto data=file(e.filename);auto p=std::unique_ptr<OwnedProfile>(new OwnedProfile());
    TEST_ASSERT_FALSE(decodeProfile(data.data(),data.size()-1,e,*p));
    data[1]=3;TEST_ASSERT_FALSE(decodeProfile(data.data(),data.size(),e,*p));data[1]=2;
    strcpy(e.id,"different");TEST_ASSERT_FALSE(decodeProfile(data.data(),data.size(),e,*p));
    e=c.entries[2];strcpy(e.pcb,"0.3.1");TEST_ASSERT_FALSE(decodeProfile(data.data(),data.size(),e,*p));
    e=c.entries[2];data.push_back(0);e.bytes=data.size();TEST_ASSERT_FALSE(decodeProfile(data.data(),data.size(),e,*p));
}
std::vector<uint8_t> encodedProfile(const BoardDefinition& b, int fault, RemoteProfileEntry& e, bool v2=false) {
    std::vector<uint8_t> bytes(MaximumProfileBytes);CompactCborWriter w(bytes.data(),bytes.size());
    e={};strcpy(e.id,b.id);strcpy(e.name,b.name);strcpy(e.identity,b.identityRevision);strcpy(e.pcb,b.pcbRevision);
    w.beginArray(v2?14:13);w.writeUnsigned(v2?2:1);w.writeText(e.id);w.writeText(e.name);w.writeText(e.identity);w.writeText(e.pcb);
    w.writeText(std::string(64,'a').c_str());w.writeText("fixture.pcb");w.beginArray(4);
    w.writeDouble(0);w.writeDouble(0);w.writeDouble(fault==1?0:1000);w.writeDouble(1000);
    w.beginArray(b.inputCount);
    for(size_t i=0;i<b.inputCount;++i) {
        w.beginArray(4);w.writeUnsigned(fault==2 && i==1?1:i+1);w.writeText(b.socket[i].net);
        w.writeDouble(fault==3 && !i?std::numeric_limits<double>::quiet_NaN():b.socket[i].x);w.writeDouble(b.socket[i].y);
    }
    w.beginArray(b.count);
    for(size_t i=0;i<b.count;++i) {
        const auto& c=b.connectors[i];w.beginArray(4);w.writeText(fault==4 && i==1?b.connectors[0].id:c.id);w.writeText(c.id);
        w.writeUnsigned(fault==5 && !i?3:static_cast<unsigned>(c.pigtail));w.beginArray(c.count);
        for(size_t j=0;j<c.count;++j) {
            w.beginArray(5);w.writeUnsigned(j+1);w.writeText(fault==8 && !i && !j?"\xff":c.contacts[j].net);w.writeDouble(c.contacts[j].x);w.writeDouble(c.contacts[j].y);
            w.writeUnsigned(fault==6 && !i && !j?1ULL<<40:c.contacts[j].expected);
        }
    }
    w.writeText((std::string(64,'b')+".svg").c_str());w.beginArray(2);
    for(size_t i=0;i<2;++i) {
        w.beginArray(6);w.writeUnsigned(39+i);w.writeText("TP1");w.writeUnsigned(fault==7?1:(i?1:2));
        w.writeText(i?"D1":"D2");w.writeText(fault==9?"+5V":(i?"GND":"+3V3_SYS"));w.writeText(b.socket[38+i].net);
    }
    w.writeText("");
    if(v2){
        const auto& plan=*b.plan;
        w.beginArray(7);w.writeUnsigned(fault==10?2:1);
        w.writeText(e.id);w.writeText(e.identity);w.writeText(fault==11?"9.9":e.pcb);
        w.writeText(plan.id);w.writeText(fault==12?"UnknownAlias":plan.sourceAlias);
        const size_t count=fault==13?0:fault==14?4:plan.count;
        w.beginArray(count);
        for(size_t i=0;i<count;++i){
            const auto& rule=plan.rules[fault==15?0:i%plan.count];
            w.beginArray(3);w.writeText(rule.from);w.writeText(fault==16?"UNKNOWN":rule.to);
            w.writeText(fault==17?"GND":rule.reverseSource);
        }
    }
    TEST_ASSERT_EQUAL(CompactCborStatus::Success,w.status());bytes.resize(w.size());e.bytes=bytes.size();return bytes;
}
void test_reset_profile_decodes_and_runs_two_contacts_with_selected_controller() {
    Contact contacts[]={{1,"GND",0,0,(uint64_t(1)<<13)|(uint64_t(1)<<31)|(uint64_t(1)<<37)|(uint64_t(1)<<39)},{2,"EN",1,0,uint64_t(1)<<1}};
    Connector connector{"RST",Pigtail::Reset,2,contacts};
    BoardDefinition board=*Historical::reference("mini-0.9-pcb0.9.0");
    board.id="reset-test-profile";board.connectors=&connector;board.count=1;
    RemoteProfileEntry entry{};auto bytes=encodedProfile(board,0,entry);
    auto decoded=std::unique_ptr<OwnedProfile>(new OwnedProfile());
    TEST_ASSERT_TRUE(decodeProfile(bytes.data(),bytes.size(),entry,*decoded));
    TEST_ASSERT_EQUAL(unsigned(Pigtail::Reset),unsigned(decoded->connectors[0].pigtail));
    TEST_ASSERT_EQUAL(2,decoded->connectors[0].count);
    TEST_ASSERT_NOT_NULL(strstr(profileJson(*decoded).c_str(),"\"pigtail\":\"reset\""));
    FixtureSelection selection;TEST_ASSERT_TRUE(selection.selectCode(3));
    SimulatedFixture fixture(&selection);TestRunner runner(fixture);uint32_t now=0;
    TEST_ASSERT_TRUE(runner.load(decoded->board));fixture.connect(decoded->board,0,SimulatedFault::None);
    TEST_ASSERT_TRUE(runner.start(now));finish(runner,now);
    TEST_ASSERT_EQUAL(80,runner.completed());TEST_ASSERT_EQUAL(Verdict::Incomplete,runner.overall());
}

void test_profile_semantics_reject_invalid_geometry_indices_masks_and_reference_wiring() {
    const auto& b=*Historical::reference("mini-0.9-pcb0.9.0");
    for(int fault=0;fault<=9;++fault) {
        RemoteProfileEntry e{};auto data=encodedProfile(b,fault,e);auto p=std::unique_ptr<OwnedProfile>(new OwnedProfile());
        TEST_ASSERT_EQUAL(fault==0,decodeProfile(data.data(),data.size(),e,*p));
    }
}
void test_latest_per_family_is_local_and_all_older_revisions_require_download(){
    Transport t;ProfileRepository repo(t);repo.service(true,false);
    TEST_ASSERT_EQUAL(2,boardCount());
    TEST_ASSERT_EQUAL_STRING("sense-uno-0.5-pcb0.5",boardAt(0)->id);
    TEST_ASSERT_EQUAL_STRING("flex-duo-0.11-pcb0.11.0",boardAt(1)->id);
    TEST_ASSERT_EQUAL(8,repo.count());
    SimulatedFixture fixture;TestRunner runner(fixture);
    for(size_t i=0;i<repo.count();++i){
        RemoteProfileEntry entry{};bool remote=false;
        TEST_ASSERT_TRUE(repo.entryAt(i,entry,remote));
        TEST_ASSERT_EQUAL(i>=2,remote);
        const int before=t.calls;
        TEST_ASSERT_TRUE(repo.load(entry.id,runner));
        TEST_ASSERT_EQUAL(before+(remote?1:0),t.calls);
        TEST_ASSERT_EQUAL_STRING(entry.id,runner.board()->id);
        TEST_ASSERT_NOT_NULL(runner.policy());
        if(remote){
            TEST_ASSERT_NULL(findBoard(entry.id));
            TEST_ASSERT_EQUAL_PTR(&repo.active(entry.id)->plan,runner.policy());
        }
    }
}
void test_repository_keeps_embedded_profiles_offline_and_defers_during_measurement() {
    Transport t;t.offline=true;ProfileRepository repo(t);
    repo.service(false,false);repo.service(true,true);TEST_ASSERT_EQUAL(0,t.calls);
    repo.service(true,false);TEST_ASSERT_EQUAL(1,t.calls);TEST_ASSERT_EQUAL(2,repo.count());
    SimulatedFixture f;TestRunner r(f);TEST_ASSERT_TRUE(repo.load("flex-duo-0.11-pcb0.11.0",r));
    TEST_ASSERT_EQUAL_PTR(findBoard("flex-duo-0.11-pcb0.11.0"),r.board());
    TEST_ASSERT_FALSE(repo.load("mini-0.9-pcb0.9.0",r));
    TEST_ASSERT_EQUAL_PTR(findBoard("flex-duo-0.11-pcb0.11.0"),r.board());
    f.connect(*r.board(),0,SimulatedFault::None);r.start(0);
    repo.requestRefresh();repo.service(true,true);TEST_ASSERT_FALSE(repo.load("weather-0.3-pcb0.3.0",r));TEST_ASSERT_EQUAL(1,t.calls);
}
void test_failed_remote_load_preserves_active_revision() {
    Transport t;ProfileRepository repo(t);repo.service(true,false);TEST_ASSERT_EQUAL_STRING("ready",repo.status());TEST_ASSERT_EQUAL(8,repo.count());
    SimulatedFixture f;TestRunner r(f);TEST_ASSERT_TRUE(repo.load("mini-0.9-pcb0.9.0",r));
    TEST_ASSERT_NOT_EQUAL(findBoard("mini-0.9-pcb0.9.0"),r.board());
    const auto* saved=r.board();
    t.offline=true;
    const int before=t.calls;
    TEST_ASSERT_TRUE(repo.load(saved->id,r));
    TEST_ASSERT_EQUAL(before,t.calls);
    TEST_ASSERT_EQUAL_PTR(saved,r.board());
    t.offline=false;
    TEST_ASSERT_NOT_NULL(repo.active(saved->id));TEST_ASSERT_EQUAL(64,t.expectedHash.length());
    TEST_ASSERT_FALSE(repo.load("unknown",r));TEST_ASSERT_EQUAL_PTR(saved,r.board());
    t.badHash=true;TEST_ASSERT_FALSE(repo.load("weather-0.3-pcb0.3.0",r));
    TEST_ASSERT_EQUAL_PTR(saved,r.board());
    const int afterFailure=t.calls;
    TEST_ASSERT_TRUE(repo.load("sense-uno-0.5-pcb0.5",r));
    TEST_ASSERT_EQUAL(afterFailure,t.calls);
    TEST_ASSERT_EQUAL_PTR(findBoard("sense-uno-0.5-pcb0.5"),r.board());TEST_ASSERT_NULL(repo.active("mini-0.9-pcb0.9.0"));
    TEST_ASSERT_EQUAL_STRING("profile-fallback",repo.status());
}
void test_failed_catalog_refresh_preserves_active_profile_and_catalog() {
    Transport t;ProfileRepository repo(t);repo.service(true,false);SimulatedFixture f;TestRunner r(f);
    repo.load("mini-0.9-pcb0.9.0",r);const auto* saved=r.board();
    t.badCatalog=true;repo.requestRefresh();repo.service(true,false);
    TEST_ASSERT_EQUAL_PTR(saved,r.board());TEST_ASSERT_EQUAL(8,repo.count());TEST_ASSERT_EQUAL_STRING("unavailable",repo.status());
    RemoteProfileEntry e{};bool remote=false;TEST_ASSERT_TRUE(repo.entryAt(boardCount(),e,remote));TEST_ASSERT_TRUE(remote);
}
void test_catalog_revision_conflict_is_rejected_without_touching_active_data() {
    Transport t;ProfileRepository repo(t);repo.service(true,false);SimulatedFixture f;TestRunner r(f);
    repo.load("mini-0.9-pcb0.9.0",r);const auto* saved=r.board();
    auto changed=catalog();changed.entries[0].name[0]='X';t.replacements["catalog.cbor"]=encodedCatalog(changed);
    repo.requestRefresh();repo.service(true,false);
    TEST_ASSERT_EQUAL_STRING("revision-conflict",repo.status());TEST_ASSERT_EQUAL_PTR(saved,r.board());
    RemoteProfileEntry e{};bool remote=false;repo.entryAt(boardCount(),e,remote);TEST_ASSERT_EQUAL_STRING("EnvNode Weather",e.name);
}
void test_v2_requires_complete_bound_rules_and_positive_paths(){
    BoardDefinition custom=*Historical::reference("mini-0.9-pcb0.9.0");
    custom.id="future";
    for(int fault=10;fault<=17;++fault){
        RemoteProfileEntry e{};
        auto bytes=encodedProfile(custom,fault,e,true);
        OwnedProfile profile{};
        TEST_ASSERT_FALSE(decodeProfile(bytes.data(),bytes.size(),e,profile));
    }
}
void test_both_catalogs_match_across_complete_simulated_runs(){
    auto current=catalog();
    auto old=file("../v1/catalog.cbor");
    RemoteCatalog legacy{};
    TEST_ASSERT_TRUE(decodeCatalog(old.data(),old.size(),legacy));
    TEST_ASSERT_TRUE(legacy.count==6 || legacy.count==8);
    TEST_ASSERT_EQUAL(8,current.count);
    FixtureSelection selection;TEST_ASSERT_TRUE(selection.selectCode(3));
    for(size_t i=0;i<8;++i){
        const auto& next=current.entries[i];
        const auto* original=Historical::reference(next.id);
        TEST_ASSERT_NOT_NULL(original);
        OwnedProfile profile{};
        if(i<legacy.count){
            const auto& e=legacy.entries[i];
            TEST_ASSERT_EQUAL_STRING(e.id,next.id);
            auto bytes=file((std::string("../v1/")+e.filename).c_str());
            TEST_ASSERT_TRUE(decodeProfile(bytes.data(),bytes.size(),e,profile));
            TEST_ASSERT_EQUAL(findBoard(e.id)!=nullptr,measurementPolicy(profile.board)!=nullptr);
            profile.board.plan=original->plan;
            original=&profile.board;
        }
        auto data=file(next.filename);
        OwnedProfile remote{};
        TEST_ASSERT_TRUE(decodeProfile(data.data(),data.size(),next,remote));
        TEST_ASSERT_EQUAL_PTR(&remote.plan,measurementPolicy(remote.board));
        SimulatedFixture fixture(&selection);TestRunner runner(fixture);uint32_t now=0;
        TEST_ASSERT_TRUE(runner.load(remote.board));
        for(size_t j=0;j<remote.board.count;++j){
            fixture.connect(*original,j,SimulatedFault::None);
            TEST_ASSERT_TRUE(runner.start(now));finish(runner,now);runner.next();
        }
        TEST_ASSERT_EQUAL(remote.board.inputCount==38?Verdict::Incomplete:Verdict::Passed,runner.overall());
    }
}
void test_remote_only_board_can_be_loaded_and_survives_catalog_removal_for_its_session() {
    BoardDefinition custom=*Historical::reference("mini-0.9-pcb0.9.0");custom.id="sample-1.0-pcb1.0.0";custom.name="Future Sample";
    custom.identityRevision="1.0";custom.pcbRevision="1.0.0";
    RemoteProfileEntry e{};auto bytes=encodedProfile(custom,0,e,true);strcpy(e.sha256,std::string(64,'c').c_str());
    const auto filename=std::string(e.id)+"."+e.sha256+".cbor";strcpy(e.filename,filename.c_str());
    auto c=catalog();
    // Replace a remote duplicate. Its built-in counterpart must remain selectable.
    TEST_ASSERT_TRUE(c.count>0);
    c.entries[c.count-1]=e;
    Transport t;t.replacements["catalog.cbor"]=encodedCatalog(c);t.replacements[e.filename]=bytes;
    ProfileRepository repo(t);repo.service(true,false);TEST_ASSERT_EQUAL(9,repo.count());
    SimulatedFixture f;TestRunner r(f);TEST_ASSERT_TRUE(repo.load(e.id,r));TEST_ASSERT_EQUAL_STRING(e.id,r.board()->id);
    const auto* saved=r.board();t.replacements.erase("catalog.cbor");repo.requestRefresh();repo.service(true,false);
    TEST_ASSERT_EQUAL_PTR(saved,r.board());TEST_ASSERT_TRUE(repo.load(e.id,r));
    f.connect(*r.board(),0,SimulatedFault::None);r.start(0);uint32_t now=0;finish(r,now);
    TEST_ASSERT_EQUAL(Verdict::Incomplete,r.verdict(0));
    for(size_t i=1;i<saved->count;++i){
        TEST_ASSERT_TRUE(r.next());f.connect(*saved,i,SimulatedFault::None);
        TEST_ASSERT_TRUE(r.start(now));finish(r,now);
    }
    TEST_ASSERT_EQUAL(Verdict::Passed,r.overall());
    strcpy(e.sha256,std::string(64,'d').c_str());
    strcpy(e.filename,(std::string(e.id)+"."+e.sha256+".cbor").c_str());
    c.entries[c.count-1]=e;t.replacements["catalog.cbor"]=encodedCatalog(c);repo.requestRefresh();repo.service(true,false);
    TEST_ASSERT_EQUAL_STRING("revision-conflict",repo.status());TEST_ASSERT_EQUAL_PTR(saved,r.board());
}
struct Logger : ILogger {
    void begin(unsigned long) override {} void println(const char*) override {} void printf(const char*,...) override {}
};
struct Wifi : IWiFiService {
    void begin() override {} void loop() override {} bool connected() const override { return true; }
    bool inSetupAccessPointMode() const override { return false; }
    String ipAddress() const override { return "127.0.0.1"; } String hostname() const override { return "fixture"; }
    int32_t rssi() const override { return -50; }
};
struct Pages : IWebPagePresenter {
    Locale webLocale() const override { return Locale::GermanGermany; }
    void sendPage(const char*,const char*,const String&,int,bool) override {}
};
void test_web_routes_use_the_loaded_remote_model_and_lock_refresh_during_test() {
    Transport t;ProfileRepository repo(t);repo.service(true,false);Logger log;Wifi wifi;Pages pages;WebHost host(log,wifi);
    SimulatedFixture f;TestRunner r(f);TestWebRoutes routes(host,pages,r,f);routes.attachProfiles(repo);routes.registerRoutes(host.server());
    auto& server=host.server();server.request("/test/catalog",HTTP_GET);
    TEST_ASSERT_NOT_NULL(strstr(server.responseBody.c_str(),"\"origin\":\"remote\""));
    server.arguments={{"board","mini-0.9-pcb0.9.0"},{"action","load"},{"generation",String(r.generation())}};
    server.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(200,server.responseStatus);
    TEST_ASSERT_NOT_EQUAL(findBoard("mini-0.9-pcb0.9.0"),r.board());
    server.request("/test/definition",HTTP_GET);TEST_ASSERT_EQUAL(200,server.responseStatus);
    TEST_ASSERT_NOT_NULL(strstr(server.responseBody.c_str(),"\"profileOrigin\":\"remote\""));
    TEST_ASSERT_NOT_NULL(strstr(server.responseBody.c_str(),"\"label\":\"MB_GND\""));
    server.arguments={{"action","start"},{"generation",String(r.generation())},{"fault","none"}};
    server.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(Phase::Running,r.phase());
    server.arguments={{"action","refresh"},{"generation",String(r.generation())}};
    const int calls=t.calls;server.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(409,server.responseStatus);
    TEST_ASSERT_EQUAL(calls,t.calls);
    uint32_t now=0;finish(r,now);server.arguments["generation"]=String(r.generation());
    server.request("/test/action",HTTP_POST);TEST_ASSERT_EQUAL(200,server.responseStatus);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_pcb_revisions_allow_actual_two_or_three_part_cad_versions_only);
    RUN_TEST(test_new_board_revisions_have_explicit_reset_profiles_and_preserve_legacy);
    RUN_TEST(test_reset_profile_decodes_and_runs_two_contacts_with_selected_controller);
    RUN_TEST(test_new_revisions_use_40_inputs_and_forward_reference_paths);
    RUN_TEST(test_published_profiles_decode_to_exact_builtin_expectations_and_positions);
    RUN_TEST(test_catalog_and_filename_limits_reject_unknown_schema_truncation_and_paths);
    RUN_TEST(test_profile_rejects_truncation_metadata_conflicts_and_unknown_schema);
    RUN_TEST(test_profile_semantics_reject_invalid_geometry_indices_masks_and_reference_wiring);
    RUN_TEST(test_latest_per_family_is_local_and_all_older_revisions_require_download);
    RUN_TEST(test_repository_keeps_embedded_profiles_offline_and_defers_during_measurement);
    RUN_TEST(test_failed_remote_load_preserves_active_revision);
    RUN_TEST(test_failed_catalog_refresh_preserves_active_profile_and_catalog);
    RUN_TEST(test_catalog_revision_conflict_is_rejected_without_touching_active_data);
    RUN_TEST(test_v2_requires_complete_bound_rules_and_positive_paths);
    RUN_TEST(test_both_catalogs_match_across_complete_simulated_runs);
    RUN_TEST(test_remote_only_board_can_be_loaded_and_survives_catalog_removal_for_its_session);
    RUN_TEST(test_web_routes_use_the_loaded_remote_model_and_lock_refresh_during_test);
    return UNITY_END();
}
