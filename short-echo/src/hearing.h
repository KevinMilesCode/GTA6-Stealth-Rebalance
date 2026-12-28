#pragma once
#include "sites.h"
namespace echo {
// GTA can report an interior without a usable room key. Only positive evidence of
// a boundary reduces the radius. Neither facing nor a sight query affects hearing.
struct FallSpace {
    U32 interior=UINT32_MAX,room=0;
    static FallSpace at(Pair p) {
        auto place=ped(id::Interior,p);
        if (!place.ok || place.low()==UINT32_MAX) return {};
        if (!place.low()) return {0,0}; // outdoors
        auto key=ped(id::Room,p);
        return {place.low(),key.ok && key.low()!=UINT32_MAX ? key.low() : 0};
    }
    bool separated(Pair listener) const {
        if (interior==UINT32_MAX) return false;
        auto other=at(listener);
        if (other.interior==UINT32_MAX) return false;
        if (interior!=other.interior) return true;
        return room && other.room && room!=other.room;
    }
};

// Counts are local to one sound. The headline 'scanned' is the number of array slots.
struct Hearing {
    enum Skip : unsigned { Pass, Empty, Self, Duplicate, Missing, NotPed, BadModel, Unknown, Population,
        Player, Animal, Party, Friendly, Partner, Cop, Story, Unavailable, NoPoint, Outside,
        Cooling, Down, Vehicle, Busy, Cap, Muffled, Count };
    static constexpr const char* reason[]={"ok","empty","self","duplicate","missing","notped","badmodel",
        "unknown","population","player","animal","party","friendly","partner","cop","story","unavailable",
        "position","range","cooldown","down","vehicle","busy","cap","muffled"};
    struct Entry {
        Pair ref{};
        Cell model=0;
        U32 pop=UINT32_MAX;
        Skip skip=Pass;
        bool expanded=false;
        bool accept() const {return skip==Pass && model;}
    };
    Pair me,group;
    U32 side;
    bool sites,radio;
    Pair partner{},team{};
    bool partnerRead=false,partnerOK=false;
    U32 focusSide=0;
    Entry focus{};
    unsigned counts[Count]{},extra=0,usable=0;
    float nearest=1e8f;
    Cell example=0;
    U32 examplePop=0;
    Skip exampleWhy=Pass;
    void record(const Entry& e,Skip why) {
        ++counts[why];
        if (e.accept()) {++usable;extra+=e.expanded;}
        if (e.model && (!example || (why==Population && exampleWhy!=Population))) {
            example=e.model;examplePop=e.pop;exampleWhy=why;
        }
    }
    Skip classify(Entry& e,bool victim=false) {
        Pair p=e.ref;
        if (!p.valid()) return Empty;
        if (p==me) return Self;
        auto exists=ped(id::Exists,p);
        if (!exists.ok) return Unavailable;
        if (exists.no()) return Missing;
        auto isPed=ped(id::IsPed,p);
        if (!isPed.ok) return Unavailable;
        if (isPed.no()) return NotPed;
        auto model=ped(id::Model,p);
        if (!model.ok || !model.value.a) return BadModel;
        e.model=model.value.a;
        return screen(e,victim,false);
    }
    // Hearing and crew membership share affiliation and mission checks.
    // Call only after checking existence, entity type and model on this tick.
    Skip screen(Entry& e,bool victim,bool roster,U32* faction=nullptr) {
        Pair p=e.ref;
        if (e.model==Jason || e.model==Lucia) return Partner;
        const bool known=listener(e.model,radio);
        if (roster && !known) return Unknown;
        auto pop=ped(id::Population,p);
        if (!pop.ok) return Unavailable;
        e.pop=pop.low();
        const bool ambient=e.pop>=1 && e.pop<=5;
        const bool site=sites && (roster || siteModel(e.model));
        // A character can be the source of a fall without being eligible for AI orders.
        // Unlisted listeners need a direct connection to the target.
        if (!known && (!sites || (!victim && !team.valid() && !focusSide))) return Unknown;
        if (!ambient && !(site && e.pop>=6 && e.pop<=8)) return Population;
        // Check affiliation before doing the expensive eligibility checks on bystanders.
        bool sameTeam=false;
        if (!known && !victim) {
            sameTeam=team.valid() && ped(id::Group,p).value==team;
            if (!sameTeam && (!focusSide || !call(id::Armed,{p.a,p.b,4}).yes())) return Unknown;
        }
        auto player=ped(id::IsPlayer,p),human=ped(id::Human,p);
        if (!player.ok || !human.ok) return Unavailable;
        if (player.yes()) return Player;
        if (!human.yes()) return Animal;
        if (group.valid()) {
            auto party=call(id::Member,{p.a,p.b,group.a,group.b,0});
            if (!party.ok) return Unavailable;
            if (party.yes()) return Party;
        }
        auto other=ped(id::Side,p);
        if (!other.ok) return Unavailable;
        if (side && other.low()==side) return Friendly;
        if (!known && !victim && !sameTeam && focusSide!=other.low()) return Unknown;
        if (!partnerRead) {
            auto result=call(id::Partner);
            partner=result.value;partnerOK=result.ok;partnerRead=true;
        }
        if (!partnerOK) return Unavailable;
        if (p==partner) return Partner;
        auto cop=ped(id::Cop,p);
        if (!cop.ok) return Unavailable;
        if (cop.yes()) return Cop;
        auto pc=ped(id::Persistent,p);
        if (!pc.ok) return Unavailable;
        if (pc.value.valid()) {
            auto name=ped(id::StoryHash,pc.value);
            if (!name.ok) return Unavailable;
            if (name.low()) return Story;
        }
        if (faction) *faction=other.low();
        if (victim && sites && site) {
            team=ped(id::Group,p).value;
            focusSide=other.low();
        }
        e.expanded=!ambient || !known;
        return Pass;
    }
    Entry inspect(Pair p,bool victim=false) {
        Entry result{p};
        result.skip=classify(result,victim);
        return result;
    }
    void explain(U32 now,bool body,unsigned slots,unsigned watches,unsigned trackingErrors,const char* source) const {
        char msg[960];
        int n=std::snprintf(msg,sizeof msg,
            "HearV2 t=%u sound=%s source=%s slots=%u candidates=%u expanded=%u nearest_m=%.1f "
            "watched=%u watch_failed=%u focus=%016llX/%u/%s sample=%016llX/%u/%s",
            now,body?"fall":"shot",source,slots,usable,extra,nearest<1e8f?std::sqrt(nearest):-1.f,
            watches,trackingErrors,static_cast<unsigned long long>(focus.model),focus.pop,
            focus.ref.valid()?reason[focus.skip]:"none",static_cast<unsigned long long>(example),
            examplePop,example?reason[exampleWhy]:"none");
        for (unsigned i=0;i<Count && n>0 && size_t(n)<sizeof msg;++i)
            if (counts[i]) n+=std::snprintf(msg+n,sizeof msg-size_t(n)," %s=%u",reason[i],counts[i]);
        log(msg);
    }
};
}
