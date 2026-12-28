#pragma once
#include "native.h"

namespace echo {
// No damage flags are cleared. A prior player hit can remain flagged long after the event.
struct BodySample {
    Pair who{};
    Cell model=0;
    U32 when=0;
    int32_t hp=0;
    bool hit=false, down=false, dying=false;
    bool readAt(Pair p,Pair me,U32 now,Cell key) {
        auto h=ped(id::Health,p);
        auto by=call(id::Damaged,{p.a,p.b,me.a,me.b,1,0});
        auto dying=call(id::Dying,{p.a,p.b,1});
        auto rag=ped(id::Ragdoll,p);
        if (!h.ok || !dying.ok || !rag.ok) return false;
        *this={p,key,now,int32_t(h.low()),by.yes(),dying.yes() || rag.yes(),dying.yes()};
        return true;
    }
};

struct Falls {
    enum Proof {None,Damage,Kill,AimHealth,AimDeath};
    static constexpr const char* evidence[]={"none","player_damage","death_record","target_health","target_death"};
    static constexpr U32 LinkTime=950,Settle=350,MaxWait=5000;
    struct Watch {
        BodySample before{};
        U32 shot=0, gun=0, fell=0;
        bool focus=false,standing=false,down=false;
        Proof proof=None;
        const char* waiting="no_hit";
        Position first{},rest{};
        unsigned stable=0;
        // Dead peds can keep the airborne flag for seconds after impact.
        // Accept a sustained stop only after a measured drop, never at the
        // start of a ragdoll or while a body is still sliding.
        bool settled(Pair p,U32 now) {
            auto pos=position(p);
            if (!pos.valid()) {stable=0;return false;}
            if (!first.valid()) first=pos;
            if (first.z-pos.z<.35f || !rest.valid() || rest.distance2(pos)>.09f*.09f) {
                rest=pos;stable=0;return false;
            }
            return ++stable>=2 && now-fell>=650;
        }
        void trace(U32 now,const char* status) const {
            char line[256];
            std::snprintf(line,sizeof line,
                "FallV1 t=%u shot=%u model=%016llX focus=%u standing=%u proof=%s status=%s",
                now,shot,static_cast<unsigned long long>(before.model),unsigned(focus),unsigned(standing),
                evidence[proof],status);
            log(line);
        }
        void finish(U32 now,bool verbose,const char* reason) {
            if (verbose && (focus || down || proof!=None)) trace(now,reason);
            *this={};
        }
    };
    struct Done { Pair who{}; U32 when=0; };
    std::array<Watch,16> pending{};
    std::array<Done,24> used{};
    size_t cursor=0;
    BodySample aimed{};
    U32 lastAim=0,lastPoll=0;
    unsigned count() const {
        unsigned n=0;
        for (const auto& w:pending) n+=w.before.who.valid();
        return n;
    }
    unsigned failures=0;
    bool busy() const {
        for (const auto& w:pending) if (w.before.who.valid()) return true;
        return false;
    }
    bool settling(Pair who,U32 now) const {
        for (const auto& w:pending)
            if (w.before.who==who && (w.focus || w.down) && now-w.shot<=LinkTime) return true;
        return false;
    }
    static Pair target() {
        auto index=call(id::PlayerIndex);
        if (!index.ok || index.low()==UINT32_MAX) return {};
        for (auto native:{id::FreeAim,id::LockOn}) {
            alignas(16) Pair p{};
            if (call(native,{index.low(),ptr(&p)}).yes() && p.valid()) return p;
        }
        return {};
    }
    // A recent aim sample catches hits that are already applied on the shooting frame.
    void aim(Pair me,U32 now,bool radio,bool sites) {
        if (now-lastAim<100) return;
        lastAim=now;
        perf.activity|=Perf::Aim;
        Pair p=target();
        if (!p.valid() || p==me || !ped(id::Exists,p).yes() || !ped(id::IsPed,p).yes()) return;
        auto key=ped(id::Model,p);
        if (!key.ok || !key.value.a || (!listener(key.value.a,radio) && (!sites || !ped(id::Human,p).yes()))) return;
        BodySample s;
        if (s.readAt(p,me,now,key.value.a) && !s.down) aimed=s;
    }
    // A body already down at discovery needs a fresh, matching death record.
    // For a target seen standing, a new collapse can precede the game's damage flag.
    static bool deathRecord(Watch& w,Pair me,const BodySample& s) {
        auto killer=ped(id::DeathSource,s.who);
        auto time=ped(id::DeathTime,s.who),cause=ped(id::DeathCause,s.who);
        if (killer.ok && killer.value.valid() && !(killer.value==me)) {
            w.waiting="other_source";return false;
        }
        if (cause.ok && cause.low() && cause.low()!=w.gun) {
            w.waiting="different_weapon";return false;
        }
        bool fresh=time.ok && time.low() && time.low()<=s.when &&
            (time.low()>=w.shot ? time.low()-w.shot<=LinkTime : w.shot-time.low()<=120);
        if (fresh && killer.ok && killer.value==me && cause.ok && cause.low()==w.gun) {
            w.proof=Kill;return true;
        }
        if (!w.standing) {w.waiting="no_fresh_death";return false;}
        if (w.proof!=None) return true;
        if (w.focus && s.dying) {
            if (time.ok && time.low() && !fresh) {w.waiting="stale_death";return false;}
            w.proof=AimDeath;return true;
        }
        w.waiting="no_attribution";return false;
    }
    static void assess(Watch& w,Pair me,const BodySample& s) {
        if (w.down) return;
        const auto& prior=w.before;
        if (w.proof==None && w.standing && s.when-w.shot<=LinkTime) {
            if (s.hit && (!prior.hit || s.hp<prior.hp)) w.proof=Damage;
            else if (w.focus && !prior.down && s.hp<prior.hp) w.proof=AimHealth;
            if (w.proof!=None) w.waiting="no_collapse";
        }
        if (!s.down) return;
        if (s.dying && w.proof!=Damage && !deathRecord(w,me,s)) return;
        if (w.proof==None) {w.waiting="unconfirmed_ragdoll";return;}
        w.down=true;w.fell=s.when;w.waiting="settling";
    }
    void add(Pair p,Cell model,Pair me,U32 now,U32 gun,bool site,bool focus,bool verbose,bool stood=false) {
        for (auto& d:used) if (d.who==p && now-d.when<5000) return;
        Watch *slot=nullptr,*spare=nullptr;
        for (auto& w:pending) {
            if (w.before.who==p && w.before.model==model) {
                if (w.down || w.shot==now) return;
                slot=&w;break;
            }
            if (!slot && !w.before.who.valid()) slot=&w;
            if (!w.focus && w.proof==None && !w.down) spare=&w;
        }
        if (!slot && focus) slot=spare;
        if (!slot) {++failures;return;}
        BodySample s;
        if (!s.readAt(p,me,now,model)) {++failures;return;}
        const bool tracked=aimed.who==p && aimed.model==model && now-aimed.when<=300;
        const bool same=slot->before.who==p && slot->before.model==model;
        if (same && slot->proof!=None) {
            assess(*slot,me,s);
            if (slot->down || !focus) return;
        }
        if (!s.down && !pedestrian(p,site)) {++failures;return;}
        Watch w{tracked ? aimed : s,now,gun,0,focus || tracked,tracked || !s.down || stood};
        if (same && now-slot->shot<=LinkTime && !tracked && !slot->before.down) {
            w.before=slot->before;w.standing=true;
        }
        assess(w,me,s);
        // Keep an early death around long enough to read attribution on a later tick.
        if (s.down && w.proof==None && !w.focus && !w.standing) return;
        if (verbose && w.focus) w.trace(now,w.waiting);
        *slot=w;
    }
    template<typename Emit> void poll(Pair me,U32 now,bool verbose,Emit emit) {
        if (now-lastPoll<100) return;
        lastPoll=now;
        for (auto& w:pending) {
            const Pair p=w.before.who;
            if (!p.valid()) continue;
            if (now-w.shot>MaxWait || (w.proof==None && now-w.shot>LinkTime)) {
                w.finish(now,verbose,w.waiting);continue;
            }
            if (!ped(id::Exists,p).yes() || !ped(id::IsPed,p).yes() ||
                ped(id::Model,p).value.a!=w.before.model) {w.finish(now,verbose,"lost");continue;}
            BodySample s;
            if (!s.readAt(p,me,now,w.before.model)) {w.waiting="unreadable";continue;}
            assess(w,me,s);
            if (!w.down) continue;
            bool stopped=s.down && w.settled(p,now);
            if (now-w.fell<Settle) continue;
            // A survivor can switch to a wounded animation just after
            // impact. A full drop followed by recovery still made a noise.
            if (!s.down && (now-w.fell<550 || !w.first.valid() || !w.rest.valid()
                || w.first.z-w.rest.z<.60f)) {w.finish(now,verbose,"recovered");continue;}
            // Ground contact is inferred. Wait for a sustained collapse and no airborne flag.
            auto air=ped(id::InAir,p);
            if (!air.ok || (air.yes() && !stopped)) {w.waiting=air.ok?"airborne":"ground_unknown";continue;}
            if (s.dying) {
                // A prior hit can still be flagged when another shooter finishes the victim.
                auto killer=ped(id::DeathSource,p);
                if (killer.ok && killer.value.valid() && !(killer.value==me)) {
                    w.finish(now,verbose,"other_source");continue;
                }
                if (w.proof==AimDeath || w.proof==AimHealth) {
                    auto cause=ped(id::DeathCause,p);
                    if (cause.ok && cause.low() && cause.low()!=w.gun) {
                        w.finish(now,verbose,"different_weapon");continue;
                    }
                }
            }
            auto spot=position(p);
            if (!spot.valid()) {w.waiting="bad_position";continue;}
            used[cursor++ % used.size()]={p,now};
            U32 gun=w.gun;
            w.finish(now,verbose,"landed");
            emit(p,spot,gun);
        }
    }
};
}
