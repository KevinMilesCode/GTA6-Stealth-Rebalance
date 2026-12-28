#pragma once
#include "native.h"

namespace echo {
// The seven suppressor-compatible entries in the 1.0.2.1 Pistols catalog.
// A pistol-caliber SMG still has the louder signature.
constexpr bool pistol(U32 gun) {
    switch (gun) {
        case 0x63701876: case 0x362C337E: case 0xB46F4EFE: case 0x5875B5DC:
        case 0x58A6DAA2: case 0x9FCAD864: case 0xA0F6D6A7: return true;
        default: return false;
    }
}

// A short walk or a weapon swap should not erase a pattern of shots. A
// different neighborhood starts fresh. The position for investigation is
// always where the sound occurred, never a live reference to the shooter.
struct Sequence {
    static constexpr unsigned limit=6;
    unsigned level=0;
    U32 last=0;
    Position source{};
    U32 quietMs() const {return level*30000u;}
    void shot(U32 now,Position at,U32 gun) {
        if (level && (now-last>=quietMs() || source.distance2(at)>100.f*100.f)) level=0;
        level=std::clamp(level+1,pistol(gun)?1u:3u,limit);
        last=now;
        source=at;
    }
    float radius(float first,float second) const {
        if (level<=1) return first;
        return std::min(100.f,std::max(first+1,second)+(level-2)*first);
    }
};
}
