static void pickerTests() {
    reject=false; join(2); put(current,5);
    unsigned char flags[8]{};
    put(seated,flags); put(seated+8,8ull);
    static uint8_t walkers[3][0x1240]{};
    for (int f=0;f<3;f++) {
        machines[3+f]=reinterpret_cast<uintptr_t>(walkers[f]);
        int passenger=f==1 ? 0:-1;
        memcpy(walkers[f]+0x1200,&passenger,4);
    }
    struct Name { int who,pad; const char* p; uint64_t len; char buf[16]; };
    static_assert(sizeof(Name)==40);
    Name roster[]={{0,0,"Morgan",6,{}},{1,0,"Sam",3,{}},{2,0,"Alex",4,{}}};
    put(players,roster); put(players+8,3ull);
    fake.MachineName=[](uintptr_t m,char* out,int len){
        if (m>100) return snprintf(out,len,"walker_%d",int(m==machines[3]?0:m==machines[4]?1:2));
        return snprintf(out,len,"%s",m==11?"crawler_excavator":m==16?"wheel_loader":"dump_truck");
    };
    drivable=[](uintptr_t m){return m==11 || m==16 || m==17;};
    flags[0]=flags[7]=1;
    busy=0; visible=true; refresh(s,100);
    assert(used==3 && available==1 && selected==1);
    assert(!strcmp(rows[0].driver,"Morgan") && !strcmp(rows[0].riders,"Sam"));
    assert(!strcmp(rows[1].driver,"Available") && !strcmp(rows[2].driver,"Sam"));
    assert(!strcmp(rows[0].name,"Crawler excavator"));
    choose(0); assert(visible && !queued.token);
    roster[0].len=0; refresh(s,200); assert(!strcmp(rows[0].driver,"Player 0"));
    roster[0].len=6;
    owner[6]=2; put(current,6); refresh(s,300);
    assert(rows[1].here && !strcmp(rows[1].driver,"Alex (you)"));
    owner[6]=0; put(current,5); refresh(s,400);
    choose(1); assert(queued.token==16 && !visible);
    flags[6]=1; cycle(s,1,queued); assert(entered==0);
    flags[6]=0; machines[6]=20; cycle(s,1,queued); assert(entered==0);
    machines[6]=16; cycle(s,1,queued); assert(entered==1 && waiting.slot==6);
    queued={}; join(2); visible=true; refresh(s,500);
    puts("PASS: names, passengers, missing names, local seat, occupancy, replaced machines and selection.");
    namespace I=ImGui;
    auto ctx=I::CreateContext();
    auto& io=I::GetIO();
    io.IniFilename=nullptr; io.LogFilename=nullptr;
    io.DisplaySize={1280,720}; io.DeltaTime=1.0f/60;
    unsigned char* tex=nullptr; int tw=0,th=0;
    io.Fonts->GetTexDataAsRGBA32(&tex,&tw,&th);
    MLImGui g{}; g.context=ctx; g.scale=1;
    auto draw=[&]() {
        I::NewFrame(); drawMenu(g); I::Render();
        assert(I::GetDrawData()->TotalVtxCount>0);
    };
    draw(); draw();
    io.AddKeyEvent(ImGuiKey_Enter,true); draw();
    assert(!visible && queued.token==16);
    io.AddKeyEvent(ImGuiKey_Enter,false); queued={};
    visible=true; refresh(s,600);
    for (int j=3;j<55;j++) { rows[j]=rows[1]; rows[j].choice.slot=10+j; }
    used=55; selected=54; scroll=true;
    draw(); draw();
    io.AddKeyEvent(ImGuiKey_DownArrow,true); draw();
    assert(selected==0);
    io.AddKeyEvent(ImGuiKey_DownArrow,false); draw();
    io.AddKeyEvent(ImGuiKey_Escape,true); draw();
    assert(!visible && !queued.token);
    io.AddKeyEvent(ImGuiKey_Escape,false);
    visible=true; refresh(s,700);
    io.AddMousePosEvent(520,392); draw(); draw();
    io.AddMouseButtonEvent(0,true); draw();
    io.AddMouseButtonEvent(0,false); draw();
    assert(!visible && queued.token==16);
    queued={}; visible=true; used=0; selected=-1; io.DisplaySize={800,450}; draw();
    closeMenu();
    I::DestroyContext(ctx);
    puts("PASS: headless ImGui, Enter, 55 vehicles, wrap, Escape, mouse selection and empty list.");
}
