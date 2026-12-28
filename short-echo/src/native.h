#pragma once
#include "performance.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include "catalog.h"
#include "roles.h"

namespace echo {
using Cell = uint64_t;
using U32 = uint32_t;
inline const pengvin_host_api_t *host = nullptr;

// ScriptHook VI NativeDB via ViceHook, adapted to PengVIn cells. See CREDITS.md.
namespace id {
constexpr Cell Partner = 0xDA47D31E9BE29968ULL, Cop = 0xCC532654BF7AE433ULL;
constexpr Cell Persistent = 0xC2AFEF69CD5E1C47ULL, StoryHash = 0xE14D40F7F7B2B95DULL;
constexpr Cell Armed = 0xF5C1568E3496F097ULL, InVehicle = 0xE2DA35F466854298ULL;
constexpr Cell Interior = 0xA89B909E4BE89767ULL, Knocked = 0x153112DE9E89808CULL;
constexpr Cell Room = 0x14AD5039F891B91FULL; // INTERIOR::GET_ROOM_KEY_FROM_ENTITY
constexpr Cell ClearLos = 0xD2DC5E5303200848ULL, Visible = 0x805BFB3500369134ULL;
constexpr Cell PlayerIndex = 0x26A8372BB81C7A4FULL, FreeAim = 0xF47CF152597E83EEULL;
constexpr Cell LockOn = 0x6637598F5199C222ULL, Health = 0x158C3F087DC97878ULL;
constexpr Cell Damaged = 0xEEBC537984918413ULL, DeathSource = 0x147B8D736C3749B2ULL;
constexpr Cell DeathTime = 0xCEE51675E1677E84ULL, DeathCause = 0x4D2D23A6E9001BD5ULL;
constexpr Cell InAir = 0xB68DFF497791C813ULL;
constexpr Cell Forward = 0xA44F6468DBED263FULL;
constexpr Cell Player = 0x6471F11FF69D8A77ULL, Exists = 0xD1F0E9882BD42914ULL;
constexpr Cell Model = 0x6DEF2C9A2589560CULL, Position = 0x6C660BB25792A0F9ULL;
constexpr Cell Clock = 0x582C0998B0981713ULL, Camera = 0xB7CB1BED799F158EULL;
constexpr Cell FadedIn = 0x0430B50DC8065BD9ULL, Loading = 0x6F9A64F38E2B40A7ULL;
constexpr Cell Cutscene = 0x5729033625EDA6F2ULL, Switching = 0xAD6886E212DF34E0ULL;
constexpr Cell Shooting = 0x32F80E5ECB9E97D7ULL, Weapon = 0x465FE2ABC5781BB4ULL;
constexpr Cell DamageScale = 0x8260873322470EBBULL;
constexpr Cell SinceShot = 0x38D4FA96D7A2C93AULL;
constexpr Cell Silenced = 0x272EFAD142263DCAULL;
constexpr Cell Inventory = 0x5C09919CEC2DCB5DULL, Find = 0xE7A37576779202C1ULL;
constexpr Cell Item = 0x3B546F7668FF1710ULL, Child = 0xD4C7C4BB3265B7A0ULL;
constexpr Cell Nearby = 0x8173B594DC070A03ULL, Population = 0x492847A4521D779DULL;
constexpr Cell Human = 0x566D8862467FF9E2ULL, IsPed = 0xD225B15A307E896EULL;
constexpr Cell IsPlayer = 0x73934974EDACB3CBULL, Dying = 0x7736AFC7CCE82124ULL;
constexpr Cell OnFoot = 0x4C80A64DFE011982ULL, Ragdoll = 0xA7E3A4AAB81B1688ULL;
constexpr Cell Fleeing = 0xC7E07B7D44331FF4ULL, Combat = 0x9959D871B7A60E03ULL;
constexpr Cell Target = 0x6BFF5F4A3299015DULL, Side = 0x9D26A0FB82422FB7ULL;
constexpr Cell Group = 0x4B18598A0E9D1ECCULL, Member = 0xCB98EE6E644FE1C7ULL;
constexpr Cell Turn = 0xF53C7A8EE2256CF5ULL, Investigate = 0xF2D80404A37AEBABULL;
}
inline bool listener(Cell key,bool radio) {
    return std::binary_search(std::begin(listeners),std::end(listeners),key)
        || (radio && roleOf(key).tier==Tier::Elite);
}
struct Pair {
    Cell a, b;
    bool valid() const { return a || b; }
    bool operator==(Pair other) const { return a == other.a && b == other.b; }
};
static_assert(sizeof(Pair) == 16);
struct Position {
    float x, y, z;
    bool valid() const {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(z)
            && std::abs(x)<100000 && std::abs(y)<100000 && std::abs(z)<100000
            && (x!=0 || y!=0 || z!=0);
    }
    float distance2(Position p) const {
        float dx=p.x-x, dy=p.y-y, dz=p.z-z;
        return dx*dx + dy*dy + dz*dz;
    }
    Pair cells() const {
        float v[4]={x,y,z,0};
        Pair out{};
        std::memcpy(&out,v,sizeof out);
        return out;
    }
};
inline Cell ptr(const void* p) { return reinterpret_cast<uintptr_t>(p); }
inline bool read(Cell at, void* dest, size_t n) {
    return at>=0x10000 && at<=UINTPTR_MAX-n
        && host->memory.read(at,static_cast<uint8_t*>(dest),n);
}
inline void log(const char* s) {
    host->log(host->ctx,PENGVIN_LOG_INFO,{reinterpret_cast<const uint8_t*>(s),std::strlen(s)});
}
// A failed invocation is distinguishable from a successful negative answer.
struct Result {
    bool ok;
    Pair value;
    U32 low() const { return U32(value.a); }
    // Match the BOOL checks in PengVIn script_hook.rs. Hashes still use low().
    bool yes() const { return ok && (low()&255u)!=0; }
    bool no() const { return ok && (low()&255u)==0; }
    Position position() const {
        float v[4]{};
        if (ok) std::memcpy(v,&value,sizeof value);
        return {v[0],v[1],v[2]};
    }
};
inline Result call(Cell hash,std::initializer_list<Cell> args={}) {
    Cell cells[2]{};
    ++perf.calls;
    bool ok=host->natives.invoke(hash,args.begin(),args.size(),cells,2);
    return {ok,ok ? Pair{cells[0],cells[1]} : Pair{}};
}
inline Result ped(Cell hash,Pair p) { return call(hash,{p.a,p.b}); }
inline Position position(Pair p) { return call(id::Position,{p.a,p.b,0}).position(); }
inline bool pedestrian(Pair p,bool site) {
    auto foot=ped(id::OnFoot,p);
    return foot.yes() || (site && foot.no() && call(id::InVehicle,{p.a,p.b,0,0,0}).no());
}
inline bool alive(Pair p) { return call(id::Dying,{p.a,p.b,1}).no(); }
}
