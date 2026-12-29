#pragma once
#include "native.h"
#include <mutex>

namespace echo::focus {
enum Mode : U32 { VisibleOnly, Original, Hidden };

// The registry will prefer its saved choice. If upgrading from 1.1, import
// the old boolean as a starting value, without writing the user's config.
inline Mode legacy(FILE* file) {
    char line[256],value[16];
    Mode result=VisibleOnly;
    while (std::fgets(line,sizeof line,file)) {
        if (std::sscanf(line," focus_highlights = %15s",value)==1) {result=VisibleOnly;break;}
        if (std::sscanf(line," hide_focus_enemies = %15s",value)==1) {
            if (!std::strcmp(value,"true")) result=Hidden;
            if (!std::strcmp(value,"false")) result=Original;
        }
    }
    return result;
}
inline Mode initial(pengvin_utf8_t dir) {
    if (!dir.data || !dir.len || dir.len>3900) return VisibleOnly;
    char path[4096];
    std::snprintf(path,sizeof path,"%.*s/../.pengvin/config/short-echo.toml",
        int(dir.len),reinterpret_cast<const char*>(dir.data));
    FILE* file=std::fopen(path,"r");
    if (!file) return VisibleOnly;
    Mode result=legacy(file);
    std::fclose(file);
    return result;
}

// PengVIn checks this word before invoking the callback.
alignas(8) inline uint64_t gate=0;
constexpr unsigned Capacity=48, MaxRays=8;
struct Target {
    Cell key=0;
    Position at{};
    unsigned sample=0,age=0,missed=0;
    bool pending=false,visible=false;
};
struct Visibility {
    // The draw callback only exchanges snapshots. Never invoke game functions
    // while holding this lock. Entity addresses are opaque keys after submission.
    std::mutex lock;
    Target list[Capacity]{};
    unsigned count=0,cursor=0;
    Mode mode=Original;
    Pair player{};
    Position camera{};

    bool submit(Cell key,Position at) {
        std::lock_guard<std::mutex> guard(lock);
        if (mode!=VisibleOnly) return mode==Original;
        unsigned i=0;
        while (i<count && list[i].key!=key) ++i;
        if (i==Capacity) return false;
        if (i==count) list[count++]={key,at};
        auto& t=list[i];
        if (t.at.distance2(at)>.25f*.25f) t={key,at};
        t.pending=true;
        t.at=at;
        return t.visible;
    }
    void select(Mode next,Pair me) {
        std::lock_guard<std::mutex> guard(lock);
        if (mode==next && me==player) return;
        mode=next;player=me;count=cursor=0;camera={};
        __atomic_store_n(&gate,next==Original ? 0u : 1u,__ATOMIC_RELEASE);
    }
};
inline Visibility queue;

constexpr Cell CameraPos=0x13D4BE90ACAD1FDAULL, InView=0x05D67639D16BE4A0ULL;
constexpr Cell Probe=0x5CE1AA79C886F927ULL, ResultId=0xAEF704E212175383ULL;

// Aim at the chest, head, either shoulder and legs in turn. Keep using a
// successful sample. A clear ray into empty air above a crouching guard
// must never count, so require the first collision to be the matching ped.
inline bool exposed(Pair me,Position camera,Target& t) {
    constexpr float heights[]={.34f,.72f,.37f,.37f,-.48f};
    Position to=t.at;
    to.z+=heights[t.sample];
    if (t.sample==2 || t.sample==3) {
        float dx=to.x-camera.x,dy=to.y-camera.y;
        float side=(t.sample==2 ? .21f : -.21f)/std::max(.01f,std::sqrt(dx*dx+dy*dy));
        to.x-=dy*side;to.y+=dx*side;
    }
    Pair a=camera.cells(),b=to.cells();
    auto token=call(Probe,{a.a,a.b,b.a,b.b,UINT32_MAX,me.a,me.b,7});
    if (!token.ok || !token.low() || token.low()>INT32_MAX) return false;
    alignas(16) Pair hit{},end{},normal{},who{};
    auto result=call(ResultId,{token.low(),ptr(&hit),ptr(&end),ptr(&normal),ptr(&who),0});
    if (!result.ok || result.low()!=2 || !(hit.a&255) || !who.valid() || who==me
        || !ped(id::IsPed,who).yes()) return false;
    Position actual=position(who);
    return actual.valid() && actual.distance2(t.at)<.30f*.30f;
}
inline void stop() { queue.select(Original,{}); }
inline void update(U32 setting,Pair me) {
    auto& q=queue;
    if (setting!=VisibleOnly) {
        q.select(setting==Hidden ? Hidden : Original,me);
        return;
    }
    q.select(VisibleOnly,me);
    Target batch[Capacity];
    unsigned n=0;
    bool requested=false;
    {
        std::lock_guard<std::mutex> guard(q.lock);
        for (unsigned i=0;i<q.count;++i) {
            // Focus and the script tick can skip past each other. Preserve a
            // recent result across a gap, without probing unrequested targets.
            auto& item=q.list[i];
            if (item.pending) {item.missed=0;requested=true;}
            else if (++item.missed>3) continue;
            batch[n]=item;
            q.list[n]=batch[n];
            q.list[n++].pending=false;
        }
        q.count=n;
    }
    if (!requested) return;
    perf.activity|=Perf::Focus;
    Position camera=call(CameraPos).position();
    bool moved=q.camera.distance2(camera)>.25f*.25f;
    q.camera=camera;
    unsigned rays=0;
    for (unsigned i=0;i<n;++i) {
        auto& t=batch[(i+q.cursor)%n];
        if (moved || ++t.age>5) t.visible=false;
        if (!t.pending || !camera.valid() || rays>=MaxRays) continue;
        if (!t.visible) {
            auto p=t.at.cells();
            if (!call(InView,{p.a,p.b,0x3F800000u}).yes()) continue; // radius 1 m
        }
        ++rays;
        t.visible=exposed(me,camera,t);
        t.age=0;
        if (!t.visible) t.sample=(t.sample+1)%5;
    }
    q.cursor=(q.cursor+MaxRays)%n;
    std::lock_guard<std::mutex> guard(q.lock);
    for (unsigned i=0;i<n;++i) {
        auto& t=q.list[i];
        if (t.at.distance2(batch[i].at)>.25f*.25f) continue;
        t.visible=batch[i].visible;
        t.sample=batch[i].sample;
        t.age=batch[i].age;
    }
}

// Focus packs a sector-local position at entity + 0x70. The last word
// contains signed X and Y sectors, as in PengVIn's planar_mirror.rs.
inline bool visible(Cell key) {
    struct Packed { Position local;int16_t sx,sy; } point{};
    static_assert(sizeof(Packed)==16);
    if (!read(key+0x70,&point,sizeof point)) return false;
    Position p=point.local;
    p.x+=32.f*point.sx;p.y+=32.f*point.sy;
    return p.valid() && queue.submit(key,p);
}

inline void filter(uintptr_t,pengvin_regs_t* r) noexcept {
    if (!r || !r->rdx || r->rcx<0x10000 || r->rcx>UINTPTR_MAX-0x80 || (r->r9&255)) return;
    uint8_t kind=0;
    if (!read(r->rcx+0x30,&kind,1) || kind!=3) return;
    float mask[6];
    if (!read(r->rdx,mask,sizeof mask)) return;
    if (mask[1]!=0 || mask[3]!=0 || mask[4]!=0 || mask[5]!=0) return;
    // Normal scan uses red. Aimed Focus uses brightness. Visible weak points can render separately.
    if (!(mask[0]>=0 && mask[0]<=.75f && mask[2]>=0 && mask[2]<=.35f)) return;
    if ((!mask[0] && !mask[2]) || visible(r->rcx)) return;
    alignas(16) static constexpr float clear[8]={};
    r->rdx=ptr(clear);
}
inline bool install() noexcept {
    stop();
    const auto& hooks=host->hooks;
    return hooks.stage_call && hooks.stage_call(hooks.ctx,host->title_base+0x027FFF1D,
        host->title_base+0x032A86A0,filter,nullptr,0,&gate,false);
}
}
