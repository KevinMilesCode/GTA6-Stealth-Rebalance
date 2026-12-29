#pragma once
#include "focus.h"

void testPreferences() {
    auto setting=[](const char* contents) {
        FILE* f=std::tmpfile();
        assert(f && std::fputs(contents,f)>=0);
        std::rewind(f);
        auto mode=focus::legacy(f);
        std::fclose(f);
        return mode;
    };
    assert(setting("enabled = true\n")==focus::VisibleOnly);
    assert(setting("hide_focus_enemies = false\n")==focus::Original);
    assert(setting("  hide_focus_enemies=true # v1.1\n")==focus::Hidden);
    assert(setting("hide_focus_enemies = unknown\n")==focus::VisibleOnly);
    assert(setting("hide_focus_enemies=true\nfocus_highlights=1\n")==focus::VisibleOnly);
    std::puts("PASS  prior Focus preference migration and default");
}

// Exercise the actual staged callback with a simulated PengVIn gate and reads.
void testFocus() {
    testPreferences();
    assert(focusGate && beforeFocus && !*focusGate);
    reset();tick(false);assert(*focusGate);
    auto hidden=[](std::array<float,6> data,uint8_t kind=3,Cell address=MaskPage,Cell entity=EntityPage) {
        pengvin_regs_t r{};
        r.rcx=entity;r.rdx=address;
        entityKind=kind;mask=data;
        int calls=sim.queries;
        if (*focusGate) beforeFocus(0,&r);
        assert(sim.queries==calls && mask==data && r.rcx==entity);
        if (r.rdx==address) return false;
        assert(r.rdx && !(r.rdx%16));
        auto result=reinterpret_cast<const float*>(r.rdx);
        for (unsigned i=0;i<6;i++) assert(result[i]==0);
        return true;
    };
    std::array<float,6> red{.75f,0,.35f};
    assert(hidden(red) && hidden({.75f}) && hidden({.12f,0,.04f}));
    assert(!hidden(red,2) && !hidden(red,4) && !hidden({.75f,.55f,0,.4f}));
    assert(!hidden({}) && !hidden({.8f}) && !hidden({.75f,0,.35f,0,0,.1f}));
    assert(!hidden(red,3,0) && !hidden(red,3,MaskPage+8));
    assert(!hidden(red,3,MaskPage,0) && !hidden(red,3,MaskPage,UINTPTR_MAX));
    assert(sim.probes==0);
    tick(false);assert(sim.probes==1 && !hidden(red) && !hidden({.75f}));
    tick(false); // consume the visible request
    auto afterVisible=sim.probes;
    tick(false);tick(false);
    assert(sim.probes==afterVisible && !hidden(red)); // gap between draw passes
    sim.obstructed=true;tick(false);assert(hidden(red) && hidden({.75f}));
    sim.obstructed=false;sim.headOnly=true;tick(false);assert(!hidden(red) && !hidden({.75f}));
    // A guard moves behind a wall, then steps back into the open.
    sim.obstructed=true;
    for (int i=0;i<6;++i) {tick(false);assert(hidden(red));}
    sim.obstructed=false;sim.headOnly=false;
    tick(false);assert(!hidden(red) && !hidden({.75f}));
    sim.noHit=true;tick(false);assert(hidden(red)); // a miss into the air
    sim.noHit=false;sim.hitOther=true;sim.people.push_back(Npc{4});
    tick(false);assert(hidden(red)); // another NPC in front
    sim.hitOther=false;sim.denied=0xAEF704E212175383ULL;tick(false);assert(hidden(red));
    sim.denied=0;sim.onScreen=false;
    auto rays=sim.probes;
    tick(false);assert(hidden(red) && sim.probes==rays);
    sim.onScreen=true;tick(false);assert(!hidden(red));
    sim.origin={};tick(false);assert(hidden(red));
    reset();tick(false);
    for (int i=0;i<80;++i) assert(hidden(red,3,MaskPage,EntityPage+256*i));
    tick(false);assert(sim.probes==8);
    for (int i=0;i<8;++i) tick(false);
    assert(sim.probes==8); // no pending submissions outside Focus
    assert(hidden(red)); // no stale result after leaving Focus
    sim.glow=1;tick(false);assert(!hidden(red) && !hidden({.75f}) && !*focusGate);
    sim.glow=2;tick(false);assert(hidden(red) && hidden({.75f}));
    tick(false);assert(sim.probes==8);
    sim.glow=0;sim.mission=true;tick(false);assert(hidden(red));
    tick(false);assert(!hidden(red));
    sim.missions=false;tick(false);assert(!hidden(red));
    sim.mission=false;sim.activity=true;tick(false);assert(!hidden(red));
    sim.activity=false;tick(false);assert(hidden(red));
    sim.enabled=false;tick(false);assert(!hidden(red));
    sim.enabled=true;tick(false);assert(hidden(red));
    sim.badMemory=true;assert(!hidden(red));tick(false);assert(!*focusGate);
    sim.badMemory=false;tick(false);assert(*focusGate);
    sim.denied=id::Player;tick(false);assert(!*focusGate);
    sim.denied=0;tick(false);assert(*focusGate);
    reset();assert(!*focusGate);
    tick(false);callbacks.shutdown(0);assert(!*focusGate);
    std::puts("PASS  Focus from the camera, partial exposure, walls, reacquisition, aimed brightness, per-tick limit, modes, mission flags and invalid reads");
}
