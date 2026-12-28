#pragma once
// Exercise the actual staged callback with a simulated PengVIn gate and reads.
void testFocus() {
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
    sim.hideFocus=false;tick(false);assert(!hidden(red));
    sim.hideFocus=true;sim.mission=true;tick(false);assert(hidden(red));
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
    std::puts("PASS  Focus scan and aim, preserved colors and objects, switches, mission flags, unavailable hook and invalid reads");
}
