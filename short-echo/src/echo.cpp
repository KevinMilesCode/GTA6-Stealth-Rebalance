#include "observe.h"
#include "falls.h"
#include "hearing.h"
#include "penalty.h"
#include "sequence.h"
#include "focus.h"

// glibc 2.43 introduced new default float math symbols. Keep the original
// x86-64 versions so a release built on a newer distro still runs on 2.38.
#if defined(__GLIBC__) && defined(__x86_64__)
__asm__(".symver sqrtf,sqrtf@GLIBC_2.2.5");
__asm__(".symver acosf,acosf@GLIBC_2.2.5");
#endif

namespace echo {
constexpr U32 Build=1794606036;
constexpr U32 Mission=0x098F84A8, Activity=0x09E40E38; // 1.0.2.1, Kerosene weatherfix.cpp
enum Mode : U32 { Escalate, TurnOnly, Preview, Observe, Off };
enum Order : U32 { Nothing, Look, Search };
struct Options {
    U32 enabled, mode, single, repeat, debug, fall, checks, sites, radioTest, damage, missions, focusMode;
    bool install() {
        auto& cfg=host->config;
        enabled=cfg.register_bool(cfg.ctx,PENGVIN_UTF8_LIT("enabled"),PENGVIN_UTF8_LIT("Enabled"),
            PENGVIN_UTF8_LIT("Enable Focus changes, reactions, weapon penalties and logging."),true,nullptr,0);
        missions=cfg.register_bool(cfg.ctx,PENGVIN_UTF8_LIT("story_missions"),PENGVIN_UTF8_LIT("Story missions"),
            PENGVIN_UTF8_LIT("Apply this mod during missions and flagged activities. Turn off before a scripted stealth section to suspend all changes."),
            true,nullptr,0);
        const pengvin_utf8_t glow[]={PENGVIN_UTF8_LIT("Visible only"),PENGVIN_UTF8_LIT("Original"),
            PENGVIN_UTF8_LIT("Hidden")};
        focusMode=cfg.register_choice(cfg.ctx,PENGVIN_UTF8_LIT("focus_highlights"),PENGVIN_UTF8_LIT("Focus highlights"),
            PENGVIN_UTF8_LIT("Visible only allows glow on exposed or partly visible enemies. Original keeps normal Focus. Hidden removes enemy glow. Aiming can still mark visible body parts."),
            glow,std::size(glow),focus::initial(host->mod_dir),nullptr,0);
        damage=cfg.register_bool(cfg.ctx,PENGVIN_UTF8_LIT("damage_penalty"),PENGVIN_UTF8_LIT("Suppressor damage -20%"),
            PENGVIN_UTF8_LIT("Reduce damage from your currently equipped suppressed gun by 20%. Other shooters keep their normal damage."),
            true,nullptr,0);
        const pengvin_utf8_t names[]={PENGVIN_UTF8_LIT("Escalate"),PENGVIN_UTF8_LIT("Turn only"),
            PENGVIN_UTF8_LIT("Preview"),PENGVIN_UTF8_LIT("Observe base AI")};
        mode=cfg.register_choice(cfg.ctx,PENGVIN_UTF8_LIT("response"),PENGVIN_UTF8_LIT("Response"),
            PENGVIN_UTF8_LIT("Preview predicts mod tasks. Observe base AI measures turns and movement without issuing tasks."),
            names,std::size(names),Escalate,nullptr,0);
        single=cfg.register_int(cfg.ctx,PENGVIN_UTF8_LIT("single_m"),PENGVIN_UTF8_LIT("First pistol shot (m)"),
            PENGVIN_UTF8_LIT("At half range guards investigate. Other weapons start as loud as three pistol shots."),14,4,30,1,nullptr,0);
        repeat=cfg.register_int(cfg.ctx,PENGVIN_UTF8_LIT("repeat_m"),PENGVIN_UTF8_LIT("Second shot (m)"),
            PENGVIN_UTF8_LIT("Each further shot adds the first-shot range. Wait 30 seconds per level, up to 3 minutes, to reset."),
            28,4,50,1,nullptr,0);
        fall=cfg.register_int(cfg.ctx,PENGVIN_UTF8_LIT("fall_m"),PENGVIN_UTF8_LIT("Body fall (m)"),
            PENGVIN_UTF8_LIT("Hear a collapse from any direction. Range is halved across rooms or between indoors and outdoors. Zero disables this."),
            16,0,25,1,nullptr,0);
        sites=cfg.register_bool(cfg.ctx,PENGVIN_UTF8_LIT("gang_sites"),PENGVIN_UTF8_LIT("Gang site NPCs"),
            PENGVIN_UTF8_LIT("Include gang locations and guard posts and check the area near the target. Disable for street population only."),
            true,nullptr,0);
        checks=cfg.register_bool(cfg.ctx,PENGVIN_UTF8_LIT("check_ins"),PENGVIN_UTF8_LIT("Guard check-ins"),
            PENGVIN_UTF8_LIT("Organized crews check on missing teammates. Preview shows the schedule without issuing tasks."),
            true,nullptr,0);
        radioTest=cfg.register_bool(cfg.ctx,PENGVIN_UTF8_LIT("radio_test"),PENGVIN_UTF8_LIT("Radio test"),
            PENGVIN_UTF8_LIT("Nearby gangs and guards check in as soon as one goes down. Look for On duty. Turn off to restore normal crews and schedules."),
            false,nullptr,0);
        debug=cfg.register_bool(cfg.ctx,PENGVIN_UTF8_LIT("diagnostics"),PENGVIN_UTF8_LIT("Log shots"),
            PENGVIN_UTF8_LIT("Log shots, check-ins and reaction counts in short-echo.log."),true,nullptr,0);
        return enabled && missions && focusMode && mode && single && repeat && debug && fall && checks && sites && radioTest && damage;
    }
} options;

struct Crowd {
    std::array<Pair,96> list{};
    size_t size=0;
    bool fetch(Pair player) {
        // The native returns a managed array. Copy references via the host, then recheck each.
        alignas(16) Cell buf[8]{};
        if (!call(id::Nearby,{player.a,player.b,ptr(buf),UINT32_MAX}).ok) return false;
        Cell addr=buf[0],count=0;
        if (addr<0x10000 || addr>UINTPTR_MAX-0x28 || !read(addr+0x10,&count,8) || count>512) return false;
        size=std::min<size_t>(count,list.size());
        if (size && !read(addr+0x28,list.data(),size*sizeof(Pair))) {size=0;return false;}
        return true;
    }
    void merge(const Crowd& other) {
        for (size_t i=0;i<other.size && size<list.size();++i) {
            Pair p=other.list[i];
            if (p.valid() && std::find(list.begin(),list.begin()+size,p)==list.begin()+size) list[size++]=p;
        }
    }
};

// Cache only unrecognized model references, never a guard's status or position.
struct IgnoreList {
    struct Entry {Pair ref{};U32 stamp=0;};
    std::array<Entry,128> entries{};
    size_t cursor=0;
    bool contains(Pair ref,U32 now) const {
        for (auto& item:entries) if (item.ref==ref && now-item.stamp<3000) return true;
        return false;
    }
    void remember(Pair ref,U32 now) {entries[cursor++%entries.size()]={ref,now};}
};
bool unoccupied(Pair npc,Pair me) {
    if (!ped(id::Fleeing,npc).no() || !ped(id::Shooting,npc).no()
        || !call(id::Combat,{npc.a,npc.b,me.a,me.b}).no()) return false;
    auto target=ped(id::Target,npc);
    return target.ok && !target.value.valid();
}

bool idleListener(Pair npc,Pair me,bool site=false) {
    return alive(npc) && pedestrian(npc,site) && ped(id::Ragdoll,npc).no() && unoccupied(npc,me);
}

Order issue(Pair who,Position source,Order action) {
    // Two cells each for the entity and the vector. No player handle is passed as a target.
    auto p=source.cells();
    // In the 1.0.2.1 street trial, flag 2 produced an approach where the
    // default investigation often ended after looking toward the location.
    constexpr Cell approach=2;
    if (action==Search && call(id::Investigate,{who.a,who.b,p.a,p.b,0,approach}).ok) return Search;
    return call(id::Turn,{who.a,who.b,p.a,p.b,1300}).ok ? Look : Nothing;
}

}
#include "checkins.h"
namespace echo {
struct Recent { Pair who; U32 when; Order task; Position muzzle; };
// Reuse the pre-shot aim snapshot. Health loss can include armour, a lethal cap,
// other shooters or a critical hit. Never write health to simulate damage.
struct DamageSample {
    BodySample target{};
    U32 when=0,gun=0;
    Fit fit=Fit::Unknown;
    float range=0;
    bool burst=false;
    void begin(const BodySample& before,Pair me,U32 now,U32 weapon,Fit fitted) {
        if(target.who.valid()){burst=true;return;}
        if(!before.who.valid() || before.down || now-before.when>250 || fitted==Fit::Unknown)return;
        Pair p=before.who;
        if(!ped(id::Exists,p).yes() || !ped(id::IsPed,p).yes() || ped(id::Model,p).value.a!=before.model)return;
        Position a=position(me),b=position(p);
        if(a.valid() && b.valid())*this={before,now,weapon,fitted,std::sqrt(a.distance2(b)),false};
    }
    void finish(Pair me,U32 now) {
        Pair p=target.who;
        BodySample after;
        if(now-when<=750 && ped(id::Exists,p).yes() && ped(id::IsPed,p).yes() &&
           ped(id::Model,p).value.a==target.model && after.readAt(p,me,now,target.model)){
            char line[270];
            std::snprintf(line,sizeof line,
                "DamageV1 t=%u gun=%08X fit=%s model=%016llX range_m=%.1f hp=%d->%d delta=%lld hit_flag=%u dying=%u burst=%u",
                when,gun,fit==Fit::Plain?"plain":"suppressed",static_cast<unsigned long long>(target.model),
                range,target.hp,after.hp,static_cast<long long>(target.hp)-after.hp,
                unsigned(after.hit),unsigned(after.dying),unsigned(burst));
            log(line);
        }
        *this={};
    }
};
struct State {
    Pair player{};
    DamageSample damage{};
    Observation observation{};
    Follow follow{};
    Falls falls{};
    Checkins radio{};
    U32 lastClock=0, lastPulse=0;
    bool sampling=false, wasFiring=false;
    Sequence noise{};
    bool inMission=false;
    Mode mode=Off;
    std::array<Recent,64> recent{};
    size_t cursor=0;

    // The shooting bit may only be true between two script ticks. The
    // game's last-shot timer still resets on that frame. Treat a drop as
    // fresh only when samples are adjacent and share the same play state.
    float previousAge=-1.f;
    bool shooting(Pair me,bool current) {
        auto time=ped(id::SinceShot,me);
        float seconds=-1.f;
        U32 bits=time.low();
        if (time.ok) std::memcpy(&seconds,&bits,sizeof seconds);
        const bool changed=std::isfinite(seconds) && seconds>=0 && seconds<=.12f
            && previousAge>seconds+.01f;
        previousAge=seconds;
        return current || changed;
    }
    // Some weapons report several shooting frames for one trigger pull.
    bool pulse(U32 now,bool firing) {
        bool edge=firing && !wasFiring;
        wasFiring=firing;
        // Automatic rifles produce distinct rising edges about 88 ms apart.
        if (!firing || (sampling && now-lastPulse < (edge ? 65u : 300u))) return false;
        lastPulse=now;
        sampling=true;
        return true;
    }
    bool blocked(Pair who,U32 now,Order task,Position body={}) const {
        for (auto& r:recent) {
            if (!(r.who==who)) continue;
            // A nearby impact can redirect a search away from the muzzle once.
            // A radio or body search at the post still keeps its normal cooldown.
            if (body.valid() && r.muzzle.valid() && body.distance2(r.muzzle)>=9.f) continue;
            if (r.task==Search && now-r.when<4500) return true;
            if (r.task==Look && task==Look && now-r.when<1400) return true;
        }
        return false;
    }
    void remember(Pair who,U32 now,Order task,Position muzzle={}) {
        recent[cursor++ % recent.size()]={who,now,task,muzzle};
    }
} state;

// Preview never issues tasks. Limit messages during sustained fire.
void preview(U32 now,const char* text) {
    static U32 last=0;
    static bool shown=false;
    if (!host->toast || (shown && now-last<600)) return;
    last=now;
    shown=true;
    host->toast(host->ctx,{reinterpret_cast<const uint8_t*>(text),std::strlen(text)},1800);
}

struct Rules {
    float single,repeat;
    bool rapid;
    Mode mode;
    Order decide(float distance2) const {
        float range=rapid ? std::max(single,repeat) : single;
        if (!std::isfinite(distance2) || distance2>range*range) return Nothing;
        if (mode==TurnOnly) return Look;
        return rapid || distance2<=single*single*0.25f ? Search : Look;
    }
};

bool allowScene(bool& activeMission) {
    uint8_t mission=0,activity=0;
    if (!read(host->title_base+Mission,&mission,1) || !read(host->title_base+Activity,&activity,1)) return false;
    // SET_MISSION_FLAG writes the second byte on this build. Some scripts
    // instead use the first flag, so the opt-out covers either or both.
    activeMission=mission!=0 || activity!=0;
    return !activeMission || host->config.get_bool(host->config.ctx,options.missions);
}

void react(Pair me,U32 now,Position at,Rules rules,U32 gun,bool verbose,float fallRange,Pair fallen={}) {
    bool body=fallen.valid();
    Crowd crowd;
    auto group=ped(id::Group,me),side=ped(id::Side,me);
    bool sites=host->config.get_bool(host->config.ctx,options.sites);
    Hearing h{me,group.value,side.low(),sites,state.radio.enabled};
    auto& falls=state.falls;
    falls.failures=0;
    bool haveContext=group.ok && side.ok;
    if (haveContext && (body || fallRange>0 || sites)) {
        Pair p=body ? fallen : Falls::target();
        if (p.valid()) h.focus=h.inspect(p,true);
        if (!body && !h.focus.accept() && falls.aimed.who.valid() && now-falls.aimed.when<=300
            && !(p==falls.aimed.who)) {
            auto recent=h.inspect(falls.aimed.who,true);
            if (recent.accept() && recent.model==falls.aimed.model) h.focus=recent;
        }
        if (!body && fallRange>0 && h.focus.accept()) {
            auto& f=h.focus;
            falls.add(f.ref,f.model,me,now,gun,sites && siteModel(f.model),true,verbose,
                state.radio.recentlyStanding(f.ref,f.model,now));
        }
    }
    bool available=haveContext && crowd.fetch(body ? fallen : me);
    const char* source=body?"body":"player";
    // A full list around the shooter can omit the targeted crew. Never move the
    // hearing origin, just supplement the list of references to evaluate.
    bool supplement=!body && sites && h.focus.accept() && siteModel(h.focus.model);
    if (haveContext && (supplement || (body && (sites || !available || !crowd.size)))) {
        Crowd more;
        if (more.fetch(body ? me : h.focus.ref)) {
            source=body ? (available?"body+player":"player") : (available?"player+target":"target");
            crowd.merge(more);
            available=true;
        }
    }
    if (!available) {
        if (verbose) log(haveContext?"HearV2 nearby list unavailable":"HearV2 player group or side unavailable");
        if (rules.mode==Preview) preview(now,"Stealth Rebalance | Nearby NPCs unavailable");
        return;
    }
    unsigned matches=0,turns=0,searches=0,refused=0;
    const auto origin=body?FallSpace::at(fallen):FallSpace{};
    unsigned across=0;
    for (size_t i=0;i<crowd.size;++i) {
        Pair who=crowd.list[i];
        if (!who.valid()) {++h.counts[Hearing::Empty];continue;}
        if (who==fallen || who==me) {++h.counts[Hearing::Self];continue;}
        if (std::find(crowd.list.begin(),crowd.list.begin()+i,who)!=crowd.list.begin()+i) {
            ++h.counts[Hearing::Duplicate];continue;
        }
        // The check-in cache classifies models only. Hearing also uses aim and team information.
        auto e=(who==h.focus.ref && siteModel(h.focus.model)) ? h.focus : h.inspect(who);
        if (!e.accept()) {h.record(e,e.skip);continue;}
        const bool atSite=sites && siteModel(e.model);
        if (!body && fallRange>0 && !(h.focus.accept() && who==h.focus.ref))
            falls.add(who,e.model,me,now,gun,atSite,false,verbose);
        if (turns+searches>=8) {h.record(e,Hearing::Cap);continue;}
        auto pos=position(who);
        if (!pos.valid()) {h.record(e,Hearing::NoPoint);continue;}
        float d2=at.distance2(pos);
        h.nearest=std::min(h.nearest,d2);
        Order task=rules.decide(d2);
        if (task==Look && rules.mode!=TurnOnly && state.radio.alert(who,now)) task=Search;
        if (task==Nothing) {h.record(e,Hearing::Outside);continue;}
        if (body && origin.separated(who)) {
            ++across;
            if (d2>fallRange*fallRange*0.25f) {h.record(e,Hearing::Muffled);continue;}
        }
        if (state.blocked(who,now,task,body?at:Position{})) {h.record(e,Hearing::Cooling);continue;}
        if (!alive(who) || !ped(id::Ragdoll,who).no()) {h.record(e,Hearing::Down);continue;}
        if (!pedestrian(who,atSite)) {h.record(e,Hearing::Vehicle);continue;}
        if (!unoccupied(who,me)) {h.record(e,Hearing::Busy);continue;}
        h.record(e,Hearing::Pass);
        ++matches;
        if (rules.mode!=Preview) {
            auto* sample=verbose ? state.follow.add(who,e.model,pos,at,now,body) : nullptr;
            task=issue(who,at,task);
            if (sample) {
                if (task==Nothing) *sample={};
                else sample->search=task==Search;
            }
        }
        if (task==Nothing) { ++refused; continue; }
        state.remember(who,now,task,body?Position{}:at);
        state.radio.heard(who,now,rules.mode,verbose);
        task==Look ? ++turns : ++searches;
    }
    if (verbose) h.explain(now,body,unsigned(crowd.size),falls.count(),falls.failures,source);
    if (body && state.radio.testing && rules.mode!=Preview && host->toast) {
        char line[128];
        std::snprintf(line,sizeof line,"Body fall | %.0f m | %u search, %u turn",fallRange,searches,turns);
        host->toast(host->ctx,{reinterpret_cast<const uint8_t*>(line),std::strlen(line)},2500);
    }
    if (verbose) {
        char msg[240];
        if (body) {
            std::snprintf(msg,sizeof msg,"%s fall gun=%08X range=%.0fm turn=%u search=%u refused=%u interior=%u room=%08X across=%u reduced_m=%.1f",
                rules.mode==Preview?"Preview":"Requests",gun,fallRange,turns,searches,refused,
                origin.interior,origin.room,across,fallRange*0.5f);
            log(msg);
            if (rules.mode==Preview && host->toast) {
                std::snprintf(msg,sizeof msg,"Body fall | %.0f m | %u would investigate",fallRange,searches);
                host->toast(host->ctx,{reinterpret_cast<const uint8_t*>(msg),std::strlen(msg)},2400);
            }
            return;
        }
        std::snprintf(msg,sizeof msg,"%s gun=%08X suppressed %s level=%u quiet_s=%u class=%s range=%.0fm scanned=%zu eligible=%u turn=%u search=%u refused=%u",
            rules.mode==Preview ? "Preview" : "Requests",gun,state.noise.level>=3 ? "high" : rules.rapid ? "repeat" : "single",
            state.noise.level,state.noise.quietMs()/1000,pistol(gun)?"pistol":"loud",
            rules.rapid ? std::max(rules.single,rules.repeat) : rules.single,
            crowd.size,matches,turns,searches,refused);
        log(msg);
        if (rules.mode==Preview) {
            std::snprintf(msg,sizeof msg,"Stealth Rebalance | %.0f m | %u turn, %u search",
                rules.rapid ? std::max(rules.single,rules.repeat) : rules.single,turns,searches);
            preview(now,msg);
        }
    }
}

bool playing(Pair me) {
    return call(id::Loading).no() && call(id::Cutscene).no() && call(id::Switching).no()
        && call(id::Camera).yes() && call(id::FadedIn).yes() && alive(me);
}
Penalty penalty{};
void runTick() noexcept {
    auto& cfg=host->config;
    U32 setting=cfg.get_choice(cfg.ctx,options.mode);
    if (setting>Observe) { focus::stop();penalty.reset();if (state.player.valid()) state={};return; }
    bool mission=false;
    if (!allowScene(mission)) {
        focus::stop();
        penalty.reset();
        if (state.observation.size) log("Observe interrupted. No final comparison.");
        if (state.player.valid()) state={};
        return;
    }
    auto me=call(id::Player);
    if (!me.ok || !me.value.valid() || !ped(id::Exists,me.value).yes()) {
        focus::stop();penalty.reset();state={};return;
    }
    focus::update(cfg.get_choice(cfg.ctx,options.focusMode),me.value);
    if (cfg.get_bool(cfg.ctx,options.damage)) penalty.update(me.value);
    else penalty.reset();
    auto firing=ped(id::Shooting,me.value);
    if (!firing.ok) { state={}; return; }
    if (!(me.value==state.player) || setting!=state.mode || mission!=state.inMission) {
        if (state.observation.size) log("Observe interrupted. No final comparison.");
        state={}; state.player=me.value; state.mode=Mode(setting);state.inMission=mission;
    }
    const bool shot=state.shooting(me.value,firing.yes());
    float fallRange=setting==Observe ? 0.f : float(std::clamp<int64_t>(cfg.get_int(cfg.ctx,options.fall),0,25));
    if (fallRange==0 && (state.falls.busy() || state.falls.aimed.who.valid())) state.falls={};
    bool checks=setting!=Observe && cfg.get_bool(cfg.ctx,options.checks);
    const bool testing=checks && cfg.get_bool(cfg.ctx,options.radioTest);
    if (state.radio.enabled && (!checks || testing!=state.radio.testing))
        state.radio={};
    if (!fallRange && state.damage.target.who.valid()) state.damage={};
    if (!shot && !state.observation.size && fallRange==0 && !checks && !state.follow.busy()) {
        state.wasFiring=false;return;
    }
    auto timer=call(id::Clock);
    if (!timer.ok || timer.low()<state.lastClock) { state={}; return; }
    const U32 now=timer.low();
    state.lastClock=now;
    if (state.damage.target.who.valid() && now-state.damage.when>=250) {
        if (cfg.get_bool(cfg.ctx,options.debug) && playing(me.value)) {
            perf.activity|=Perf::Observe;
            state.damage.burst|=shot;
            state.damage.finish(me.value,now);
        } else state.damage={};
    }
    if (state.follow.due(now)) {
        if (cfg.get_bool(cfg.ctx,options.debug) && playing(me.value)) {
            perf.activity|=Perf::Observe;
            state.follow.emit(now);
        } else state.follow={};
    }
    if (setting==Observe) {perf.activity|=Perf::Observe;state.observation.sample(now);}
    if (checks && state.radio.due(now)) {
        if (!playing(me.value)) {
            state.radio={}; state.radio.pause(now);
            state.falls={}; state.noise={}; state.wasFiring=false;
            return;
        }
        perf.activity|=Perf::Crew;
        state.radio.scan(me.value,now,Mode(setting),setting==Preview || cfg.get_bool(cfg.ctx,options.debug),
            state,testing,cfg.get_bool(cfg.ctx,options.sites));
    }
    if (fallRange>0 && state.falls.busy() && now-state.falls.lastPoll>=100) {
        if (!playing(me.value)) {state.radio={};state.falls={};state.noise={};return;}
        perf.activity|=Perf::Fall;
        bool trace=setting==Preview || cfg.get_bool(cfg.ctx,options.debug);
        state.falls.poll(me.value,now,trace,[&](Pair victim,Position spot,U32 weapon) {
            react(me.value,now,spot,{fallRange,fallRange,true,Mode(setting)},weapon,trace,fallRange,victim);
        });
    }
    if (!state.pulse(now,shot)) {
        if (fallRange>0 && !shot && now-state.falls.lastAim>=100)
            state.falls.aim(me.value,now,checks,cfg.get_bool(cfg.ctx,options.sites));
        return;
    }
    perf.activity|=Perf::Shot;
    if (state.observation.size) { state.observation.extra=true; return; }
    bool verbose=setting==Preview || setting==Observe || cfg.get_bool(cfg.ctx,options.debug);
    if (!playing(me.value)) {
        state.radio={};
        state.falls={};
        state.noise={};
        if (verbose) log("Skipped shot during transition or failed play-state check.");
        return;
    }
    alignas(16) Cell weapon[4]{};
    if (!call(id::Weapon,{me.value.a,me.value.b,ptr(weapon),0,0}).ok || !U32(weapon[0])) {
        if (verbose) log("No current weapon ID.");
        if (setting==Preview) preview(now,"Stealth Rebalance | No current weapon ID");
        state.falls={};
        return;
    }
    U32 gun=U32(weapon[0]);
    // Ask about the weapon in hand, even if the locker holds two different builds.
    const auto quiet=ped(id::Silenced,me.value);
    Inventory inv{0};
    Fit fit=quiet.yes()?Fit::Suppressed:Fit::Plain;
    inv.reason="plain equipped";
    if (!quiet.ok) {
        inv.inv=ped(id::Inventory,me.value).low();
        fit=inv.check(ped(id::Model,me.value).value.a,gun);
    }
    if (verbose && fallRange>0) {
        state.damage.begin(state.falls.aimed,me.value,now,gun,fit);
    }
    if (fit==Fit::Unknown || (fit==Fit::Plain && setting!=Observe)) {
        if (verbose) {
            char msg[160];
            std::snprintf(msg,sizeof msg,"Skipped gun=%08X (%s).",gun,inv.reason);
            log(msg);
            if (setting==Preview || setting==Observe) {
                std::snprintf(msg,sizeof msg,"Stealth Rebalance | Skipped (%s)",inv.reason);
                preview(now,msg);
            }
        }
        state.falls.aimed={};
        return;
    }
    Position at=position(me.value);
    if (!at.valid()) return;
    if (setting==Observe) {
        auto& obs=state.observation;
        obs={}; obs.source=at;
        Crowd crowd;
        auto group=ped(id::Group,me.value),side=ped(id::Side,me.value);
        if (!group.ok || !side.ok || !crowd.fetch(me.value)) {
            log("Observe could not read nearby NPCs."); return;
        }
        bool sites=cfg.get_bool(cfg.ctx,options.sites);
        Hearing h{me.value,group.value,side.low(),sites,false};
        for (size_t i=0;i<crowd.size && obs.size<obs.group.size();++i) {
            auto who=crowd.list[i];
            auto e=h.inspect(who);
            if (e.accept() && idleListener(who,me.value,sites && siteModel(e.model))) obs.add(who,position(who));
        }
        obs.begin(now,gun,fit);
        return;
    }
    float first=float(std::clamp<int64_t>(cfg.get_int(cfg.ctx,options.single),4,30));
    float second=float(std::clamp<int64_t>(cfg.get_int(cfg.ctx,options.repeat),4,50));
    state.noise.shot(now,at,gun);
    Rules rules{first,state.noise.radius(first,second),state.noise.level>1,Mode(setting)};
    react(me.value,now,at,rules,gun,verbose,fallRange);
}
void tick(uintptr_t,U32 frame,double dt,bool ready) noexcept {
    if (!host->natives.on_script_thread()) return;
    if (!ready) {
        focus::stop();
        if (state.player.valid()) state={};
        return;
    }
    if (!host->config.get_bool(host->config.ctx,options.enabled)) {
        focus::stop();
        penalty.reset();
        if (state.player.valid()) state={};
        if (perf.enabled) stopPerf(0);
        return;
    }
    perf.begin();
    runTick();
    perf.end(frame,dt);
}
}

extern "C" __attribute__((visibility("default")))
bool pengvin_mod_entry(const pengvin_host_api_t* h,pengvin_mod_callbacks_t* cb) noexcept {
    using namespace echo;
    if (!h || !cb || h->abi_version!=PENGVIN_MOD_ABI_VERSION || h->size<sizeof(*h)
        || cb->size<sizeof(*cb) || !h->log || !h->natives.invoke || !h->natives.on_script_thread
        || !h->memory.read || !h->config.register_choice || !h->config.register_int || !h->config.register_bool
        || !h->config.get_choice || !h->config.get_int || !h->config.get_bool) return false;
    host=h;
    if (h->title_timestamp!=Build || h->title_image_size<=Activity || !h->title_base
        || h->title_base>UINTPTR_MAX-h->title_image_size) {
        log("Stealth Rebalance requires the 1.0.2.1 story build. Inactive.");
        return false;
    }
    if (!options.install() || !perf.install(h)) { log("Settings registration failed. Inactive."); return false; }
    state={};penalty={};
    if (!focus::install()) log("Focus filter unavailable. Keeping original highlights.");
    cb->tick=tick;
    cb->shutdown=[](uintptr_t ctx) noexcept {focus::stop();stopPerf(ctx);};
    log("Stealth Rebalance 1.2.2 ready. Focus, story missions and suppressor damage can be changed live.");
    return true;
}
