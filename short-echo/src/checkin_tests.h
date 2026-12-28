// Drives the packaged library through real tick callbacks. No clock shortcuts in production.
void checkinTests() {
    constexpr Cell guard=0x0F020235CF8C75C3ULL;
    auto scene=[](Cell model=0x0F020235CF8C75C3ULL) {
        reset();sim.people={{40},{70},{55}};
        for (auto& p:sim.people) p.model=model;
        sim.expectedPost=40;
    };
    auto seconds=[](unsigned n) {while(n--)tick(false,1000);};
    auto reported=[](const string& part) {
        for (auto& s:sim.reports) if (s.find(part)!=string::npos)return true;
        return false;
    };
    auto next=[]() {
        assert(!sim.reports.empty());
        const auto& s=sim.reports.back();
        size_t time=s.find("next ");
        assert(time!=string::npos);
        return unsigned(std::stoul(s.substr(time+5)));
    };
    auto enroll=[&]() {
        tick(false);
        assert(sim.reports.size()==1 && reported("On duty"));
        unsigned n=next();
        assert(n>0);
        return n;
    };
    // Every selected model starts with a randomized partial shift, then follows the full cadence.
    for (auto r:roles) {
        scene(r.key);
        auto first=enroll();
        unsigned lo=0,hi=0;
        switch(r.tier) {
        case Tier::Organized:lo=300;hi=480;break;
        case Tier::Private:lo=240;hi=360;break;
        case Tier::Estate:lo=180;hi=300;break;
        case Tier::Elite:lo=120;hi=180;break;
        default:assert(false);
        }
        assert(first<=hi && roleOf(r.key).tier==r.tier);
        seconds(first-1);assert(sim.reports.size()==1);
        seconds(1);assert(reported("All answered") && next()>=lo && next()<=hi && sim.orders.empty());
    }
    for (Cell excluded:{0x19C1DCF503E4D576ULL,0x7A0560E1931C1ECEULL,0xAC60C214EDB55AB7ULL,
                        0xE04258F0C2377648ULL,0xC6781EFA67D2DAE7ULL,0x123ULL}) {
        scene(excluded);tick(false);sim.people[0].dying=true;
        seconds(510);assert(sim.orders.empty() && sim.reports.empty());
    }
    std::puts("PASS  all check-in roles and full interval bounds, bank, dealer, street and unknown exceptions");
    scene();unsigned first=enroll();
    sim.people[0].dying=true;sim.people[0].meters=44;
    seconds(first-1);assert(sim.orders.empty());
    seconds(1);assert(reported("Missed reply") && sim.orders.size()==1);
    assert(sim.orders[0].who==102 && sim.orders[0].task==id::Investigate);
    unsigned delay=next();assert(delay>=40 && delay<=60);
    seconds(delay-1);assert(sim.orders.size()==1);
    seconds(1);assert(reported("High alert - no reply") && sim.orders.size()==3);
    seconds(850);assert(sim.orders.size()==3); // no repeated alerts for one body
    scene();first=enroll();sim.people[0].dying=sim.people[1].dying=true;
    seconds(first);assert(reported("multiple missing") && sim.orders.size()==1 && sim.orders[0].who==102);
    // A confirmed fatality still counts when the body is streamed out.
    scene();first=enroll();sim.people[0].dying=true;seconds(1);sim.people[0].exists=false;
    seconds(first-1);assert(reported("Missed reply") && sim.orders.size()==1);
    // No shot, no fall noise. A prolonged knockout can still miss a call and then recover.
    scene();sim.fallRange=0;first=enroll();seconds(first);first=next();
    sim.people[0].ragdoll=sim.people[0].knocked=true;seconds(first);
    assert(reported("Missed reply") && sim.orders.size()==1);
    sim.people[0].ragdoll=false;seconds(70);
    assert(reported("Reply received") && sim.orders.size()==1 && !reported("High alert"));
    scene();first=enroll();sim.people[0].ragdoll=true;seconds(3);sim.people[0].ragdoll=false;
    seconds(first+90);assert(!reported("Missed reply") && sim.orders.empty());
    std::puts("PASS  prior schedule, nearest post check, follow-up, multiple missing, streaming, recovery and no duplicate alerts");
    // A teammate has to be close, looking toward the body, and have a positive sight query.
    scene();sim.people[2].meters=47;sim.people[2].los=true;sim.facing=-1;
    first=enroll();assert(first>8);
    sim.people[0].dying=true;sim.people[0].meters=41;sim.expectedPost=41;
    sim.people[0].air=true;seconds(2);assert(sim.orders.empty());
    sim.people[0].air=false;sim.people[0].visible=false;seconds(1);assert(sim.orders.empty());
    sim.people[0].visible=true;sim.facing=1;seconds(1);assert(sim.orders.empty());
    sim.facing=-1;sim.people[2].los=false;seconds(1);assert(sim.orders.empty());
    sim.people[2].los=true;seconds(1);
    assert(reported("High alert - body seen") && sim.orders.size()==2);
    // Hearing a shot advances the existing schedule. No new timer starts on a takedown.
    scene();sim.people[0].meters=12;sim.people[1].meters=40;sim.people[2].meters=30;
    sim.expectedPost=0;first=enroll();seconds(first);
    assert(next()>=240);tick(true);assert(sim.orders.size()==1 && sim.orders[0].task==id::Turn);
    assert(reported("Noise heard") && next()>=80 && next()<=120);
    unsigned faster=next();sim.expectedPost=12;
    sim.people[0].dying=true;seconds(faster-1);assert(sim.orders.size()==1);
    seconds(1);assert(sim.orders.size()==2 && reported("Missed reply"));
    // An on-watch crew escalates even an outer-ring shot. Turn only still takes priority.
    sim.people[1].meters=13;sim.expectedPost=0;seconds(6);tick(true);
    assert(sim.orders.size()==3 && sim.orders.back().task==id::Investigate);
    scene();sim.mode=1;first=enroll();sim.people[0].dying=true;seconds(first+65);
    assert(sim.orders.size()==3);for(auto o:sim.orders)assert(o.task==id::Turn);
    scene();sim.mode=2;first=enroll();sim.people[0].dying=true;seconds(first);
    assert(sim.notification.find("Missed reply")!=string::npos && sim.orders.empty());
    seconds(next());assert(sim.notification.find("High alert")!=string::npos && sim.orders.empty());
    std::puts("PASS  visual confirmation, sound acceleration, heightened response, Turn only and Preview");
    // Only actual squad mates can join a grouped search.
    scene();sim.people[0].squad=sim.people[2].squad=44;sim.people[1].squad=45;
    first=enroll();sim.people[0].dying=true;seconds(first+65);
    assert(sim.orders.size()==2 && sim.orders[0].who==102 && sim.orders[1].who==102);
    for (int trial=0;trial<21;++trial) {
        scene(guard);sim.people.resize(2);
        switch(trial) {
            case 0:sim.people[1].squad=72;break;
            case 1:sim.people[1].interior=8;break;
            case 2:sim.people[1].side=203;break;
            case 3:sim.people[1].side=0;break;
            case 4:sim.people[1].meters=81;break;
            case 5:sim.people[1].model=0x51048E72E85EB5C5ULL;break;
            case 6:sim.people[1].allied=true;break;
            case 7:sim.people[1].group=true;break;
            case 8:sim.people[1].pop=7;sim.sites=false;break;
            case 9:sim.people[0].dying=true;break;
            case 10:sim.mode=3;break;
            case 11:sim.enabled=false;break;
            case 12:sim.checks=false;break;
            case 13:sim.denied=id::Interior;break;
            case 14:sim.denied=id::Group;break;
            case 15:sim.people[1].onFoot=false;sim.people[1].inCar=true;break;
            case 16:sim.people[1].exists=false;break;
            case 17:sim.mission=true;sim.missions=false;break;
            case 18:sim.people[1].story=true;break;
            case 19:sim.people[1].cop=true;break;
            case 20:sim.people[1].pop=9;break;
        }
        tick(false);sim.people[0].dying=true;seconds(510);
        assert(sim.orders.empty() && sim.reports.empty());
    }
    scene();for(auto& p:sim.people)p.pop=8;
    first=enroll();sim.people[0].dying=true;seconds(first);assert(reported("Missed reply"));
    for(int trial=0;trial<8;++trial) {
        scene();first=enroll();
        switch(trial) {
            case 0:sim.people[0].exists=false;break;
            case 1:sim.people[0].model=0x123;break;
            case 2:sim.mission=true;sim.missions=false;break;
            case 3:sim.checks=false;break;
            case 4:sim.people[1].combat=sim.people[2].fleeing=true;break;
            case 5:sim.activity=true;break;
            case 6:sim.denied=id::Dying;break;
            case 7:sim.time+=12000;break;
        }
        sim.people[0].dying=true;seconds(first+70);assert(sim.orders.empty());
    }
    scene();sim.diagnostics=false;tick(false);sim.people[0].dying=true;seconds(490);
    assert(sim.orders.size()==3 && sim.reports.empty());
    scene();first=enroll();sim.people[0].dying=true;seconds(first);
    assert(sim.orders.size()==1 && reported("Missed reply"));
    sim.people[1].exists=sim.people[2].exists=false;
    sim.people.push_back({50,guard});sim.people.push_back({56,guard});
    seconds(70);
    assert(!reported("High alert") && sim.orders.size()==1);
    assert(std::count_if(sim.reports.begin(),sim.reports.end(),[](const string& line){
        return line.find("On duty")!=string::npos;
    })==2);
    std::puts("PASS  crew isolation, old bodies, missions, silent mode, toggle, passive modes and lost handles");

    // One live switch, no special crew or input event. Includes bowling and dock site populations.
    auto setupTest=[&]() {
        reset();sim.radioTest=true;sim.expectedPost=16;
        sim.people={{16,0x4D592C1D0EEE1699ULL,8},{42,0x92D5C4EDF3F8DDFFULL,7},{30,0xE04258F0C2377648ULL}};
        sim.people[0].squad=32;sim.people[1].squad=45;sim.people[2].side=203;
        sim.people[1].onFoot=false;
    };
    setupTest();tick(false);
    assert(reported("Radio test | On duty | 3 nearby") && sim.notification.find("On duty")!=string::npos);
    assert(sim.radioTrace.find("ok=3")!=string::npos);
    seconds(120);assert(sim.orders.empty() && sim.reports.size()==1);
    sim.people[0].dying=true;seconds(1);
    assert(reported("Missed reply") && sim.orders.size()==1 && sim.orders[0].who==102);
    assert(sim.notification.find("Missed reply")!=string::npos);
    sim.people[2].meters=28;
    seconds(4);assert(sim.orders.size()==1);
    assert(sim.response.find("radio search")!=string::npos && sim.response.find("distance_m=14.0->12.0")!=string::npos);
    seconds(1);assert(reported("High alert - no reply") && sim.orders.size()==3);
    seconds(135);assert(sim.orders.size()==3 && sim.reports.size()==3);
    setupTest();sim.mode=2;tick(false);sim.people[0].dying=true;seconds(1);
    assert(reported("Missed reply | 1 would search"));seconds(5);
    assert(reported("High alert") && sim.orders.empty());
    setupTest();sim.mode=1;sim.diagnostics=false;tick(false);sim.people[0].dying=true;seconds(1);
    assert(sim.reports.empty() && sim.notification.find("Missed reply")!=string::npos);
    assert(sim.orders.size()==1 && sim.orders[0].task==id::Turn);
    setupTest();sim.facing=-1;sim.people[2].meters=22;sim.people[2].los=true;
    tick(false);sim.people[0].dying=true;seconds(1);
    assert(reported("High alert - body seen") && !reported("Missed reply") && sim.orders.size()==2);
    setupTest();tick(false);sim.people[0].dying=true;seconds(1);sim.radioTest=false;seconds(7);
    assert(!reported("High alert") && sim.orders.size()==1);
    setupTest();sim.radioTest=false;tick(false);assert(sim.reports.empty());
    sim.radioTest=true;tick(false,20);assert(reported("On duty"));
    sim.people[0].ragdoll=sim.people[0].knocked=true;seconds(3);
    assert(reported("Missed reply"));sim.people[0].ragdoll=false;seconds(8);
    assert(reported("Reply received") && !reported("High alert") && sim.orders.size()==1);
    std::puts("PASS  automatic radio test, mixed crews, missed reply, sight, retry, recovery, live switch, Preview and Turn only");
    for(int trial=0;trial<19;++trial) {
        setupTest();sim.people.resize(2);
        auto& other=sim.people[1];
        switch(trial) {
            case 0:other.cop=true;break;
            case 1:other.story=true;break;
            case 2:other.human=false;break;
            case 3:other.group=true;break;
            case 4:other.allied=true;break;
            case 5:other.model=0x123ULL;other.pop=5;break;
            case 6:other.meters=61;break;
            case 7:other.inCar=true;break;
            case 8:other.dying=true;break;
            case 9:sim.partner=101;break;
            case 10:sim.sites=false;break;
            case 11:sim.denied=id::Partner;break;
            case 12:other.player=true;break;
            case 13:other.model=Lucia;break;
            case 14:sim.mission=true;sim.missions=false;break;
            case 15:sim.activity=true;sim.missions=false;break;
            case 16:sim.checks=false;break;
            case 17:sim.mode=3;break;
            case 18:sim.enabled=false;break;
        }
        tick(false);seconds(2);sim.people[0].dying=true;seconds(7);
        assert(!reported("On duty") && sim.orders.empty());
        if (trial<14) assert(reported("Need 2") && sim.reports.size()==1);
        else assert(sim.reports.empty());
    }
    setupTest();sim.people[0].dying=true;sim.people.resize(2);tick(false);
    assert(reported("Need 2"));sim.people[0].dying=false;seconds(1);
    assert(reported("On duty"));sim.people[0].dying=true;seconds(1);
    assert(sim.orders.size()==1 && sim.orders[0].who==101);
    setupTest();sim.people.resize(2);sim.people[1].story=true;tick(false);
    assert(sim.radioTrace.find("story=1")!=string::npos);
    setupTest();sim.playerList=0;sim.aim=100;sim.fallRange=0;tick(false);
    assert(reported("On duty") && sim.bodyQueries==1);sim.aim=0;
    sim.people[0].dying=true;seconds(1);
    assert(sim.orders.size()==1 && sim.orders[0].who==102 && reported("Missed reply"));
    setupTest();sim.people.resize(96,sim.people.front());tick(false);
    for(int n=0;n<8 && !reported("On duty");++n) tick(false,16);
    assert(reported("On duty | 12 nearby") && sim.reports.size()==1);
    auto before=sim.queries;
    seconds(1);
    assert(sim.queries-before<250 && sim.orders.empty());
    std::puts("PASS  radio response sampling, target list supplement, bounded test crew in a 96-person crowd");
    std::puts("PASS  test roster exclusions, waiting, stationary site NPC and two-person radio response");
}
