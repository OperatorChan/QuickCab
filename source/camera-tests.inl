static void cameraTests() {
    cameraEnabled=true; reject=false; busy=-1; simOverride=-1;
    local=0; network=false; put(online,uint8_t(0)); put(player,0);
    put(mode,2); put(requested,-1); waiting={}; resetCameraRequest();
    const uintptr_t v=s+viewRecord;
    auto seed=[](uint32_t kind) {
        put(viewRecord,kind);
        put(viewRecord+0x24,uint8_t(1));
        put(viewRecord+0x274,uint8_t(1));
        put(viewRecord+0x2cc,uint32_t(33));
    };
    auto untouched=[&]() {
        assert(at<uint8_t>(v,0x24)==1 && at<uint8_t>(v,0x274)==1 && at<uint32_t>(v,0x2cc)==33);
    };
    auto reset=[&]() {
        assert(!at<uint8_t>(v,0x24) && !at<uint8_t>(v,0x274) && !at<uint32_t>(v,0x2cc));
    };
    for (uint32_t kind:{0u,1u}) {
        memset(site+viewRecord,0x55,0x300);
        seed(kind);
        uint8_t expected[0x300];
        memcpy(expected,site+viewRecord,sizeof expected);
        expected[0x24]=expected[0x274]=0;
        memset(expected+0x2cc,0,4);
        check(3,1,0);
        onCamera(v); reset();
        assert(!memcmp(site+viewRecord,expected,sizeof expected));
        seed(kind); onCamera(v); untouched();
    }
    seed(2); check(3,1,0); onCamera(v); untouched();
    seed(0); check(3,1,0); onCamera(v+8); untouched();
    check(3,1,0); put(current,6); onCamera(v); untouched();
    check(3,1,0); cameraRequest.armedAt-=1001; onCamera(v); untouched();
    cameraEnabled=false; check(3,1,0); onCamera(v); untouched();
    cameraEnabled=true;
    auto original=fake.Setting;
    fake.Setting=[](const char*,const char* name,char* value,int size) {
        return strcmp(name,"instant camera") ? 0 : snprintf(value,size,"false");
    };
    check(3,1,0); onCamera(v); untouched();
    fake.Setting=[](const char*,const char* name,char* value,int size) {
        return strcmp(name,"show names") ? 0 : snprintf(value,size,"false");
    };
    put(current,3); *message=0; cycle(s,1); onCamera(v); reset(); assert(!*message);
    fake.Setting=original;
    seed(0); guestAsk(); onCamera(v); untouched();
    put(requested,-1); observe(s,waiting.started+600); onCamera(v); untouched();
    guestAsk(); owner[0]=2; put(current,0); put(requested,-1);
    observe(s,waiting.started+300); onCamera(v); reset();
    owner[0]=0; resetCameraRequest();
    puts("PASS: one-shot camera reset, view and target guards, settings, host approval and denial.");
}
