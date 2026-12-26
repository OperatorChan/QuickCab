#define QUICKCAB_TEST
#include "QuickCab.cpp"
#include <cassert>
#include <cstdarg>
#include <initializer_list>
using namespace qc;
static MLApi fake{};
alignas(32) static uint8_t site[0x36000]{}, image[0xDC0000]{};
static uintptr_t s = reinterpret_cast<uintptr_t>(site);
static uintptr_t machines[]{11,0,12,13,14,15,16,17};
static uintptr_t metaRows[]{1,1,1,1,1,1,1,1};
static int owner[]{0,0,0,0,0,0,0,1};
static int entered, subscriptions;
static bool network, reject;
static int local, busy=-1, simOverride=-1;
static char message[180];
template<typename T> void put(uintptr_t pos, T v) { memcpy(site+pos,&v,sizeof v); }
static uintptr_t active(uintptr_t base) {
    assert(base==s);
    return machines[at<int>(s,current)];
}
static bool allowed(uintptr_t base, uint64_t index) {
    assert(base==s && index<8 && index!=1 && index!=7);
    assert(index!=3ull+local);
    return index!=2 && index!=3 && index!=5 && static_cast<int>(index)!=busy;
}
static void take(uintptr_t base, uint64_t index) {
    assert(allowed(base,index));
    ++entered;
    if (reject) return;
    if (network && owner[index]!=local) put(requested,int(index));
    else put(current,int(index));
}
static void join(int who) {
    local=who;
    network=true;
    put(online,uint8_t(1)); put(player,who); put(requested,-1);
    put(simulators+8,8ull);
    waiting={}; entered=0; *message=0;
}
static void guestAsk() {
    join(2); // walker index 3 + player 2 = 5
    put(current,5);
    cycle(s,1);
    assert(entered==1 && at<int>(s,current)==5 && at<int>(s,requested)==0);
    assert(waiting.site==s && waiting.slot==0 && strstr(message,"Waiting for host"));
}
static void check(int from, int step, int expected) {
    put(current,from);
    entered=0;
    *message=0;
    cycle(s,step);
    assert(at<int>(s,current)==expected);
    assert(entered==(from!=expected ? 1:0));
    if (from!=expected) assert(strstr(message,"Hauler 2"));
}
static void checkBuild(const char* file) {
    FILE* f=nullptr;
    assert(!fopen_s(&f,file,"rb"));
    for (auto rva:{eligibleRva,enterRva,cameraUpdate,followCheck,resetCheck}) {
        assert(!fseek(f,long(rva-0xC00),SEEK_SET));
        assert(fread(image+rva,1,32,f)==32);
    }
    fclose(f);
    fake.game=image;
    fake.game_id="other"; start(&fake); assert(!subscriptions);
    fake.game_id=build;
    fake.version=4; start(&fake); assert(!subscriptions);
    fake.version=5;
    image[eligibleRva]^=1; start(&fake); assert(!subscriptions);
    image[eligibleRva]^=1;
    image[enterRva]^=1; start(&fake); assert(!subscriptions);
    image[enterRva]^=1;
    for (auto rva:{cameraUpdate,followCheck,resetCheck}) {
        image[rva]^=1; assert(!checkedCamera(&fake)); image[rva]^=1;
    }
    start(&fake); assert(subscriptions==3 && cameraEnabled);
    puts("PASS: seat and camera checks matched the game build. Incorrect signatures refused.");
}
#include "menu-tests.inl"
#include "camera-tests.inl"
#include "eight-tests.inl"
int main(int argc,char** argv) {
    fake.Log=[](const char*,const char*,...) {};
    fake.Subscribe=[](const char* mod,int ev,void* fn) {
        assert(!strcmp(mod,id) && ((ev==ML_TICK && fn==reinterpret_cast<void*>(&tick)) ||
            (ev==ML_CAMERA && fn==reinterpret_cast<void*>(&onCamera)) ||
            (ev==ML_FRAME && fn==reinterpret_cast<void*>(&frame))));
        return ++subscriptions;
    };
    fake.Session=[](int* who) { if (who) *who=local; return network?1:0; };
    fake.Simulator=[](uintptr_t base,uintptr_t target){
        assert(base==s);
        if (simOverride>=0) return simOverride;
        for (int k=0;k<8;k++) if (machines[k]==target) return owner[k];
        return -2;
    };
    fake.Controlled=active;
    fake.ImGui=[](MLImGui*) {return 0;};
    fake.FreeMouse=[](const char*,int) {};
    fake.Setting=[](const char*,const char*,char*,int){return 0;};
    fake.MachineName=[](uintptr_t,char* out,int len){return snprintf(out,len,"hauler_2");};
    fake.Toast=[](const char* t){strcpy_s(message,t);};
    if (argc>1) checkBuild(argv[1]);
    api=&fake;
    eligible=allowed; enter=take;
    put(list,machines); put(records,metaRows); put(simulators,owner);
    put(count,8ull); put(walker,3ull); put(mode,2);
    check(3,1,0); check(3,-1,6); check(0,1,4); check(4,-1,0);
    check(6,1,0); check(0,-1,6); check(4,1,6);
    machines[4]=0; check(0,1,6);
    metaRows[6]=0; check(0,1,0); assert(strstr(message,"No other"));
    metaRows[0]=0; check(3,1,3); assert(strstr(message,"No available"));
    metaRows[0]=metaRows[6]=1;
    network=true; check(0,1,0); network=false;
    put(online,uint8_t(1)); check(0,1,0); put(online,uint8_t(0));
    put(player,1); check(0,1,0); put(player,0);
    put(mode,0); check(0,1,0); put(mode,2);
    put(count,0ull); check(0,1,0);
    put(count,4097ull); check(0,1,0);
    put(count,8ull); check(-1,1,-1); check(8,1,8);
    reject=true; put(current,0); cycle(s,1); assert(entered==1 && strstr(message,"could not enter"));
    puts("PASS: walking, cycling, wrap, gaps, removed machines, locks, empty fleet, refusal and session guards.");
    reject=false;
    join(0);
    check(3,1,0); check(0,1,6); check(6,1,0);
    busy=6; check(0,1,0); busy=-1;
    put(requested,6); check(0,1,0); assert(strstr(message,"already pending"));
    puts("PASS: hosting, guest-controlled and busy machines, existing game requests.");
    guestAsk();
    cycle(s,-1); assert(entered==1 && strstr(message,"already pending"));
    observe(s,waiting.started+1300); assert(waiting.site==s && entered==1);
    owner[0]=2; put(current,0); put(requested,-1);
    observe(s,waiting.started+1500);
    assert(!waiting.site && strstr(message,"Hauler 2") && entered==1);
    check(5,1,0); // already simulated locally
    owner[0]=0;
    guestAsk(); put(requested,-1); observe(s,waiting.started+600);
    assert(!waiting.site && strstr(message,"without a switch") && entered==1);
    guestAsk(); observe(s,waiting.started+8001);
    assert(!waiting.site && strstr(message,"No retry"));
    cycle(s,1); assert(entered==1 && strstr(message,"already pending"));
    guestAsk(); put(requested,6); observe(s,waiting.started+100);
    assert(!waiting.site && at<int>(s,requested)==6 && entered==1);
    guestAsk(); machines[0]=99; observe(s,waiting.started+100);
    assert(!waiting.site && entered==1); machines[0]=11;
    guestAsk(); observe(0,waiting.started+100); assert(!waiting.site);
    guestAsk(); network=false; observe(s,waiting.started+100); assert(!waiting.site);
    join(2); put(current,5); cycle(s,-1);
    assert(waiting.slot==6 && entered==1);
    join(2); busy=0; cycle(s,1); assert(waiting.slot==6 && entered==1); busy=-1;
    join(2); put(simulators+8,7ull); check(5,1,5);
    join(2); simOverride=1; check(5,1,5); simOverride=-1;
    join(2); put(player,1); check(5,1,5);
    join(2); put(walker,~0ull); check(5,1,5); put(walker,3ull);
    join(2); reject=true; cycle(s,1);
    assert(!waiting.site && entered==1 && strstr(message,"could not enter"));
    puts("PASS: guest forward/reverse, local and remote seats, approval, denial, occupied host, timeout, replacement, disconnect and stale data.");
    Key k;
    auto release=[&](){assert(!k.poll(false,true,false,false,false,false));};
    release(); assert(k.poll(true,true,false,false,false,false)==1);
    assert(!k.poll(true,true,false,true,false,false));
    release(); assert(k.poll(true,true,false,true,false,false)==-1);
    assert(!k.poll(true,true,false,false,false,false));
    release(); assert(!k.poll(true,false,false,false,false,false));
    release(); assert(!k.poll(true,true,true,false,false,false));
    assert(!k.poll(true,true,false,false,false,false));
    release(); assert(!k.poll(true,true,false,false,true,false));
    release(); assert(k.poll(true,true,false,false,true,true)==-1);
    puts("PASS: Tab, Ctrl+Tab, optional Shift+Tab, held keys, focus and Alt+Tab.");
    cameraTests();
    pickerTests();
    eightTests();
}

