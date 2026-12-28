#pragma once
#include "native.h"

namespace echo {
// A schedule belongs to a local crew and starts before a casualty. All clocks are game milliseconds.
struct Checkins {
    static constexpr float TestRadius=60.f;
    struct Guard {
        Pair who{};
        Cell model=0;
        Position post{},here{};
        U32 since=0;
        bool falling=false,down=false,dead=false,gone=false,missed=false,reported=false;
        bool present() const {return who.valid() && !falling && !down && !gone;}
    };
    struct Team {
        Tier tier=Tier::None;
        unsigned family=0;
        U32 side=0,inside=0;
        Pair group{};
        Position anchor{};
        std::array<Guard,12> members{};
        U32 seed=0,scheduled=0,wait=0,highStart=0;
        bool active=false,quick=false,high=false,following=false;
        bool test() const {return tier==Tier::Test;}
        const char* label() const {
            switch(tier) {
                case Tier::Organized:return "Organized";
                case Tier::Private:return "Private";
                case Tier::Estate:return "Estate";
                case Tier::Elite:return "Elite";
                case Tier::Test:return "Radio test";
                default:return "Unknown";
            }
        }
        U32 roll(U32 low,U32 highBound) {
            seed=1664525u*seed+1013904223u;
            return low+seed%(highBound-low+1);
        }
        U32 interval() {
            switch(tier) {
                case Tier::Organized:return roll(300,480)*1000;
                case Tier::Private:return roll(240,360)*1000;
                case Tier::Estate:return roll(180,300)*1000;
                case Tier::Elite:return roll(120,180)*1000;
                default:return 0;
            }
        }
        U32 left(U32 now) const {
            return now-scheduled<wait ? wait-(now-scheduled) : 0;
        }
        void plan(U32 now,U32 delay) {scheduled=now;wait=delay;}
        bool matches(Role role,U32 faction,Pair squad,U32 interior,Position at) const {
            if (role.tier!=tier || side!=faction || !(group==squad)) return false;
            if (squad.valid()) return at.distance2(anchor)<=90.f*90.f;
            // For ambient NPCs without a squad, require the same role family and interior.
            return family==role.family && inside==interior && at.distance2(anchor)<=40.f*40.f
                && std::abs(at.z-anchor.z)<=6;
        }
        void message(const char* event,U32 now,Mode mode,bool verbose,unsigned count=UINT32_MAX) const {
            if (!verbose && !test()) return;
            char line[200],detail[48]{};
            if (test() && count==UINT32_MAX) {
                unsigned ready=0;
                for (auto& g:members) ready+=g.present();
                std::snprintf(detail,sizeof detail," | %u nearby",ready);
            } else if (count!=UINT32_MAX)
                std::snprintf(detail,sizeof detail," | %u %s",count,mode==Preview?"would search":count==1?"request":"requests");
            if (test()) std::snprintf(line,sizeof line,"Check-in | %s | %s%s",label(),event,detail);
            else std::snprintf(line,sizeof line,"Check-in | %s | %s | next %us%s",
                label(),event,(left(now)+999)/1000,detail);
            if (verbose) {
                char record[240];
                std::snprintf(record,sizeof record,"%s | t=%u",line,now);
                log(record);
            }
            if ((mode==Preview || test()) && host->toast)
                host->toast(host->ctx,{reinterpret_cast<const uint8_t*>(line),std::strlen(line)},3500);
        }
    };
    std::array<Team,8> teams{};
    IgnoreList ignored{};
    Crowd incoming{};
    size_t nextTeam=0,nextNpc=0;
    bool pending=false;
    U32 last=0;
    bool enabled=false,sampled=false,testing=false,waiting=false;
    // Count recruitment results without making extra game calls. Never log every tick.
    std::array<unsigned,Hearing::Count> results{};
    U32 lastReport=0;
    void report(U32 now) {
        char line[512];
        int n=std::snprintf(line,sizeof line,"RadioV1 t=%u slots=%zu",now,incoming.size);
        for (unsigned i=0;i<results.size() && n>0 && size_t(n)<sizeof line;++i)
            if (results[i]) n+=std::snprintf(line+n,sizeof line-size_t(n)," %s=%u",Hearing::reason[i],results[i]);
        log(line);lastReport=now;
    }
    bool due(U32 now) const {return pending || !sampled || now-last>=1000;}
    void pause(U32 now) {sampled=true;last=now;enabled=false;}
    Team* owner(Pair who) {
        for (auto& t:teams) if (t.tier!=Tier::None)
            for (auto& g:t.members) if (g.who==who && !g.gone) return &t;
        return nullptr;
    }
    // Optional evidence for a snap shot. Never start or accelerate a radio check here.
    bool recentlyStanding(Pair who,Cell model,U32 now) const {
        if (!enabled || now-last>1200) return false;
        for (const auto& t:teams) if (t.tier!=Tier::None)
            for (const auto& g:t.members)
                if (g.who==who && g.model==model && g.present()) return true;
        return false;
    }
    bool alert(Pair who,U32 now) {
        Team* t=owner(who);
        return t && t->active && (t->following || (t->high && now-t->highStart<90000));
    }
    void heard(Pair who,U32 now,Mode mode,bool verbose) {
        Team* t=owner(who);
        if (!t || t->test() || !t->active || t->quick || t->following) return;
        t->quick=true;
        t->plan(now,std::min(t->left(now),t->interval()/3));
        t->message("Noise heard",now,mode,verbose);
    }

    struct Context {Pair me,group;U32 side;Position player;bool sites;};
    // Only the opt-in test combines different gang, dealer and guard models. No shared squad required.
    static Hearing::Skip screenMember(Pair p,Cell model,const Context& ctx,U32* faction=nullptr) {
        Hearing h{ctx.me,ctx.group,ctx.side,ctx.sites,true};
        Hearing::Entry e{p,model};
        auto skip=h.screen(e,false,true,faction);
        if (skip!=Hearing::Pass) return skip;
        return pedestrian(p,ctx.sites)?Hearing::Pass:Hearing::Vehicle;
    }
    // Site guards must pass the same affiliation and story checks as test members.
    static bool identify(Pair p,Role role,const Context& ctx,Pair& squad,U32& side,U32& room) {
        // Caller has already checked existence, entity type and model on this tick.
        if (!role.key || screenMember(p,role.key,ctx,&side)!=Hearing::Pass || !side) return false;
        auto group=ped(id::Group,p);
        if (!group.ok) return false;
        squad=group.value;
        room=0;
        if (!squad.valid()) {
            auto interior=ped(id::Interior,p);
            if (!interior.ok) return false;
            room=interior.low();
        }
        return true;
    }
    void recruit(Pair p,const Context& ctx,U32 now) {
        if (!p.valid() || p==ctx.me || owner(p) || ignored.contains(p,now)) return;
        if (!ped(id::Exists,p).yes() || !ped(id::IsPed,p).yes()) return;
        auto key=ped(id::Model,p);
        if (!key.ok || !key.value.a) return;
        if (testing) {
            auto& t=teams[0];
            if (!listener(key.value.a,true)) {++results[Hearing::Unknown];ignored.remember(p,now);return;}
            auto at=position(p);
            if (!at.valid()) {++results[Hearing::NoPoint];return;}
            if (ctx.player.distance2(at)>TestRadius*TestRadius) {++results[Hearing::Outside];return;}
            if (!alive(p) || !ped(id::Ragdoll,p).no()) {++results[Hearing::Down];return;}
            auto result=screenMember(p,key.value.a,ctx);
            ++results[result];
            if (result!=Hearing::Pass) return;
            for (auto& g:t.members) if (!g.who.valid()) {
                if (t.tier==Tier::None) {t.tier=Tier::Test;t.anchor=at;}
                g={p,key.value.a,at,at};
                break;
            }
            return;
        }
        auto role=roleOf(key.value.a);
        if (role.tier==Tier::None) {
            if (!listener(key.value.a,true)) ignored.remember(p,now);
            return;
        }
        if (!alive(p) || !ped(id::Ragdoll,p).no()) return;
        Pair squad{};U32 side=0,inside=0;
        if (!identify(p,role,ctx,squad,side,inside)) return;
        auto at=position(p);
        if (!at.valid() || ctx.player.distance2(at)>110.f*110.f) return;
        Team* slot=nullptr;
        for (auto& t:teams) {
            if (t.tier==Tier::None) {if (!slot) slot=&t;continue;}
            if (t.matches(role,side,squad,inside,at)) {slot=&t;break;}
        }
        if (!slot) return;
        if (slot->tier==Tier::None) {
            slot->tier=role.tier;slot->family=role.family;slot->side=side;slot->group=squad;
            slot->inside=inside;slot->anchor=at;
            slot->seed=now ^ U32(p.a) ^ U32(p.b>>16) ^ U32(role.key);
        }
        for (auto& g:slot->members) if (!g.who.valid()) {
            g={p,role.key,at,at};
            return;
        }
    }
    static void refresh(Team& t,Guard& g,const Context& ctx,U32 now) {
        const auto p=g.who;
        if (!p.valid() || g.gone) return;
        if (!ped(id::Exists,p).yes() || !ped(id::IsPed,p).yes() || ped(id::Model,p).value.a!=g.model) {
            // Only an already confirmed death can outlive streaming of the entity.
            if (g.dead && !g.reported) g.gone=true;
            else g={};
            return;
        }
        Position at=position(p);
        auto dying=call(id::Dying,{p.a,p.b,1}),rag=ped(id::Ragdoll,p);
        const float limit=t.test()?TestRadius:125.f;
        if (!at.valid() || !dying.ok || !rag.ok || ctx.player.distance2(at)>limit*limit) { g={};return; }
        g.here=at;
        if (dying.yes() || rag.yes()) {
            if (!t.active) {g={};return;}
            if (!g.falling) {g.since=now;g.falling=true;}
            g.dead=dying.yes();
            // A stray stumble never counts. A sustained ragdoll can also miss a call.
            g.down=g.down || g.dead || now-g.since>=5000 || (now-g.since>=2000 && ped(id::Knocked,p).yes());
            return;
        }
        if (t.test()) {
            if (screenMember(p,g.model,ctx)!=Hearing::Pass) {g={};return;}
        } else {
            Pair squad{};U32 side=0,room=0;
            Role role=roleOf(g.model);
            if (!identify(p,role,ctx,squad,side,room) || !t.matches(role,side,squad,room,at)) {g={};return;}
        }
        // Recovery cancels this person's missed reply. Remember their last standing location.
        g={p,g.model,at,at};
    }
    static bool sees(const Guard& witness,const Guard& victim,Pair me,unsigned& rays,bool test) {
        if (!witness.present() || victim.gone || !rays) return false;
        auto a=witness.here,b=victim.here;
        float dx=b.x-a.x,dy=b.y-a.y;
        if (a.distance2(b)>144 || std::abs(a.z-b.z)>4) return false;
        auto f=ped(id::Forward,witness.who).position();
        float len=std::hypot(dx,dy)*std::hypot(f.x,f.y);
        if (!f.valid() || len<0.01f || f.x*dx+f.y*dy<0.642788f*len) return false;
        if (!idleListener(witness.who,me,test) || !ped(id::Visible,victim.who).yes()) return false;
        --rays;
        auto p=witness.who,q=victim.who;
        return call(id::ClearLos,{p.a,p.b,q.a,q.b,1,0}).yes();
    }
    template<class State> static unsigned dispatch(Team& t,Pair me,U32 now,Position where,bool all,Mode mode,
                                                    bool verbose,State& state) {
        std::array<Guard*,12> eligible{};
        size_t n=0;
        Order want=mode==TurnOnly ? Look : Search;
        for (auto& g:t.members)
            if (g.present() && !state.blocked(g.who,now,want) && idleListener(g.who,me,true)) eligible[n++]=&g;
        if (n>1) {
            auto nearest=std::min_element(eligible.begin(),eligible.begin()+n,[where](Guard* a,Guard* b) {
                return a->here.distance2(where)<b->here.distance2(where);
            });
            std::iter_swap(eligible.begin(),nearest);
        }
        unsigned issued=0;
        for (size_t i=0;i<n;++i) {
            Pair who=eligible[i]->who;
            auto* sample=t.test() && verbose && mode!=Preview ?
                state.follow.add(who,eligible[i]->model,eligible[i]->here,where,now,false) : nullptr;
            Order task=mode==Preview ? want : issue(who,where,want);
            if (sample) {
                if (task==Nothing) *sample={};
                else {sample->radio=true;sample->search=task==Search;}
            }
            if (task==Nothing) continue;
            state.remember(who,now,task);
            ++issued;
            if (!all) break;
        }
        return issued;
    }
    template<class State> static void update(Team& t,Pair me,U32 now,Mode mode,bool verbose,State& state,unsigned& rays) {
        if (t.tier==Tier::None) return;
        unsigned present=0,missing=0,total=0;
        Guard *first=nullptr,*seen=nullptr;
        bool repeated=false;
        for (auto& g:t.members) if (g.who.valid()) {
            ++total;
            if (g.present()) ++present;
            if (!g.down || g.reported) continue;
            ++missing;
            if (!first || g.missed) first=&g;
            repeated |= g.missed;
            if (!seen && (t.test() || now-g.since>=1000) && !g.gone && ped(id::InAir,g.who).no()) {
                for (auto& other:t.members) if (sees(other,g,me,rays,t.test())) {seen=&g;break;}
            }
        }
        if (!total) {t={};return;}
        if (total==1 && present==1 && !t.high && !t.following) t.active=false;
        if (!t.active) {
            if (present<2) return;
            t.active=true;t.quick=false;
            // The first call may be partway through an ongoing shift.
            if (!t.test()) {
                U32 period=t.interval();
                t.plan(now,t.roll(1,period/1000)*1000);
            }
            t.message("On duty",now,mode,verbose);
            return;
        }
        if (t.high && now-t.highStart>=90000) t.high=false;
        if (!present) return;
        if (t.following && !repeated) {
            t.following=false;
            if (!missing) {
                t.plan(now,t.interval());t.quick=false;
                t.message("Reply received",now,mode,verbose);
                return;
            }
        }
        // In test mode a new absence causes a call on this scan. Only a retry has to wait.
        if (t.test()) {
            if (!missing || (!seen && repeated && missing==1 && t.left(now))) return;
            // A test call can otherwise take the only listener before an impact lands.
            // Defer at most one scan. Sight and real crew schedules stay independent.
            if (!seen && !repeated && missing==1 && state.falls.settling(first->who,now)) return;
        } else if (!seen && t.left(now)) return;
        if (!missing) {
            t.quick=t.high;
            t.plan(now,t.interval()/(t.high?3:1));
            t.message("All answered",now,mode,verbose);
            return;
        }
        if (!seen && !repeated && missing==1 && !t.high) {
            first->missed=true;
            t.following=true;
            t.plan(now,t.test()?5000:t.interval()/6);
            unsigned sent=dispatch(t,me,now,first->post,false,mode,verbose,state);
            t.message("Missed reply",now,mode,verbose,sent);
            return;
        }
        Position target=seen ? seen->here : first->post;
        t.following=false;t.quick=true;t.high=true;t.highStart=now;
        t.plan(now,t.interval()/3);
        for (auto& g:t.members) if (g.down) {
            g.reported=true;g.missed=false;
            if (g.gone) g={};
        }
        unsigned sent=dispatch(t,me,now,target,true,mode,verbose,state);
        const char* reason=seen ? "High alert - body seen" : missing>1 ? "High alert - multiple missing" :
            repeated ? "High alert - no reply" : "High alert - new absence";
        t.message(reason,now,mode,verbose,sent);
    }
    template<class State> void scan(Pair me,U32 now,Mode mode,bool verbose,State& state,bool test,bool sites) {
        if (sampled && now-last>10000) *this={};
        testing=test;
        const bool start=!pending;
        if (start) {
            pause(now);
            nextTeam=nextNpc=0;
            incoming.size=0;
            if (testing) results={};
        }
        auto model=ped(id::Model,me),group=ped(id::Group,me),side=ped(id::Side,me);
        Context ctx{me,group.value,side.low(),position(me),sites};
        if (!model.ok || (model.value.a!=Jason && model.value.a!=Lucia) || !ctx.player.valid()
            || !group.ok || !side.ok || (start && !incoming.fetch(me))) {
            teams={};pending=false;enabled=false;return;
        }
        enabled=true;
        // The shooter list can omit a whole site. Include a recognized aim target and
        // its neighbours in the test, even when body-fall reactions are disabled.
        if (testing && start) {
            Pair aim=Falls::target();
            if (aim.valid() && !(aim==me) && ped(id::Exists,aim).yes() && ped(id::IsPed,aim).yes()
                && listener(ped(id::Model,aim).value.a,true)) {
                Crowd nearby;
                nearby.fetch(aim);
                Crowd merged;
                merged.list[merged.size++]=aim;
                merged.merge(nearby);
                merged.merge(incoming);
                incoming=merged;
            }
        }
        unsigned rays=12;
        // Bound work per tick. Refresh a whole team together so decisions use fresh positions.
        // Only copied references survive to the next tick, never the native array pointer.
        unsigned begin=perf.calls;
        while (nextTeam<teams.size()) {
            auto& t=teams[nextTeam];
            if (t.tier!=Tier::None && perf.calls-begin>=48) break;
            ++nextTeam;
            if (t.tier==Tier::None) continue;
            if (!t.test() && ctx.player.distance2(t.anchor)>125.f*125.f) {t={};continue;}
            for (auto& g:t.members) refresh(t,g,ctx,now);
            if (std::none_of(t.members.begin(),t.members.end(),[](const Guard& g) {
                return g.who.valid() && !g.dead && !g.gone;
            })) {t={};continue;}
            update(t,me,now,mode,verbose,state,rays);
        }
        if (nextTeam==teams.size()) {
            while (nextNpc<incoming.size && perf.calls-begin<60) {
                if (testing && std::all_of(teams[0].members.begin(),teams[0].members.end(),
                    [](const Guard& g){return g.who.valid();})) {nextNpc=incoming.size;break;}
                recruit(incoming.list[nextNpc++],ctx,now);
            }
            if (testing && nextNpc<incoming.size) {pending=true;return;}
            for (auto& t:teams) if (t.tier!=Tier::None && !t.active)
                update(t,me,now,mode,verbose,state,rays);
        }
        pending=nextTeam<teams.size() || nextNpc<incoming.size;
        if (testing && !pending) {
            const bool needsCrew=!teams[0].active;
            if (verbose && (!lastReport || needsCrew!=waiting || (needsCrew && now-lastReport>=10000)))
                report(now);
            if (needsCrew && !waiting) {
                Team status=teams[0];
                status.tier=Tier::Test;
                status.message("Need 2 gang members or guards",now,mode,verbose);
            }
            waiting=needsCrew;
        }
    }
};
}
