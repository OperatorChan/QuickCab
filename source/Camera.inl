// Included in namespace qc. Only for public 27535554. The loader passes
// the local view record (fourth argument) BEFORE the game updates the camera.
// Check the entry, the follow-camera path and the game's own reset path.
constexpr uintptr_t cameraUpdate=0x946BB0, followCheck=0x942FD3, resetCheck=0x94393C;
constexpr uintptr_t viewRecord=0x35800;
static bool checkedCamera(const MLApi* a) {
    return tag(a->game+cameraUpdate)==0x91b4d823u &&
           tag(a->game+followCheck)==0x544613c9u &&
           tag(a->game+resetCheck)==0xf6c6eac4u;
}
struct CameraRequest {
    uintptr_t site{}, machine{};
    ULONGLONG armedAt{};
};
// Take a copy and release the lock before calling the loader. No retained
// camera pointers or dereferences of previous machines.
static SRWLOCK cameraLock=SRWLOCK_INIT;
static CameraRequest cameraRequest{};
static std::atomic_bool cameraEnabled{false};

static CameraRequest exchangeCamera(CameraRequest next) {
    AcquireSRWLockExclusive(&cameraLock);
    const auto old=cameraRequest;
    cameraRequest=next;
    ReleaseSRWLockExclusive(&cameraLock);
    return old;
}
static void resetCameraRequest() { exchangeCamera({}); }
static void armCamera(uintptr_t site,uintptr_t machine) {
    if (cameraEnabled && setting("instant camera",true))
        exchangeCamera({site,machine,GetTickCount64()});
    else resetCameraRequest();
}
static void onCamera(uintptr_t view) {
    if (!cameraEnabled) return;
    auto request=exchangeCamera({});
    if (!request.site || !request.machine || !view || view!=request.site+viewRecord ||
        GetTickCount64()-request.armedAt>1000) return;
    __try {
        const auto site=view-viewRecord;
        if (at<int>(site,mode)!=2 || api->Controlled(site)!=request.machine) return;
        // Leave photo/free views alone. Have Dirt Town rebuild the camera
        // from its new target by dropping the same history it drops on a
        // view reset. Keep cab/chase preference, zoom and controls intact.
        if (at<uint32_t>(view,0)>1 || at<uint8_t>(view,0x24)>1 ||
            at<uint8_t>(view,0x274)>1) return;
        *reinterpret_cast<uint8_t*>(view+0x24)=0;
        *reinterpret_cast<uint8_t*>(view+0x274)=0;
        *reinterpret_cast<uint32_t*>(view+0x2CC)=0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        cameraEnabled=false;
        api->Log(id,"Camera reset unavailable. Keeping normal camera travel for this session.");
    }
}
