#pragma once
#include "native.h"
namespace echo {
// Per-weapon multiplier for the controlled ped. Only change it when the
// fitted weapon or a setting changes. A different weapon remains untouched.
struct Penalty {
    Pair owner{};
    U32 weapon=0;
    static bool set(Pair p,U32 key,float factor) {
        U32 bits=0;
        std::memcpy(&bits,&factor,4);
        return call(id::DamageScale,{p.a,p.b,key,bits}).ok;
    }
    void reset() {
        if (!weapon) return;
        if (ped(id::Exists,owner).yes() && ped(id::IsPed,owner).yes())
            set(owner,weapon,1.f);
        owner={};weapon=0;
    }
    void update(Pair p) {
        U32 key=0;
        if (ped(id::Silenced,p).yes()) {
            alignas(16) Cell current[4]{};
            if (call(id::Weapon,{p.a,p.b,ptr(current),0,0}).ok) key=U32(current[0]);
        }
        if (weapon && (!(owner==p) || weapon!=key)) reset();
        if (!weapon && key && set(p,key,.8f)) { owner=p;weapon=key; }
    }
};
}
