// A nine-vehicle site plus one walker per player. No live game or sockets.
static void eightTests() {
    constexpr int seats=9, total=seats+8;
    static uintptr_t fleet[total]{}, info[total]{};
    static int sims[total]{};
    static uint8_t occupiedFlags[total]{}, feet[8][0x1240]{};
    struct Name { int who,pad; const char* bytes; uint64_t len; char buf[16]; };
    static_assert(sizeof(Name)==40);
    static Name roster[8]{};
    const char* names[]{"Ari","Bex","Cy","Dee","Eli","Finn","Gia","Hal"};
    auto ride=[](int who,int slot){ memcpy(feet[who]+0x1200,&slot,sizeof slot); };
    for (int i=0;i<total;i++) {
        info[i]=1;
        fleet[i]=i<seats ? uintptr_t(100+i) : reinterpret_cast<uintptr_t>(feet[i-seats]);
        sims[i]=i<8 ? i : i==8 ? 0 : i-seats;
        occupiedFlags[i]=i<8;
    }
    for (int i=0;i<8;i++) {
        // Make the display order independent of network player numbers.
        roster[(i+3)%8]={i,0,names[i],strlen(names[i]),{}};
        ride(i,-1);
    }
    put(list,fleet); put(records,info); put(count,uint64_t(total));
    put(mode,2); put(walker,uint64_t(seats)); put(simulators,sims);
    put(players,roster); put(players+8,8ull);
    put(seated,occupiedFlags); put(seated+8,uint64_t(total));
    fake.MachineName=[](uintptr_t m,char* out,int len) {
        return snprintf(out,len,"%s",m<200 ? "hauler_2" : "walker");
    };
    fake.Controlled=[](uintptr_t base) {
        assert(base==s);
        int cur=at<int>(s,current);
        assert(cur>=0 && cur<total);
        return fleet[cur];
    };
    fake.Simulator=[](uintptr_t base,uintptr_t m) {
        assert(base==s);
        for (int j=0;j<total;j++) if (fleet[j]==m) return sims[j];
        return -2;
    };
    drivable=[](uintptr_t m){return m<200;};
    eligible=[](uintptr_t base,uint64_t i) {
        assert(base==s && i<total);
        return i<seats && !occupiedFlags[i];
    };
    enter=[](uintptr_t base,uint64_t i) {
        assert(eligible(base,i)); ++entered;
        if (sims[i]!=local) put(requested,int(i));
        else put(current,int(i));
    };
    for (int me=0;me<8;me++) {
        join(me); put(simulators+8,uint64_t(total)); put(current,me);
        visible=true; refresh(s,100+me);
        assert(used==seats && available==1 && selected==8 && rows[8].free);
        for (int i=0;i<8;i++) {
            char label[40]{};
            snprintf(label,sizeof label,"%s%s",names[i],i==me?" (you)":"");
            assert(rows[i].taken && !rows[i].free && rows[i].here==(i==me));
            assert(!strcmp(rows[i].driver,label));
            choose(i); assert(visible && !queued.token);
        }
        closeMenu();
    }
    // Player 8 walks, player 7 rides with the host.
    put(current,seats+7); ride(6,0);
    occupiedFlags[6]=occupiedFlags[7]=0; sims[6]=sims[7]=0;
    visible=true; refresh(s,200);
    assert(used==seats && available==3 && !strcmp(rows[0].riders,"Gia"));
    choose(8); assert(!visible && queued.token==fleet[8]);
    // The host changed vehicles between selection and the next tick.
    occupiedFlags[0]=0; occupiedFlags[8]=1;
    cycle(s,1,queued); queued={};
    assert(!entered && !waiting.site && at<int>(s,requested)==-1);
    occupiedFlags[0]=1; occupiedFlags[8]=0;
    resetCameraRequest(); cameraEnabled=true;
    put(viewRecord,uint32_t(0)); put(viewRecord+0x24,uint8_t(1));
    put(viewRecord+0x274,uint8_t(1)); put(viewRecord+0x2cc,uint32_t(33));
    visible=true; refresh(s,300); choose(8);
    cycle(s,1,queued); queued={};
    assert(entered==1 && waiting.who==7 && waiting.slot==8 && at<int>(s,requested)==8);
    observe(s,waiting.started+200); onCamera(s+viewRecord);
    assert(waiting.site==s && at<uint8_t>(s,viewRecord+0x24)==1);
    sims[8]=7; occupiedFlags[8]=1; put(current,8); put(requested,-1);
    observe(s,waiting.started+400); onCamera(s+viewRecord);
    assert(!waiting.site && entered==1 && !at<uint8_t>(s,viewRecord+0x24));
    assert(!at<uint8_t>(s,viewRecord+0x274) && !at<uint32_t>(s,viewRecord+0x2cc));
    visible=true; refresh(s,500);
    assert(rows[8].here && !strcmp(rows[8].driver,"Hal (you)"));
    // A long, seven-person passenger list must not drop later names.
    char longNames[8][129]{};
    for (int i=1;i<8;++i) {
        ride(i,0);
        memset(longNames[i],'A'+i,128);
        roster[(i+3)%8]={i,0,longNames[i],128,{}};
    }
    put(current,seats+7); occupiedFlags[8]=0; sims[8]=0;
    for (int i=1;i<8;++i) {occupiedFlags[i]=0; sims[i]=0;}
    refresh(s,600);
    for (int i=1;i<8;++i) assert(strstr(rows[0].riders,longNames[i]));
    assert(strstr(rows[0].riders," (you)"));
    closeMenu();
    puts("PASS: simulated eight-player host and all guests, drivers, rider, seat race, approval and local camera.");
}
