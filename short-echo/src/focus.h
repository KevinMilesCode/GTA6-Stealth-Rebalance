#pragma once
#include "native.h"

namespace echo::focus {
// PengVIn tests this aligned word before entering the callback. Only the
// script tick reads the menu and mission state. The render path needs neither.
alignas(8) inline uint64_t gate=0;
inline void enable(bool value) noexcept {
    __atomic_store_n(&gate,value ? 1u : 0u,__ATOMIC_RELEASE);
}

// Focus submits six floats by address. Redirect just this call to an empty
// request so the game still processes fades and clears previous highlights.
inline void filter(uintptr_t,pengvin_regs_t* r) noexcept {
    if (!r || !r->rdx || r->rcx<0x10000 || r->rcx>UINTPTR_MAX-0x30 || (r->r9&255)) return;
    uint8_t kind=0;
    if (!read(r->rcx+0x30,&kind,1) || kind!=3) return;
    float mask[6];
    if (!read(r->rdx,mask,sizeof mask)) return;
    if (mask[1]!=0 || mask[3]!=0 || mask[4]!=0 || mask[5]!=0) return;
    // The scan uses red. Aimed Focus uses only the brightness channel,
    // including the weak point pass. Leave colored allies and other cues alone.
    if (!(mask[0]>=0 && mask[0]<=.75f && mask[2]>=0 && mask[2]<=.35f)) return;
    if (!mask[0] && !mask[2]) return;
    alignas(16) static constexpr float clear[8]={};
    r->rdx=ptr(clear);
}
inline bool install() noexcept {
    enable(false);
    const auto& hooks=host->hooks;
    // 1.0.2.1 only. The host validates the direct call and its destination.
    return hooks.stage_call && hooks.stage_call(hooks.ctx,host->title_base+0x027FFF1D,
        host->title_base+0x032A86A0,filter,nullptr,0,&gate,false);
}
}
