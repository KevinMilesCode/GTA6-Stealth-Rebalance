// Simulated PengVIn host. Loads the built .so and drives its real entry point and tick callback.
// No game files or running title are needed.
#include "parts.h"
#include "sequence.h"
#include <cassert>
#include <dlfcn.h>
#include <vector>
#include <string>
#include <set>
using namespace echo;
using std::string;

namespace {
struct Event { Cell who; Cell task; Pair where; };
struct Npc {
    float meters=9;
    Cell model=listeners[0];
    U32 pop=5;
    U32 hp=100,deathTime=0;
    Cell killer=0;
    bool hit=false,air=false,wrongCause=false;
    bool group=false, allied=false, combat=false, shooting=false, fleeing=false, ragdoll=false;
    Cell squad=0;
    U32 interior=0,side=102,room=0;
    bool armed=false,cop=false,story=false,inCar=false;
    bool knocked=false,visible=true,los=false;
    bool targeted=false, dying=false, onFoot=true, human=true, player=false, exists=true;
    float drop=0;
};
struct Sim {
    float facing=1;
    bool fire=true, onThread=true, cutscene=false, switching=false, loading=false, gameplay=true, visible=true, mission=false;
    bool missions=true, activity=false, badMemory=false, duplicate=false, mixed=false, tooMany=false;
    int silenced=-1;
    bool penalty=false;
    std::vector<std::pair<U32,float>> scales;
    float ago=-1;
    bool fitted=true, wrongSlot=false, noBase=false, stale=false, oversized=false;
    Cell denied=0, lead=Jason, owner=Jason;
    bool sites=true,enabled=true;
    U32 glow=0,probes=0;
    bool onScreen=true,obstructed=false,noHit=false,headOnly=false,hitOther=false;
    Position aimPoint{},origin{125.25f,-5.75f,19.f};
    Cell partner=0;
    string trace,response,radioTrace,fallTrace,damageTrace;
    U32 mode=0,time=1000,first=14,burst=28;
    Match match={0x362C337Eu,0x8FC3C407u,0x386173CCu,0x50C0E27Cu};
    Position at{125.25f,-5.75f,18.5f};
    std::vector<Npc> people{Npc{}};
    std::vector<Event> orders;
    string last,notification;
    bool timing=true;
    std::vector<string> timings;
    bool checks=true,diagnostics=true,radioTest=false;
    float expectedPost=0;
    std::vector<string> reports;
    int queries=0,bodyQueries=0;
    bool expectFall=false,bodyList=false,refuseBodyList=false;
    size_t playerList=96;
    U32 fallRange=16;
    Cell aim=0;
} sim;
pengvin_mod_callbacks_t callbacks{};
pengvin_host_api_t api{};
constexpr Cell Base=0x140000000, List=0x10000000;
constexpr Cell Local=11, PlayerB=0xABCDEF123456, NpcB=0xABCDEF789012;
constexpr Cell EntityPage=0x20000000,MaskPage=0x30000000;
uint8_t entityKind=3;
std::array<float,6> mask{};
pengvin_hook_callback_fn beforeFocus=nullptr;
const uint64_t* focusGate=nullptr;
bool readMock(uintptr_t addr,uint8_t* dest,size_t len) {
    if (sim.badMemory) return false;
    if (addr>=EntityPage && addr<EntityPage+0x10000) {
        if ((addr&255)==0x30) {assert(len==1);*dest=entityKind;return true;}
        assert(len==16 && (addr&255)==0x70);
        struct Packed {Position p;int16_t x,y;} point{{6.25f,26.25f,18.5f},4,-1};
        std::memcpy(dest,&point,16);return true;
    }
    if (addr==MaskPage) {assert(len==sizeof mask);std::memcpy(dest,mask.data(),len);return true;}
    if (addr==MaskPage+8) return false;
    if (addr==Base+0x098F84A8 || addr==Base+0x09E40E38) {
        assert(len==1);
        *dest=addr==Base+0x098F84A8 ? sim.mission : sim.activity;
    } else if (addr==List+0x10) {
        Cell count=sim.tooMany ? 513 : sim.bodyList ? sim.people.size() : std::min(sim.people.size(),sim.playerList);
        assert(len==8);
        std::memcpy(dest,&count,8);
    } else if (addr==List+0x28) {
        assert(len<=16*sim.people.size() && len%16==0);
        for (size_t i=0;i<len/16;++i) {
            Pair ref{100+i,NpcB};
            std::memcpy(dest+i*16,&ref,16);
        }
    } else assert(false);
    return true;
}
void record(Cell dest,Cell guid,U32 item,U32 slot,U32 kids,bool fit=false,U32 parent=0) {
    Record r{};
    std::memcpy(r.bytes,&guid,8);
    std::memcpy(r.bytes+0x10,&item,4);
    std::memcpy(r.bytes+0x14,&parent,4);
    std::memcpy(r.bytes+0x24,&slot,4);
    r.bytes[0x28]=fit;
    std::memcpy(r.bytes+0x38,&kids,4);
    std::memcpy(reinterpret_cast<void*>(dest),r.bytes,sizeof r);
}
bool invoke(Cell hash,const Cell* a,size_t n,Cell* out,size_t cap) {
    assert(cap==2);
    ++sim.queries;
    if (sim.denied==hash) return false;
    auto one=[&](Cell x){ out[0]=x; out[1]=0; return true; };
    auto pair=[&](Pair p){out[0]=p.a;out[1]=p.b;return true;};
    if (hash==0x13D4BE90ACAD1FDAULL) {assert(!n);return pair(sim.origin.cells());}
    if (hash==0x05D67639D16BE4A0ULL) {assert(n==3);return one(sim.onScreen);}
    if (hash==0x5CE1AA79C886F927ULL) {
        assert(n==8 && a[4]==UINT32_MAX && a[5]==Local && a[6]==PlayerB && a[7]==7);
        assert((Pair{a[0],a[1]}==sim.origin.cells()));
        ++sim.probes;
        sim.aimPoint=Result{true,{a[2],a[3]}}.position();
        assert(sim.aimPoint.valid() && sim.aimPoint.distance2({134.25f,-5.75f,18.5f})<1);
        return one(16);
    }
    if (hash==0xAEF704E212175383ULL) {
        assert(n==6 && a[0]==16 && !a[5]);
        *reinterpret_cast<Pair*>(a[1])={sim.noHit ? 0u : 1u,0};
        if (!sim.obstructed && (!sim.headOnly || sim.aimPoint.z>19.1f))
            *reinterpret_cast<Pair*>(a[4])={sim.hitOther ? 101u : 100u,NpcB};
        return one(2);
    }
    if (hash==id::Partner) return pair({sim.partner,sim.partner ? NpcB : 0});
    if (hash==id::PlayerIndex) return one(0);
    if (hash==id::FreeAim || hash==id::LockOn) {
        assert(n==2 && a[0]==0);
        if (sim.aim) *reinterpret_cast<Pair*>(a[1])={sim.aim,NpcB};
        return one(sim.aim!=0);
    }
    if (hash==id::Player) return pair({Local,PlayerB});
    if (hash==id::Clock) return one(sim.time);
    if (hash==id::Camera) return one(sim.gameplay);
    if (hash==id::Cutscene) return one(sim.cutscene);
    if (hash==id::Switching) return one(sim.switching);
    if (hash==id::Loading) return one(sim.loading);
    if (hash==id::FadedIn) return one(sim.visible);
    if (hash==id::Find) {
        assert(n==5 && a[0]==0xF0800002 && a[2]==0x350BCC77 && a[3]==0x3DABBFA7);
        reinterpret_cast<Guid*>(a[4])->words[0]=22;
        return one(1);
    }
    if (hash==id::Item) {
        assert(n==4 && a[3]==0);
        Cell g=reinterpret_cast<Guid*>(a[1])->words[0];
        if (g==22) record(a[2],22,0x350BCC77,0x3DABBFA7,2000,false,21);
        else if (g==21) record(a[2],21,0x4F31C2D3,JasonSlot,2,false,20);
        else if (g==20) record(a[2],20,0x48C58E62,0,2);
        else assert(false);
        return one(1);
    }
    if (hash==id::Child) {
        assert(n==4);
        Cell g=reinterpret_cast<Guid*>(a[1])->words[0], i=a[2], d=a[3];
        auto r=sim.match;
        switch(g) {
        case 20: record(d,i?31:21,0x4F31C2D3,i?LuciaSlot:JasonSlot,2); break;
        case 21: case 31:
            if (!i) record(d,22,0x350BCC77,0x3DABBFA7,2000);
            else record(d,g+2,0x7A2BBA25,0x5FF915FB,sim.oversized ? 300 : 1+sim.duplicate);
            break;
        case 23: case 33:
            record(d,g+1+i*3,((g==23)==(sim.owner==Jason)) ? r.gun : 0xEEEE, i?0x1D2757A5:0x7A78C04D,1); break;
        case 24: case 34: case 27: case 37:
            record(d,g+1,1234,r.baseSlot+sim.noBase,2,true); break;
        case 25: case 35: case 28: case 38:
            if (!i) record(d,g+1,0x123,0x321,0,true);
            else record(d,g+2,r.part,r.slot+sim.wrongSlot,0,
                sim.fitted && !(sim.mixed && (g==28 || g==38)));
            break;
        default: assert(false);
        }
        return one(1);
    }
    assert(n>=2);
    if (a[0]==Local) {
        assert(a[1]==PlayerB);
        if (hash==id::Exists) return one(1);
        if (hash==id::Dying) return one(0);
        if (hash==id::IsPed) return one(1);
        if (hash==id::DamageScale) {
            assert(n==4);
            float f;U32 raw=U32(a[3]);std::memcpy(&f,&raw,4);
            sim.scales.emplace_back(U32(a[2]),f);return one(0);
        }
        if (hash==id::Shooting) return one(sim.fire);
        if (hash==id::SinceShot) {
            if (sim.ago<0) return false;
            U32 bits;std::memcpy(&bits,&sim.ago,4);return one(bits);
        }
        if (hash==id::Silenced) return sim.silenced>=0 && one(sim.silenced);
        if (hash==id::Model) return one(sim.lead);
        if (hash==id::Position) return pair(sim.at.cells());
        if (hash==id::Inventory) return one(0xF0800002);
        if (hash==id::Side) return one(101);
        if (hash==id::Group) return pair({441,442});
        if (hash==id::Weapon) {
            assert(n==5 && !a[3] && !a[4]);
            *reinterpret_cast<Cell*>(a[2])=sim.match.gun;
            return one(1);
        }
        if (hash==id::Nearby) {
            sim.bodyList=false;
            assert(n==4 && a[3]==UINT32_MAX);
            *reinterpret_cast<Cell*>(a[2])=sim.stale ? 42 : List;
            return one(0);
        }
        assert(false);
    }
    assert(a[0]>=100 && a[0]-100<sim.people.size() && a[1]==NpcB);
    auto& p=sim.people[a[0]-100];
    if (hash==id::Nearby) {
        assert(n==4 && a[0]==100 && a[3]==UINT32_MAX);
        if (sim.refuseBodyList) return false;
        sim.bodyList=true;++sim.bodyQueries;
        *reinterpret_cast<Cell*>(a[2])=List;
        return one(0);
    }
    if (hash==id::Armed) {assert(n==3 && a[2]==4);return one(p.armed);}
    if (hash==id::Cop) return one(p.cop);
    if (hash==id::Persistent) return pair(p.story?Pair{a[0],NpcB}:Pair{});
    if (hash==id::StoryHash) return one(p.story?55:0);
    if (hash==id::InVehicle) {assert(n==5 && !a[2] && !a[3] && !a[4]);return one(p.inCar);}
    if (hash==id::Interior) return one(p.interior);
    if (hash==id::Room) return one(p.room);
    if (hash==id::Group) return pair({p.squad,p.squad ? NpcB : 0});
    if (hash==id::Knocked) return one(p.knocked);
    if (hash==id::Visible) return one(p.visible);
    if (hash==id::ClearLos) {assert(n==6 && a[2]!=a[0] && a[3]==NpcB && a[4]==1 && a[5]==0);return one(p.los);}
    if (hash==id::Health) return one(p.hp);
    if (hash==id::Damaged) {assert(n==6 && a[2]==Local && a[3]==PlayerB && a[4]==1 && !a[5]);return one(p.hit);}
    if (hash==id::InAir) return one(p.air);
    if (hash==id::DeathTime) return one(p.deathTime);
    if (hash==id::DeathSource) return pair({p.killer,p.killer ? PlayerB : 0});
    if (hash==id::DeathCause) return one(sim.match.gun+p.wrongCause);
    if (hash==id::Forward) return pair(Position{sim.facing,0,0}.cells());
    if (hash==id::IsPed) return one(1);
    if (hash==id::Exists) return one(p.exists);
    if (hash==id::Shooting) return one(p.shooting);
    if (hash==id::Model) return one(p.model);
    if (hash==id::Position) {auto pos=sim.at;pos.x+=p.meters;pos.z-=p.drop;return pair(pos.cells());}
    if (hash==id::Population) return one(p.pop);
    if (hash==id::IsPlayer) return one(p.player);
    if (hash==id::Human) return one(p.human);
    if (hash==id::OnFoot) return one(p.onFoot);
    if (hash==id::Dying) return one(p.dying);
    if (hash==id::Ragdoll) return one(p.ragdoll);
    if (hash==id::Fleeing) return one(p.fleeing);
    if (hash==id::Combat) {assert(n==4 && a[2]==Local && a[3]==PlayerB);return one(p.combat);}
    if (hash==id::Member) {assert(n==5 && a[2]==441 && a[3]==442 && !a[4]);return one(p.group);}
    if (hash==id::Target) return one(p.targeted);
    if (hash==id::Side) return one(p.allied ? 101 : p.side);
    assert((hash==id::Turn && n==5 && a[4]==1300) || (hash==id::Investigate && n==6 && !a[4] && a[5]==2));
    Pair where{a[2],a[3]};
    auto expected=sim.at;
    if (sim.expectFall) {expected.x+=sim.people[0].meters;expected.z-=sim.people[0].drop;}
    expected.x+=sim.expectedPost;
    assert(where==expected.cells());
    sim.orders.push_back({a[0],hash,where});
    return one(0);
}
string str(pengvin_utf8_t t) {return string(reinterpret_cast<const char*>(t.data),t.len);}
void setup() {
    api.size=sizeof api;api.title_base=Base;api.title_timestamp=1794606036;
    api.title_image_size=0xB06D000;api.abi_version=1;callbacks.size=sizeof callbacks;
    api.memory.read=readMock;
    api.hooks.stage_call=[](uintptr_t,uintptr_t site,uintptr_t target,pengvin_hook_callback_fn before,
            pengvin_hook_callback_fn after,uintptr_t user,const uint64_t* gate,bool skippable) {
        assert(site==Base+0x027FFF1D && target==Base+0x032A86A0);
        assert(before && !after && !user && gate && !(ptr(gate)%8) && !*gate && !skippable);
        beforeFocus=before;
        focusGate=gate;
        return true;
    };
    api.natives.invoke=invoke;
    api.natives.on_script_thread=[](){return sim.onThread;};
    api.toast=[](uintptr_t,pengvin_utf8_t msg,U32){sim.notification=str(msg);};
    api.log=[](uintptr_t,pengvin_log_level_t,pengvin_utf8_t msg){
        if(str(msg).find("PerfV1 ")==0){sim.timings.push_back(str(msg));return;}
        sim.last=str(msg);
        if(sim.last.find("ResponseV1 ")==0)sim.response=sim.last;
        if(sim.last.find("HearV2 ")==0)sim.trace=sim.last;
        if(sim.last.find("RadioV1 ")==0)sim.radioTrace=sim.last;
        if(sim.last.find("FallV1 ")==0)sim.fallTrace=sim.last;
        if(sim.last.find("DamageV1 ")==0)sim.damageTrace=sim.last;
        if(sim.last.find("Check-in |")==0)sim.reports.push_back(sim.last);
    };
    api.config.register_choice=[](uintptr_t,pengvin_utf8_t k,pengvin_utf8_t,pengvin_utf8_t,
                const pengvin_utf8_t* labels,size_t n,U32 d,pengvin_config_choice_fn,uintptr_t) ->U32 {
        if (str(k)=="focus_highlights") {
            assert(n==3 && !d && str(labels[0])=="Visible only" && str(labels[1])=="Original" && str(labels[2])=="Hidden");
            return 13;
        }
        assert(str(k)=="response" && n==4 && d==0);return 1;
    };
    api.config.register_int=[](uintptr_t,pengvin_utf8_t k,pengvin_utf8_t,pengvin_utf8_t,int64_t d,int64_t,int64_t,int64_t,pengvin_config_int_fn,uintptr_t) ->U32 {
        if (str(k)=="fall_m"){assert(d==16);return 5;}if (str(k)=="single_m"){assert(d==14);return 2;}assert(d==28);return 3;
    };
    api.config.register_bool=[](uintptr_t,pengvin_utf8_t k,pengvin_utf8_t,pengvin_utf8_t,bool d,pengvin_config_bool_fn,uintptr_t)->U32 {
        if (str(k)=="story_missions") {assert(d);return 12;}
        if (str(k)=="damage_penalty") {assert(d);return 11;}
        if (str(k)=="radio_test") {assert(!d);return 10;}
        if (str(k)=="gang_sites") {assert(d);return 9;}
        if (str(k)=="enabled") {assert(d);return 8;}
        if (str(k)=="perf_log") {assert(d);return 7;}
        if (str(k)=="check_ins") {assert(d);return 6;}assert(str(k)=="diagnostics" && d);return 4;};
    api.config.get_choice=[](uintptr_t,U32 i) {if(i==13)return sim.glow;assert(i==1);return sim.mode;};
    api.config.get_bool=[](uintptr_t,U32 i) {if(i==12)return sim.missions;if(i==11)return sim.penalty;if(i==10)return sim.radioTest;if(i==9)return sim.sites;if(i==8)return sim.enabled;if(i==7)return sim.timing;if (i==6)return sim.checks;assert(i==4);return sim.diagnostics;};
    api.config.get_int=[](uintptr_t,U32 i) ->int64_t {if(i==5)return sim.fallRange;assert(i==2 || i==3);return i==2?sim.first:sim.burst;};
}
void tick(bool fire=true,U32 dt=0) {sim.fire=fire;sim.time+=dt;callbacks.tick(0,sim.time,0.03,true);}
void reset() { callbacks.tick(0,0,0,false);sim=Sim{}; }
void again(U32 dt) {tick(false,1);tick(true,dt-1);}
void quiet() {tick();assert(sim.orders.empty());}
}

#include "checkin_tests.h"
#include "focus_tests.h"

int main() {
    auto* so=dlopen("../libshort_echo.so",RTLD_NOW|RTLD_LOCAL);
    assert(so);
    auto entry=reinterpret_cast<pengvin_mod_entry_fn>(dlsym(so,"pengvin_mod_entry"));
    assert(entry);setup();
    assert(!entry(nullptr,&callbacks));api.title_timestamp=0;
    assert(!entry(&api,&callbacks));setup();
    for (auto size : {size_t{12},size_t{1752},sizeof(api)-1}) {
        api.size=size;
        assert(!entry(&api,&callbacks));
    }
    setup();
    api.hooks.stage_call=nullptr;
    assert(entry(&api,&callbacks) && callbacks.tick && !beforeFocus);
    reset();tick();assert(sim.orders.size()==1);
    callbacks.shutdown(0);
    setup();assert(entry(&api,&callbacks) && callbacks.tick);
    testFocus();
    reset();sim.onThread=false;quiet();assert(sim.queries==0);
    reset();sim.enabled=false;quiet();assert(sim.queries==0);
    sim.enabled=true;again(250);assert(sim.orders.size()==1);
    sim.enabled=false;auto before=sim.queries;again(800);assert(sim.orders.size()==1&&sim.queries==before);
    reset();tick(false);assert(sim.orders.empty());
    std::puts("PASS  .so entry, ABI, title, script thread, disabled and idle");
    std::set<U32> guns,ids;
    for (auto p:parts) {
        reset();sim.match=p;tick();assert(sim.orders.size()==1 && sim.orders[0].task==(pistol(p.gun)?id::Turn:id::Investigate));
        reset();sim.match=p;sim.fitted=false;quiet();
        reset();sim.match=p;sim.wrongSlot=true;quiet();
        ids.insert(p.part);guns.insert(p.gun);
    }
    assert(guns.size()==42 && ids.size()==53 && std::size(parts)==69);
    assert(std::size(listeners)==237 && std::is_sorted(std::begin(listeners),std::end(listeners)));
    reset();sim.penalty=true;sim.silenced=0;tick(false);assert(sim.scales.empty());
    sim.silenced=1;tick(false);tick(false,50);assert(sim.scales.size()==1 && sim.scales.back().second==.8f);
    auto oldKey=sim.match.gun;
    sim.match.gun=0x63701876;tick(false,10);
    assert(sim.scales.size()==3 && sim.scales[1].first==oldKey && sim.scales[1].second==1.f &&
           sim.scales[2].first==sim.match.gun && sim.scales[2].second==.8f);
    sim.mission=true;tick(false,10);assert(sim.scales.size()==3);
    sim.missions=false;tick(false,10);assert(sim.scales.size()==4 && sim.scales.back().second==1.f);
    sim.mission=false;tick(false,10);assert(sim.scales.back().second==.8f);
    sim.silenced=0;tick(false,10);assert(sim.scales.back().second==1.f);
    sim.silenced=1;tick(false,10);sim.penalty=false;tick(false,10);assert(sim.scales.back().second==1.f);
    sim.penalty=true;tick(false,10);sim.enabled=false;tick(false,10);assert(sim.scales.back().second==1.f);
    std::puts("PASS  fitted weapon, plain, swap, mission opt-out, live damage and master switches");
    reset();sim.lead=Lucia;quiet();
    reset();sim.lead=sim.owner=Lucia;tick();assert(sim.orders.size()==1);
    reset();sim.lead=0;quiet();
    reset();sim.duplicate=sim.mixed=true;quiet();
    reset();sim.duplicate=true;tick();assert(sim.orders.size()==1);
    reset();sim.noBase=true;quiet();
    reset();sim.oversized=true;quiet();
    reset();sim.match.gun=0x123;quiet();
    std::puts("PASS  69 part mappings, 42 guns, 53 parts, both leads, mixed copies, wrong slots");
    reset();sim.people={{7},{7.125f},{14},{14.125f},{28},{28.125f}};tick();
    assert(sim.orders.size()==3 && sim.orders[0].task==id::Investigate && sim.orders[1].task==id::Turn && sim.orders[2].task==id::Turn);
    auto origin=sim.at.cells();sim.at.y+=2;
    again(3000);assert(sim.orders.size()==7 && sim.orders[0].where==origin);
    for(int i=3;i<7;i++) assert(sim.orders[i].task==id::Investigate && sim.orders[i].who==Cell(98+i));
    again(160);assert(sim.orders.size()==8 && sim.orders.back().who==105);
    reset();sim.people={{20}};quiet();again(30000);assert(sim.orders.empty());
    reset();sim.people={{20}};quiet();again(29999);assert(sim.orders.size()==1);
    reset();sim.people={{42},{42.125f},{56.125f},{84},{84.125f}};quiet();again(29000);
    assert(sim.orders.empty());again(59999);assert(sim.orders.size()==1);
    again(89999);assert(sim.orders.size()==3 && sim.orders.back().who==101);
    again(119999);assert(sim.orders.size()==6 && sim.orders.back().who==102);
    again(149999);assert(sim.orders.size()==10 && sim.orders.back().who==103);
    again(179999);assert(sim.orders.size()==14 && sim.orders.back().who==103);
    again(180000);assert(sim.orders.size()==14);
    reset();sim.people={{42},{42.125f}};sim.match=parts[0];tick();
    assert(sim.orders.size()==1 && sim.orders[0].task==id::Investigate);
    assert(sim.last.find("level=3 quiet_s=90 class=loud range=42m")!=string::npos);
    sim.match=Sim{}.match;again(89999);assert(sim.orders.size()==3);
    reset();sim.people={{42}};sim.match=parts[0];tick();sim.match=Sim{}.match;again(90000);assert(sim.orders.size()==1);
    reset();sim.people={{6.5f},{13},{27}};tick();
    assert(sim.orders.size()==2 && sim.orders[0].task==id::Investigate && sim.orders[1].task==id::Turn);
    again(2800);assert(sim.orders.size()==4 && sim.orders.back().who==102 && sim.orders.back().task==id::Investigate);
    reset();sim.first=12;sim.burst=25;sim.people={{13},{27}};quiet();again(2800);
    assert(sim.orders.size()==1 && sim.orders[0].who==100);
    // A shot can fall wholly between samples, including when body and radio tracking are off.
    reset();sim.people={{9},{24}};sim.checks=false;sim.fallRange=0;
    sim.ago=21;tick(false);assert(sim.orders.empty());
    sim.ago=.013f;tick(false,26);assert(sim.orders.size()==1);
    sim.ago=.024f;tick(true,11);sim.ago=.036f;tick(false,12);assert(sim.orders.size()==1);
    sim.ago=.1f;tick(false,64);sim.ago=0;tick(true,16);assert(sim.orders.size()==3);
    reset();sim.ago=0;tick(false);tick(false,120);assert(sim.orders.empty());
    reset();sim.people={{20}};quiet();again(60);assert(sim.orders.empty());
    reset();sim.people={{20}};quiet();again(88);assert(sim.orders.size()==1);
    reset();sim.people={{20}};quiet();tick(true,299);assert(sim.orders.empty());
    tick(true,1);assert(sim.orders.size()==1 && sim.orders[0].task==id::Investigate);
    reset();sim.people={{20}};quiet();sim.at.x+=11;again(800);assert(sim.orders.size()==1);
    reset();sim.people={{20}};quiet();sim.at.x+=101;again(800);assert(sim.orders.empty());
    reset();sim.people={{20}};quiet();sim.time=5;tick();assert(sim.orders.empty());
    reset();sim.people={{20}};quiet();sim.fitted=false;again(500);sim.fitted=true;again(500);assert(sim.orders.size()==1);
    reset();sim.people={{20}};quiet();sim.mode=1;again(500);assert(sim.orders.empty());
    reset();sim.people={{5}};sim.mode=1;tick();assert(sim.orders[0].task==id::Turn);
    reset();sim.people={{20}};sim.first=22;sim.burst=10;tick();again(500);
    assert(sim.orders.size()==2 && sim.orders[1].task==id::Investigate);
    reset();sim.people={{3},{9}};sim.mode=2;quiet();assert(sim.last.find("turn=1 search=1")!=string::npos);
    assert(sim.notification=="Stealth Rebalance | 14 m | 1 turn, 1 search");
    reset();sim.mode=2;sim.fitted=false;sim.time=9500;quiet();assert(sim.notification=="Stealth Rebalance | Skipped (plain)");
    reset();sim.people.resize(12);tick();assert(sim.orders.size()==8);
    reset();sim.people={{4}};sim.denied=id::Investigate;tick();assert(sim.orders[0].task==id::Turn);
    std::puts("PASS  progressive 14-84m range, 30-180s memory, non-pistols, movement, swapping, debounce, cooldown, settings, preview, fallback");
    for (auto attr:{&Npc::combat,&Npc::group,&Npc::allied,&Npc::dying,&Npc::targeted,&Npc::fleeing,&Npc::ragdoll,&Npc::shooting,&Npc::player}) {
        reset();sim.people[0].*attr=true;quiet();
    }
    for (auto attr:{&Npc::exists,&Npc::human,&Npc::onFoot}) {reset();sim.people[0].*attr=false;quiet();}
    for (U32 pop:{0,6,7,8}) {reset();sim.people[0].pop=pop;quiet();}
    reset();sim.people[0].model=123;quiet();
    for (auto attr:{&Sim::mission,&Sim::cutscene,&Sim::switching,&Sim::activity,&Sim::loading,&Sim::badMemory,&Sim::tooMany,&Sim::stale}) {
        reset();sim.missions=false;sim.*attr=true;quiet();
    }
    reset();sim.mission=true;tick();assert(sim.orders.size()==1);
    sim.missions=false;again(5000);assert(sim.orders.size()==1);
    sim.mission=false;again(5000);assert(sim.orders.size()==2 && sim.orders.back().task==id::Turn);
    reset();sim.mission=sim.cutscene=true;quiet();
    reset();sim.activity=true;tick();assert(sim.orders.size()==1);
    sim.missions=false;again(5000);assert(sim.orders.size()==1);
    sim.missions=true;sim.mission=true;again(5000);assert(sim.orders.size()==2 && sim.orders.back().task==id::Turn);
    reset();sim.mixed=true;sim.silenced=1;sim.denied=id::Inventory;tick();assert(sim.orders.size()==1);
    reset();sim.silenced=0;quiet();
    reset();sim.gameplay=false;quiet();
    reset();sim.visible=false;quiet();
    reset();sim.at.x=NAN;quiet();
    for (Cell denied:{id::Player,id::Exists,id::Shooting,id::Weapon,id::Inventory,id::Find,id::Item,id::Child,id::Group,id::Member,id::Target,id::Combat,id::Nearby,id::Position,id::OnFoot,id::Side,id::IsPed,id::Dying,id::Human,id::Population,id::Clock,id::Turn}) {
        reset();sim.denied=denied;quiet();
    }
    std::puts("PASS  exclusions, missions, bad arrays, native refusals and unreadable state");
    for (bool suppressed:{true,false}) {
        reset();sim.mode=3;sim.fitted=suppressed;sim.people={{9},{41}};quiet();
        assert(sim.notification.find("Watching 1")!=string::npos);
        assert(sim.notification.find(suppressed?"Suppressed":"Plain")!=string::npos);
        sim.facing=-1;tick(false,1000);sim.people[0].meters=6;tick(false,2000);
        assert(sim.orders.empty() && sim.notification.find("1 turned, 1 got closer")!=string::npos);
    }
    reset();sim.mode=3;quiet();again(800);tick(false,2200);
    assert(sim.orders.empty() && sim.notification.find("0 turned, 0 got closer | Multiple shots")!=string::npos);
    reset();sim.mode=3;quiet();sim.people[0].exists=false;tick(false,3000);
    assert(sim.orders.empty() && sim.notification.find("0/1 tracked")!=string::npos);
    reset();sim.mode=3;quiet();sim.enabled=false;tick(false,3000);assert(sim.orders.empty());
    reset();sim.mode=3;quiet();sim.mission=true;tick(false,1000);assert(sim.last.find("interrupted")!=string::npos);
    std::puts("PASS  passive AI observation, plain vs suppressed, movement, subject loss, interruptions, no tasks");
    // The player is 48 m from the victim. The local bystanders are inside and outside 10 m.
    auto scene=[](){
        reset();sim.fallRange=10;sim.people={{48},{57},{58},{58.125f}};
        sim.aim=100;sim.playerList=1;sim.expectFall=true;
        tick(false);
    };
    auto fatal=[](){
        auto& v=sim.people[0];v.dying=true;v.killer=Local;v.deathTime=sim.time;
    };
    auto collapse=[](){
        auto& v=sim.people[0];v.hit=v.ragdoll=true;v.hp=40;
    };
    scene();quiet();collapse();tick(false,100);assert(sim.orders.empty());
    sim.people[0].air=true;tick(false,400);assert(sim.orders.empty());
    sim.people[0].air=false;sim.people[0].meters=47.5f;tick(false,110);
    assert(sim.orders.size()==1 && sim.orders[0].who==101 && sim.orders[0].task==id::Investigate);
    assert(sim.last.find("fall gun=")!=string::npos);tick(false,500);assert(sim.orders.size()==1);
    scene();sim.aim=0;sim.mode=0;tick(false,500);fatal();quiet();tick(false,400);
    assert(sim.orders.size()==2 && sim.orders[0].who==101 && sim.orders[1].who==102);
    assert(sim.orders[0].where==sim.orders[1].where && sim.bodyQueries==1);
    again(200);tick(false,500);assert(sim.bodyQueries==1);
    scene();sim.playerList=0;collapse();quiet();tick(false,400);assert(sim.orders.size()==2);
    scene();sim.playerList=96;sim.refuseBodyList=true;quiet();collapse();tick(false,100);tick(false,400);
    assert(sim.orders.size()==2 && sim.orders[0].who==101 && sim.orders[1].who==102);
    scene();sim.aim=0;quiet();sim.people[0].hit=true;tick(false,150);tick(false,550);
    sim.people[0].ragdoll=true;tick(false,400);tick(false,400);assert(sim.orders.size()==2);
    scene();sim.mode=1;quiet();collapse();tick(false,100);tick(false,400);
    assert(sim.orders.size()==2 && sim.orders[0].task==id::Turn);
    scene();sim.mode=2;quiet();collapse();tick(false,100);tick(false,400);
    assert(sim.orders.empty() && sim.notification.find("2 would investigate")!=string::npos);
    scene();sim.mode=3;quiet();collapse();tick(false,100);tick(false,400);
    assert(sim.orders.empty() && sim.bodyQueries==0);
    scene();sim.fallRange=9;quiet();collapse();tick(false,100);tick(false,400);
    assert(sim.orders.size()==1);
    // The bystander heard the muzzle and looked first, then investigates the body.
    scene();sim.people={{20},{12}};sim.playerList=2;sim.expectFall=false;tick();
    assert(sim.orders.size()==1 && sim.orders[0].task==id::Turn);
    sim.expectFall=true;collapse();tick(false,100);tick(false,400);
    assert(sim.orders.size()==2 && sim.orders.back().task==id::Investigate);
    auto silent=[](){tick(false,110);tick(false,510);tick(false,460);tick(false,1600);assert(sim.orders.empty());};
    scene();quiet();sim.people[0].ragdoll=true;silent();
    scene();quiet();sim.people[0].hit=true;silent();
    scene();quiet();fatal();sim.people[0].killer=55;silent();
    scene();quiet();collapse();tick(false,110);fatal();sim.people[0].killer=55;silent();
    scene();fatal();sim.people[0].deathTime=1;quiet();silent();
    scene();fatal();sim.people[0].wrongCause=true;quiet();silent();
    scene();quiet();collapse();sim.people[0].air=true;silent();
    scene();quiet();fatal();sim.people[0].air=true;tick(false,110);
    for(float z:{.42f,.74f,.88f}){sim.people[0].drop=z;tick(false,200);assert(sim.orders.empty());}
    tick(false,110);assert(sim.orders.empty());tick(false,110);
    assert(sim.orders.size()==1 && sim.orders[0].who==101);
    tick(false,1300);assert(sim.orders.size()==1);
    scene();sim.mission=true;quiet();collapse();tick(false,110);
    sim.missions=false;tick(false,150);sim.missions=true;silent();
    scene();quiet();collapse();sim.people[0].exists=false;silent();
    scene();quiet();collapse();sim.people[0].model=123;silent();
    // A confirmed health drop on the aimed target is enough even if the damage flag never arrives.
    scene();quiet();collapse();sim.people[0].hit=false;tick(false,110);tick(false,510);
    assert(sim.orders.size()==2 && sim.fallTrace.find("proof=target_health status=landed")!=string::npos);
    // An unrelated nearby ragdoll with no attribution must still be ignored.
    scene();sim.aim=0;tick(false,500);quiet();collapse();sim.people[0].hit=false;silent();
    scene();quiet();collapse();sim.mission=true;silent();
    scene();quiet();collapse();sim.enabled=false;silent();
    scene();quiet();collapse();sim.fallRange=0;silent();
    scene();sim.fitted=false;quiet();collapse();silent();
    scene();sim.people[0].group=true;quiet();collapse();silent();
    scene();sim.people[0].pop=7;quiet();collapse();silent();
    scene();quiet();collapse();sim.people[1].combat=sim.people[2].group=true;silent();
    scene();quiet();tick(false,1050);collapse();silent();
    scene();quiet();collapse();tick(false,110);sim.people[0].ragdoll=false;silent();
    scene();quiet();collapse();tick(false,110);
    sim.people[0].air=true;sim.people[0].drop=.78f;tick(false,470);
    assert(sim.orders.empty());
    sim.people[0].air=sim.people[0].ragdoll=false;sim.people[0].drop=0;
    tick(false,130);assert(sim.orders.size()==2);
    tick(false,2300);assert(sim.orders.size()==2);
    scene();quiet();collapse();sim.denied=id::InAir;silent();
    std::puts("PASS  distant body location, radius, brief/airborne falls, old bodies, attribution, cooldown, settings and exclusions");
    // Reproduce an already-dying focus on the shot frame. No guard or radio task is needed.
    constexpr Cell kolt=0xBC9FF63ECE77DB3CULL,koltGuard=0x575AB5E9B00466E4ULL;
    auto impact=[](U32 building,U32 room,U32 otherBuilding,U32 otherRoom,float gap) {
        reset();sim.checks=false;sim.aim=100;sim.expectFall=true;
        sim.people={{42,kolt,8},{42+gap,koltGuard,8}};
        sim.people[0].interior=building;sim.people[0].room=room;
        sim.people[1].interior=otherBuilding;sim.people[1].room=otherRoom;
        // Listener faces away. No line of sight. Aim samples the victim alive.
        sim.facing=1;sim.people[1].los=false;
        tick(false);sim.people[0].dying=true;sim.denied=id::Damaged;
        tick(true,30);assert(sim.orders.empty());tick(false,340);assert(sim.orders.empty());
        tick(false,110);
        assert(sim.reports.empty() && sim.trace.find("sound=fall")!=string::npos);
        assert(sim.fallTrace.find("proof=target_death status=landed")!=string::npos);
        for (auto& task:sim.orders) assert(task.who==101 && task.task==id::Investigate);
        return sim.orders.size();
    };
    assert(impact(0,0,0,0,15.3f)==1);
    assert(impact(0,0,0,0,16)==1 && impact(0,0,0,0,16.125f)==0);
    assert(impact(23,42,23,42,16)==1 && impact(23,42,23,42,16.125f)==0);
    assert(impact(23,42,23,43,8)==1 && impact(23,42,23,43,8.125f)==0);
    assert(sim.trace.find("muffled=1")!=string::npos);
    assert(impact(23,42,0,0,9)==0 && impact(0,0,23,42,8)==1);
    assert(impact(23,42,24,42,12)==0 && impact(23,0,23,42,16)==1);
    assert(impact(23,42,23,0,16)==1);
    std::puts("PASS  Kolt population 8 instant collapse with no radio or damage flag, facing away, 16 m and 8 m room boundaries");

    // A delayed death record can validate a snap shot. A body of unknown age cannot.
    reset();sim.checks=false;sim.people={{42},{54}};sim.aim=100;sim.expectFall=true;
    sim.people[0].dying=true;quiet();tick(false,140);assert(sim.orders.empty());
    fatal();tick(false,150);tick(false,400);
    assert(sim.orders.size()==1 && sim.fallTrace.find("proof=death_record status=landed")!=string::npos);
    reset();sim.checks=false;sim.people={{42},{54}};sim.aim=100;sim.people[0].dying=true;
    quiet();silent();assert(sim.fallTrace.find("no_fresh_death")!=string::npos);
    scene();quiet();collapse();sim.people[0].hit=false;tick(false,110);fatal();
    sim.people[0].killer=55;silent();assert(sim.fallTrace.find("other_source")!=string::npos);
    scene();sim.diagnostics=false;quiet();collapse();tick(false,110);tick(false,400);
    assert(sim.orders.size()==2 && sim.fallTrace.empty());
    scene();quiet();collapse();tick(false,100);sim.people[0].air=true;tick(false,2450);
    assert(sim.orders.empty());sim.people[0].air=false;tick(false,250);
    assert(sim.orders.size()==2 && sim.fallTrace.find("landed")!=string::npos);
    // A closer thud can redirect a search from the muzzle once, without repeated orders.
    reset();sim.checks=false;sim.aim=100;sim.people={{19},{6}};tick(false);tick(true);
    assert(sim.orders.size()==1 && sim.orders[0].task==id::Investigate);
    sim.expectFall=true;collapse();tick(false,110);tick(false,400);tick(false,500);
    assert(sim.orders.size()==2 && sim.orders[1].task==id::Investigate && sim.orders[1].who==101);
    assert(!(sim.orders[1].where==sim.orders[0].where));
    std::puts("PASS  late death records, stale bodies, conflicting shooter, quiet logging, delayed landing and redirection");

    // Replay timing from the first real test. At +261 ms radio must not mask the impact.
    reset();sim.radioTest=true;sim.people={{42,kolt,8},{57.3f,koltGuard,8}};
    tick(false);tick(false,700);sim.aim=100;sim.people[0].dying=true;sim.expectFall=true;
    tick(true,39);tick(false,261);
    assert(sim.orders.empty() && sim.reports.size()==1);
    tick(false,150);
    assert(sim.orders.size()==1 && sim.notification.find("Body fall")!=string::npos);
    assert(sim.fallTrace.find("landed")!=string::npos);
    tick(false,850);assert(sim.reports.size()==2 && sim.orders.size()==1);
    assert(sim.reports.back().find("Missed reply | 0 requests")!=string::npos);
    tick(false,1100);assert(sim.response.find("fall search")!=string::npos);
    std::puts("PASS  first test shot timing, fall precedes automatic radio test, no duplicate tasks");
    for(bool fitted:{false,true}){
        reset();sim.fitted=fitted;sim.people={{38}};sim.aim=100;
        tick(false);tick(true,70);sim.people[0].hp=82;sim.people[0].hit=true;
        tick(false,251);
        assert(sim.damageTrace.find(fitted?"fit=suppressed":"fit=plain")!=string::npos);
        assert(sim.damageTrace.find("range_m=38.0 hp=100->82 delta=18")!=string::npos);
        assert(sim.orders.empty());
    }
    reset();sim.aim=100;sim.diagnostics=false;tick(false);tick(true,60);tick(false,260);
    assert(sim.damageTrace.empty());
    std::puts("PASS  health observations for fitted and bare guns, diagnostic opt-out");
    checkinTests();
    constexpr Cell bowl=0x4D592C1D0EEE1699ULL,bowl2=0x177DF0988D6088B1ULL;
    constexpr Cell dock=0x92D5C4EDF3F8DDFFULL,port=0xC085CB203A733442ULL;
    auto location=[&](Cell first,Cell second,U32 pop) {
        reset();sim.people.resize(16);
        for(auto& p:sim.people){p.model=0xABC;p.meters=3;}
        sim.people[0].model=first;sim.people[1].model=second;
        sim.people[0].pop=sim.people[1].pop=pop;
        sim.people[0].meters=19;sim.people[1].meters=11;
        sim.aim=100;tick(false);
    };
    for(U32 pop:{6u,7u,8u}) {
        location(bowl,bowl2,pop);sim.sites=false;quiet();
        assert(sim.trace.find("population=2")!=string::npos && sim.trace.find("watched=0")!=string::npos);
        location(bowl,bowl2,pop);tick();
        assert(sim.orders.size()==1 && sim.orders[0].who==101 && sim.orders[0].task==id::Turn);
        assert(sim.trace.find("expanded=2")!=string::npos && sim.trace.find("watched=2")!=string::npos);
        again(800);assert(sim.orders.size()==3 && sim.orders[2].task==id::Investigate);
        location(dock,port,pop);sim.people[0].meters=48;sim.people[1].meters=57;
        sim.playerList=1;sim.expectFall=true;quiet();
        assert(sim.trace.find("source=player+target")!=string::npos);
        collapse();tick(false,100);tick(false,400);
        assert(sim.orders.size()==1 && sim.orders[0].who==101 && sim.orders[0].task==id::Investigate);
        assert(sim.trace.find("sound=fall")!=string::npos);
    }
    location(bowl,bowl2,8);sim.people[1].onFoot=false;tick();assert(sim.orders.size()==1);
    location(bowl,bowl2,8);sim.people[1].onFoot=false;sim.people[1].inCar=true;quiet();
    location(bowl,bowl2,8);sim.mode=2;quiet();assert(sim.last.find("turn=1")!=string::npos);
    location(bowl,bowl2,8);sim.mode=3;quiet();assert(sim.notification.find("Watching 2")!=string::npos);
    location(bowl,bowl2,8);sim.people[1].story=true;quiet();assert(sim.trace.find("story=1")!=string::npos);
    location(bowl,bowl2,8);sim.partner=101;quiet();assert(sim.trace.find("partner=1")!=string::npos);
    location(bowl,bowl2,8);sim.mission=true;sim.missions=false;quiet();
    location(bowl,bowl2,8);sim.activity=true;sim.missions=false;quiet();
    location(bowl,bowl2,8);sim.denied=id::Persistent;quiet();
    for(auto member:{&Npc::cop,&Npc::player,&Npc::group,&Npc::allied,&Npc::combat,&Npc::targeted,&Npc::fleeing}){
        location(bowl,bowl2,8);sim.people[1].*member=true;quiet();
    }
    location(bowl,bowl2,5);sim.people[1].model=0x123;sim.people[1].armed=true;tick();
    assert(sim.orders.size()==1 && sim.orders[0].who==101);
    location(bowl,bowl2,5);sim.people[1].model=0x123;sim.people[1].armed=true;sim.people[1].side=103;quiet();
    location(bowl,bowl2,5);sim.people[1].model=0x123;sim.people[1].squad=sim.people[0].squad=20;tick();
    assert(sim.orders.size()==1 && sim.orders[0].who==101);
    location(bowl,bowl2,8);tick();sim.facing=-1;tick(false,1000);
    assert(sim.orders.size()==1 && sim.response.find("angle_deg=180->0")!=string::npos);
    location(dock,port,8);sim.people[1].meters=6;tick();sim.people[1].meters=4;tick(false,2000);
    assert(sim.orders.size()==1 && sim.response.find("distance_m=6.0->4.0")!=string::npos);
    location(bowl,bowl2,8);sim.diagnostics=false;tick();tick(false,1200);
    assert(sim.orders.size()==1 && sim.response.empty() && sim.trace.empty());
    location(bowl,bowl2,8);sim.mode=2;tick();tick(false,1200);
    assert(sim.orders.empty() && sim.response.empty());
    std::puts("PASS  free-roam bowling and dock model fixtures, 16 entries, stationary guards, vehicle and story exclusions, target crew, independent fall radius");
    reset();assert(callbacks.shutdown);callbacks.shutdown(0);sim.timings.clear();
    for(int i=0;i<605;i++)callbacks.tick(0,i,1./60,true);
    assert(sim.timings.size()==1 && sim.timings[0].find("PerfV1 periodic")==0);
    callbacks.shutdown(0);
    assert(sim.timings.size()==3 && sim.timings[1].find("PerfV1 shutdown")==0);
    sim.timing=false;callbacks.tick(0,607,11,true);callbacks.shutdown(0);
    assert(sim.timings.size()==3 && sim.timings[2].find("PerfV1 session")==0 && sim.timings[2].find("ticks=605 ")!=string::npos);
    std::puts("PASS  periodic and shutdown performance records, opt-out");
    dlclose(so);
}
