// Included inside qc. Game data is copied only from ML_TICK. ML_FRAME draws
// the copy and queues an identity for revalidation on the next simulation step.
constexpr uintptr_t seated=0x15D68, players=0x16328;
struct Choice {
    uintptr_t site{},token{};
    uint64_t slot{};
    int who{};
    bool multi{};
    ULONGLONG time{};
};
struct Row {
    Choice choice;
    char name[112],driver[156],riders[8*156];
    bool free,here,taken;
};
static Row rows[4096]{};
static int used=0,selected=-1,available=0;
static bool visible=false,scroll=false;
static Choice queued{};
static ULONGLONG lastFrame=0,refreshed=0;
static bool foreground(){
    DWORD pid=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    return pid==GetCurrentProcessId();
}
static void closeMenu() {
    if (visible) api->FreeMouse(id,0);
    visible=false; used=available=0; selected=-1;
}
static void clean(char* name) {
    for (char* p=name;*p;p++) if (static_cast<unsigned char>(*p)<32 || *p==127) *p=' ';
}
// The site keeps its display roster as {player, padding, string} records.
// Use the public name shown in the game, never a platform identifier.
static void playerName(uintptr_t s,int number,int me,char* out,size_t cap) {
    snprintf(out,cap,number==me ? "You" : "Player %d",number);
    __try {
        uintptr_t base=at<uintptr_t>(s,players);
        uint64_t n=at<uint64_t>(s,players+8);
        if (!base || n>128) return;
        for (uint64_t i=0;i<n;i++) {
            auto p=base+i*40;
            if (at<int>(p,0)!=number) continue;
            auto len=at<uint64_t>(p,16);
            const char* bytes=at<const char*>(p,8);
            if (!bytes || !len || len>128 || len+8>=cap) return;
            char temp[132]{};
            memcpy(temp,bytes,static_cast<size_t>(len));
            clean(temp);
            if (!*temp || !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,temp,-1,nullptr,0)) return;
            snprintf(out,cap,"%s%s",temp,number==me?" (you)":"");
            return;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { /* display the fallback */ }
}
static bool occupied(uintptr_t s,uint64_t i,int me,bool multi) {
    if (at<int>(s,current)==static_cast<int>(i)) return true;
    if (!multi) return false;
    auto flags=at<uintptr_t>(s,seated);
    if (!flags || i>=at<uint64_t>(s,seated+8)) return true;
    int sim=at<int>(at<uintptr_t>(s,simulators),4*i);
    return sim!=me && at<uint8_t>(flags,i)!=0;
}
static int driverId(uintptr_t s,uint64_t slot,int sim) {
    // Use the same display-player override as the game, if enabled.
    if (at<uint8_t>(s,0x163BA)) {
        auto p=at<uintptr_t>(s,0x163C0);
        int mapped=(p && slot<at<uint64_t>(s,0x163C8)) ? at<int>(p,4*slot) : -1;
        if (mapped<0) mapped=at<int>(s,0x163BC);
        if (mapped>=0) return mapped;
    }
    return sim;
}
#ifndef QUICKCAB_TEST
static bool drivable(uintptr_t m) {
    // First virtual test in the game's seat eligibility check, before the
    // lock and occupancy tests. Allows occupied vehicles to stay in the list.
    auto vt=at<uintptr_t>(m,0);
    return vt && at<bool(*)(uintptr_t)>(vt,0x38)(m);
}
#else
static bool (*drivable)(uintptr_t);
#endif
static void addRiders(uintptr_t s,uintptr_t machines,uint64_t n,uint64_t first,int me) {
    auto roster=at<uintptr_t>(s,players);
    auto length=at<uint64_t>(s,players+8);
    if (!roster || length>128) return;
    for (uint64_t k=0;k<length;k++) {
        int who=at<int>(roster,40*k);
        if (who<0 || first>=n || static_cast<uint64_t>(who)>=n-first) continue;
        uintptr_t w=at<uintptr_t>(machines,8*(first+who));
        char name[96]{};
        if (!w || !api->MachineName(w,name,sizeof name) || _strnicmp(name,"walker",6)) continue;
        int ride=at<int>(w,0x1200);
        if (ride<0 || static_cast<uint64_t>(ride)>=n) continue;
        for (int j=0;j<used;j++) if (rows[j].choice.slot==static_cast<uint64_t>(ride)) {
            char label[156]{};
            playerName(s,who,me,label,sizeof label);
            char* line=rows[j].riders;
            size_t room=sizeof rows[j].riders-strlen(line);
            if (room>strlen(label)+4) {
                if (*line) strcat_s(line,sizeof rows[j].riders,", ");
                strcat_s(line,sizeof rows[j].riders,label);
            }
            break;
        }
    }
}
static void refresh(uintptr_t s,ULONGLONG now) {
    uintptr_t old=selected>=0 && selected<used ? rows[selected].choice.token : 0;
    refreshed=now; used=available=0; selected=-1;
    int me; bool multi;
    if (!s || !session(s,me,multi) || at<int>(s,mode)!=2) { closeMenu(); return; }
    auto n=at<uint64_t>(s,count), base=at<uintptr_t>(s,list), meta=at<uintptr_t>(s,records);
    auto owners=at<uintptr_t>(s,simulators), first=at<uint64_t>(s,walker);
    if (!n || n>4096 || !base || !meta || !owners || first>=n ||
        static_cast<uint64_t>(me)>=n-first || (multi && at<uint64_t>(s,simulators+8)!=n)) return;
    auto active=api->Controlled(s);
    if (!active) return;
    for (uint64_t i=0;i<n;i++) {
        auto m=at<uintptr_t>(base,i*8);
        if (!m || i==first+me || !at<uintptr_t>(meta,i*8)) continue;
        char buf[104]{};
        if (!api->MachineName(m,buf,sizeof buf)) snprintf(buf,sizeof buf,"Machine %llu",i+1);
        if (!_strnicmp(buf,"walker",6) || !drivable(m)) continue;
        clean(buf);
        for (char* p=buf;*p;p++) if (*p=='_') *p=' ';
        if (buf[0]>='a' && buf[0]<='z') buf[0]-=32;
        Row& r=rows[used];
        r={}; r.choice={s,m,i,me,multi,now};
        strcpy_s(r.name,buf);
        int sim=at<int>(owners,4*i);
        r.here=m==active;
        bool known=!multi || (at<uintptr_t>(s,seated) && i<at<uint64_t>(s,seated+8));
        r.taken=r.here || (known && occupied(s,i,me,multi));
        r.free=known && !r.taken && (sim==0 || sim==me) && eligible(s,i);
        if (r.taken) {
            int driver=r.here?me:driverId(s,i,sim);
            if (driver<0) strcpy_s(r.driver,"Occupied");
            else playerName(s,driver,me,r.driver,sizeof r.driver);
        } else strcpy_s(r.driver,r.free ? "Available" : known ? "Unavailable" : "Syncing...");
        if (m==old) selected=used;
        if (r.free) ++available;
        ++used;
    }
    if (multi) addRiders(s,base,n,first,me);
    if (selected<0) {
        for (int j=0;j<used;j++) if (rows[j].free) {selected=j; break;}
        if (selected<0 && used) selected=0;
        scroll=true;
    }
}
static void choose(int j) {
    if (j<0 || j>=used || !rows[j].free) return;
    queued=rows[j].choice; queued.time=GetTickCount64();
    closeMenu();
}
#include "Menu.inl"
