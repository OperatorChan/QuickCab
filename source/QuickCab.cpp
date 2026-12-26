// QuickCab for Dirt Town 0.2.0, Steam build 27535554. Windows x64.
// The game owns eligibility and seat transitions. Only local camera history
// is reset, on the first camera update after a confirmed QuickCab switch.
#include "modloader.h"
#include <cstring>
#include <cstdio>
#define IMGUI_USER_CONFIG "../imconfig_game.h"
#include "imgui/imgui.h"
#include <cmath>
#include <algorithm>
#include <atomic>

namespace qc {
constexpr char id[] = "QuickCab";
constexpr char build[] = "8bc760ee0dcf";
constexpr uintptr_t eligibleRva = 0xD61250, enterRva = 0xDB1C90;
constexpr uintptr_t list = 0x15760, count = 0x15768, records = 0x15778,
    current = 0x15B5C, mode = 0x15B60, player = 0x15C14, simulators = 0x15C18,
    walker = 0x15690, online = 0x163B8, requested = 0x15E28;
using Eligible = bool (*)(uintptr_t, uint64_t);
using Enter = void (*)(uintptr_t, uint64_t);

static const MLApi* api;
static Eligible eligible;
static Enter enter;
static bool disabled;
static uintptr_t lastSite;
static ULONGLONG lastTime;

static uint32_t tag(const uint8_t* p) {
    uint32_t v = 2166136261u;
    for (int i = 0; i < 32; ++i) v = (v ^ p[i]) * 16777619u;
    return v;
}
static bool compatible(const MLApi* a) {
    return a && a->version >= 5 && a->game_id && !strcmp(a->game_id,build)
        && a->Session && a->Controlled && a->game
        && tag(a->game + eligibleRva) == 0x1a4a1ad7u
        && tag(a->game + enterRva) == 0xda2c22f2u;
}
static bool setting(const char* key, bool fallback) {
    char value[32]{};
    if (!api->Setting(id,key,value,sizeof value) || !*value) return fallback;
    return !_stricmp(value,"true") || !_stricmp(value,"yes") ||
           !_stricmp(value,"on") || !strcmp(value,"1");
}
struct Key {
    bool held = true;
    // Always consume the physical edge, including when the window is in the
    // background. Dropping a modifier while holding Tab must never switch twice.
    int poll(bool tab, bool active, bool alt, bool ctrl, bool shift, bool shiftOK) {
        bool pressed = tab && !held;
        held = tab;
        if (!pressed || !active || alt || (shift && !shiftOK)) return 0;
        return ctrl || shift ? -1 : 1;
    }
};
static Key key;
static bool down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
template<class T> static T at(uintptr_t base, uintptr_t offset) {
    T value;
    memcpy(&value, reinterpret_cast<const void*>(base + offset), sizeof value);
    return value;
}
#include "Camera.inl"
static void switched(uintptr_t site, uintptr_t machine) {
    armCamera(site,machine);
    if (!setting("show names",true)) return;
    char name[96]{}, line[128]{};
    if (api->MachineName(machine,name,sizeof name) <= 0) return;
    for (char* c=name; *c; ++c) if (*c=='_') *c=' ';
    if (*name >= 'a' && *name <= 'z') *name -= 'a' - 'A';
    snprintf(line,sizeof line,"QuickCab  |  %s",name);
    api->Toast(line);
}
// Observe only. No packet handling, retry, ownership change or writes to a site.
// The target address is an identity token. Never dereference a saved address.
struct Request {
    uintptr_t site, target;
    int who, slot;
    ULONGLONG started;
};
static Request waiting{};
static bool session(uintptr_t s, int& me, bool& multi) {
    me=0;
    multi=api->Session(&me)!=0;
    return multi==(at<uint8_t>(s,online)!=0) && me>=0 &&
        (multi || !me) && at<int>(s,player)==me;
}
static void observe(uintptr_t s, ULONGLONG now) {
    if (!waiting.site) return;
    const auto q=waiting;
    waiting={};
    int me; bool multi;
    if (s!=q.site || !session(s,me,multi) || !multi || me!=q.who) return;
    auto n=at<uint64_t>(s,count);
    auto machines=at<uintptr_t>(s,list);
    if (!machines || n>4096 || static_cast<uint64_t>(q.slot)>=n ||
        at<uintptr_t>(machines,8ull*q.slot)!=q.target) return;
    auto controlled=api->Controlled(s);
    if (controlled==q.target) { switched(s,controlled); return; }
    int slot=at<int>(s,requested);
    if (slot>=0 && slot!=q.slot) return; // another game action superseded ours
    if (slot<0 && now-q.started>=250) {
        api->Toast("Seat request ended without a switch.");
        return;
    }
    if (now-q.started>=8000) {
        api->Toast("Still waiting for Dirt Town. No retry sent.");
        return;
    }
    waiting=q;
}
#include "Fleet.inl"
static void cycle(uintptr_t s, int direction, Choice pick={}) {
    if (!s || !direction) return;
    int me; bool multi;
    if (!session(s,me,multi)) return;
    if (at<int>(s,mode)!=2) return;
    if (multi && (waiting.site==s || at<int>(s,requested)>=0)) {
        api->Toast("A seat request is already pending.");
        return;
    }
    const auto n = at<uint64_t>(s,count);
    const auto cur = at<int>(s,current);
    if (!n || n>4096 || cur<0 || static_cast<uint64_t>(cur)>=n) return;
    const auto machines=at<uintptr_t>(s,list), info=at<uintptr_t>(s,records);
    const auto owners=at<uintptr_t>(s,simulators);
    const auto first=at<uint64_t>(s,walker);
    if (first>=n || static_cast<uint64_t>(me)>=n-first) return;
    const auto foot=first+static_cast<uint64_t>(me);
    if (!machines || !info || !owners) return;
    if (multi && at<uint64_t>(s,simulators+8)!=n) return;
    const auto active=api->Controlled(s);
    if (!active || at<uintptr_t>(machines,8ull*cur)!=active) return;
    // Start at the appropriate end of the roster when walking. Otherwise
    // start beside the current seat. Resolve targets afresh on every press.
    bool walking = static_cast<uint64_t>(cur)==foot;
    uint64_t i = walking ? (direction>0 ? n-1 : 0) : static_cast<uint64_t>(cur);
    for (uint64_t checked=0; checked<n; ++checked) {
        i = direction>0 ? (i+1)%n : (i+n-1)%n;
        if (pick.token && (i!=pick.slot || me!=pick.who || s!=pick.site || multi!=pick.multi)) continue;
        if (i==foot || i==static_cast<uint64_t>(cur)) continue;
        auto candidate = at<uintptr_t>(machines,8*i);
        if (!candidate || candidate==active || !at<uintptr_t>(info,8*i)) continue;
        if (pick.token && (candidate!=pick.token || occupied(s,i,me,multi))) break;
        // Idle machines normally run on the host (0). The game's own cycle
        // predicate checks driver availability, including a seated host.
        int sim=at<int>(owners,4*i);
        if ((sim!=0 && sim!=me) || !eligible(s,i)) continue;
        if (multi && (!api->Simulator || api->Simulator(s,candidate)!=sim)) continue;
        // For a guest, Dirt Town queues a request to the host for a remote
        // machine. The game alone decides when and whether control changes.
        enter(s,i);
        if (api->Controlled(s)==candidate) switched(s,candidate);
        else if (multi && at<int>(s,requested)==static_cast<int>(i)) {
            waiting={s,candidate,me,static_cast<int>(i),GetTickCount64()};
            api->Toast("Seat requested. Waiting for host.");
        }
        else api->Toast("QuickCab could not enter that machine.");
        return;
    }
    api->Toast(pick.token ? "That seat is no longer available." :
        (walking ? "No available machine on this site." : "No other machine available."));
}
static void fault() {
    disabled=true;
    resetCameraRequest();
    closeMenu();
    api->Log(id,"Stopped after a game interface error. Check your build.");
    api->Toast("QuickCab disabled. Check mods/modloader.log.");
}
static void tick(uintptr_t site) {
    if (disabled) return;
    __try {
        const ULONGLONG now=GetTickCount64();
        if (site!=lastSite || now-lastTime>1500) { closeMenu(); queued={}; resetCameraRequest(); }
        observe(site,now);
        if (queued.token) {
            auto action=queued; queued={};
            if (now-action.time<600 && foreground()) cycle(site,1,action);
        }
        if (visible && (!foreground() || down(VK_ESCAPE) || !site || now-lastFrame>1000)) closeMenu();
        if (visible && now-refreshed>=150) refresh(site,now);
        bool tab=down(VK_TAB);
        if (site!=lastSite || now-lastTime>500) key.held=tab;
        lastSite=site;
        lastTime=now;
        if (!tab) { key.held=false; return; }
        if (key.held) return;
        DWORD pid=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        bool shift=down(VK_SHIFT);
        int d=key.poll(tab,pid==GetCurrentProcessId(),
            down(VK_MENU)||down(VK_LWIN)||down(VK_RWIN), down(VK_CONTROL),
            shift,shift && setting("shift reverse",false));
        if (d && visible) closeMenu();
        else if (d<0) cycle(site,d);
        else if (d>0 && site && at<int>(site,mode)==2) {
            visible=true; lastFrame=now; selected=-1; scroll=true;
            refresh(site,now);
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { fault(); }
}
static void start(const MLApi* a) {
    if (!a) return;
    api=a;
    __try {
        if (!compatible(a)) {
            a->Log(id,"Inactive. Requires unmodified game build %s and SDK v5.",build);
            return;
        }
        eligible=reinterpret_cast<Eligible>(a->game+eligibleRva);
        enter=reinterpret_cast<Enter>(a->game+enterRva);
        if (!a->ImGui || !a->FreeMouse || !a->Subscribe(id,ML_FRAME,reinterpret_cast<void*>(&frame)) ||
            !a->Subscribe(id,ML_TICK,reinterpret_cast<void*>(&tick))) {
            disabled=true;
            a->Log(id,"Inactive. Requires the HUD and simulation tick events.");
            return;
        }
        cameraEnabled=checkedCamera(a) && a->Subscribe(id,ML_CAMERA,reinterpret_cast<void*>(&onCamera));
        if (!cameraEnabled) a->Log(id,"Camera event or build check unavailable. Using standard camera travel.");
        a->Log(id,"1.3.0 ready on %s. Tab for vehicles. Camera support: %s.",build,cameraEnabled?"ready":"off");
    } __except(EXCEPTION_EXECUTE_HANDLER) { disabled=true; }
}
}
#ifndef QUICKCAB_TEST
BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason==DLL_PROCESS_ATTACH) qc::start(MLBind());
    return TRUE;
}
#endif
