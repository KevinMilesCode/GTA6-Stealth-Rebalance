#pragma once
#include "parts.h"

namespace echo {
// Passive samples only. A turn or a closing distance cannot identify the stimulus.
struct Observation {
    struct Watch {
        Pair who{};
        Cell model=0;
        float distance=0,dx=0,dy=0,angle=0;
        bool turned=false,closer=false,seen=false;
        float facing() const {
            auto f=ped(id::Forward,who).position();
            float length=std::hypot(f.x,f.y);
            if (!f.valid() || length<0.1f) return -1;
            return std::acos(std::clamp((f.x*dx+f.y*dy)/length,-1.f,1.f))*57.29578f;
        }
    };
    std::array<Watch,8> group{};
    unsigned size=0;
    U32 start=0;
    bool firstDone=false,extra=false;
    Position source{};
    void add(Pair who,Position p) {
        if (size>=group.size() || !p.valid() || source.distance2(p)>1600.f) return;
        float dx=source.x-p.x,dy=source.y-p.y,len=std::hypot(dx,dy);
        auto key=ped(id::Model,who);
        if (len<0.5f || !key.ok || !key.value.a) return;
        Watch w{who,key.value.a,std::sqrt(source.distance2(p)),dx/len,dy/len};
        w.angle=w.facing();
        if (w.angle>=0) group[size++]=w;
    }
    void begin(U32 now,U32 gun,Fit fit) {
        start=now;
        char line[180];
        std::snprintf(line,sizeof line,"Observe t=%u gun=%08X %s subjects=%u within 40m, no AI tasks",
            now,gun,fit==Fit::Plain?"plain":"suppressed",size);
        log(line);
        std::snprintf(line,sizeof line,"Base AI | %s | Watching %u for 3s",fit==Fit::Plain?"Plain":"Suppressed",size);
        if (host->toast) host->toast(host->ctx,{reinterpret_cast<const uint8_t*>(line),std::strlen(line)},1800);
    }
    void sample(U32 now) {
        U32 elapsed=now-start;
        bool end=elapsed>=3000;
        if (!size || elapsed<(firstDone?3000u:1000u)) return;
        if (elapsed>4500 || !call(id::Loading).no() || !call(id::Cutscene).no()
                || !call(id::Switching).no() || !call(id::Camera).yes() || !call(id::FadedIn).yes()) {
            log("Observe interrupted. No final comparison.");
            *this={};return;
        }
        unsigned measured=0,turned=0,closer=0;
        char line[210];
        for (unsigned i=0;i<size;++i) {
            auto& w=group[i];
            if (ped(id::Exists,w.who).yes() && ped(id::IsPed,w.who).yes()
                && ped(id::Model,w.who).value.a==w.model && alive(w.who)) {
                auto p=position(w.who);
                float angle=w.facing();
                if (p.valid() && angle>=0) {
                    float dist=std::sqrt(source.distance2(p));
                    w.seen=true;
                    w.turned |= w.angle-angle>=30 && angle<=60;
                    w.closer |= w.distance-dist>=1.f;
                    std::snprintf(line,sizeof line,
                        "Observe t=%u +%ums NPC %u range %.1f -> %.1fm, angle to initial bearing %.0f -> %.0f deg",
                        start,elapsed,i+1,w.distance,dist,w.angle,angle);
                    log(line);
                }
            }
            measured+=w.seen; turned+=w.turned; closer+=w.closer;
        }
        firstDone=true;
        if (end) {
            std::snprintf(line,sizeof line,"Base AI | %u/%u tracked | %u turned, %u got closer%s",
                measured,size,turned,closer,extra?" | Multiple shots":"");
            log(line);
            if (host->toast) host->toast(host->ctx,{reinterpret_cast<const uint8_t*>(line),std::strlen(line)},4000);
            *this={};
        }
    }
};
}

namespace echo {
// Follow a small sample of requests without locking out subsequent shots.
// Only measure facing and approach. An existing patrol can produce either.
struct Follow {
    struct Sample {
        Pair npc{};
        Cell key=0;
        Position source{};
        U32 when=0;
        float distance=0,bearing=0;
        bool body=false,search=false,radio=false;
    };
    std::array<Sample,4> pending{};
    static float bearing(Pair who,Position p,Position source) {
        auto f=ped(id::Forward,who).position();
        float dx=source.x-p.x,dy=source.y-p.y,len=std::hypot(dx,dy)*std::hypot(f.x,f.y);
        if (!f.valid() || len<0.01f) return -1;
        return std::acos(std::clamp((dx*f.x+dy*f.y)/len,-1.f,1.f))*57.29578f;
    }
    Sample* add(Pair who,Cell key,Position p,Position source,U32 now,bool body) {
        Sample* slot=nullptr;
        for (auto& sample:pending) {
            if (sample.npc==who) {slot=&sample;break;}
            if (!slot && !sample.npc.valid()) slot=&sample;
        }
        if (!slot) return nullptr;
        *slot={who,key,source,now,std::sqrt(source.distance2(p)),bearing(who,p,source),body,false};
        return slot;
    }
    bool busy() const {
        for (auto& s:pending) if (s.npc.valid()) return true;
        return false;
    }
    bool due(U32 now) const {
        for (auto& s:pending) if (s.npc.valid() && now-s.when>=(s.search?1900u:950u)) return true;
        return false;
    }
    void emit(U32 now) {
        for (auto& s:pending) {
            U32 age=now-s.when;
            if (!s.npc.valid() || age<(s.search?1900u:950u)) continue;
            char line[230];
            const auto p=s.npc;
            bool valid=age<3300 && ped(id::Exists,p).yes() && ped(id::IsPed,p).yes()
                && ped(id::Model,p).value.a==s.key && alive(p);
            Position after=valid?position(p):Position{};
            if (after.valid()) {
                auto angle=bearing(p,after,s.source);
                std::snprintf(line,sizeof line,
                    "ResponseV1 t=%u +%ums %s %s model=%016llX distance_m=%.1f->%.1f angle_deg=%.0f->%.0f",
                    s.when,age,s.radio?"radio":s.body?"fall":"shot",s.search?"search":"turn",
                    static_cast<unsigned long long>(s.key),s.distance,std::sqrt(s.source.distance2(after)),s.bearing,angle);
            } else std::snprintf(line,sizeof line,"ResponseV1 t=%u +%ums unavailable",s.when,age);
            log(line);
            s={};
        }
    }
};
}
