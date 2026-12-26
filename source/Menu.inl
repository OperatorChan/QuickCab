static void drawMenu(const MLImGui& g) {
    namespace I=ImGui;
    const ImVec2 screen=I::GetIO().DisplaySize;
    if (screen.x<300 || screen.y<200 || I::GetIO().WantTextInput) { closeMenu(); return; }
    const float k=(std::min)({(std::clamp)(g.scale,0.82f,1.6f),screen.x/660,screen.y/344});
    const float w=620*k;
    float content=0;
    for (int j=0;j<used;j++) content+=(*rows[j].riders?68:47)*k;
    float body=(std::clamp)(content,96*k,(std::min)(420*k,screen.y-180*k));
    float h=body+145*k;
    const auto ink=IM_COL32(247,245,236,255),muted=IM_COL32(178,188,194,255);
    const auto gold=IM_COL32(255,197,68,255),mint=IM_COL32(116,226,172,255);
    const auto dim=IM_COL32(112,127,140,255),amber=IM_COL32(255,170,109,255);
    const auto bg=IM_COL32(22,29,35,252);
    float scale=I::GetStyle().FontScaleMain*I::GetStyle().FontScaleDpi;
    if (scale<0.05f) scale=1;
    int accept=-1; bool cancel=false;
    if (used && (I::IsKeyPressed(ImGuiKey_DownArrow) || I::IsKeyPressed(ImGuiKey_UpArrow))) {
        int dir=I::IsKeyDown(ImGuiKey_UpArrow)?-1:1;
        selected=(selected+dir+used)%used; scroll=true;
    }
    if (I::IsKeyPressed(ImGuiKey_Enter,false) || I::IsKeyPressed(ImGuiKey_KeypadEnter,false)) accept=selected;
    if (I::IsKeyPressed(ImGuiKey_Escape,false)) cancel=true;
    I::SetNextWindowSize({w,h});
    I::SetNextWindowPos({screen.x*.5f,screen.y*.48f},ImGuiCond_Always,{.5f,.5f});
    I::PushStyleVar(ImGuiStyleVar_WindowRounding,13*k);
    I::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
    I::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0);
    I::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,0});
    I::PushStyleVar(ImGuiStyleVar_ScrollbarSize,9*k);
    I::PushStyleColor(ImGuiCol_WindowBg,bg);
    I::PushStyleColor(ImGuiCol_ChildBg,bg);
    I::PushStyleColor(ImGuiCol_ScrollbarGrab,dim);
    I::PushStyleColor(ImGuiCol_ScrollbarBg,bg);
    auto flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|
        ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoNav|ImGuiWindowFlags_NoScrollWithMouse;
    if (I::Begin("QuickCab###QuickCabPicker",nullptr,flags)) {
        auto textAt=[&](float x,float y,float width,float size,ImU32 color,const char* str,void* face) {
            I::PushFont(static_cast<ImFont*>(face),size*k/scale);
            auto dl=I::GetWindowDrawList();
            dl->PushClipRect({x,y-2*k},{x+width*k,y+(size+6)*k},true);
            dl->AddText({x,y},color,str);
            dl->PopClipRect();
            I::PopFont();
        };
        auto dl=I::GetWindowDrawList();
        auto p=I::GetWindowPos();
        const float x=p.x, y=p.y;
        dl->AddRectFilled({x+21*k,y+19*k},{x+26*k,y+44*k},gold,2*k);
        textAt(x+37*k,y+16*k,250,25,ink,"Vehicles on site",g.font_bold);
        char countLabel[80];
        snprintf(countLabel,sizeof countLabel,"%d available  /  %d total",available,used);
        textAt(x+344*k,y+23*k,212,16,muted,countLabel,g.font_regular);
        I::SetCursorPos({569*k,13*k});
        cancel|=I::InvisibleButton("close",{36*k,36*k});
        auto cross=I::IsItemHovered()?gold:muted;
        dl->AddLine({x+581*k,y+25*k},{x+593*k,y+37*k},cross,2*k);
        dl->AddLine({x+593*k,y+25*k},{x+581*k,y+37*k},cross,2*k);
        textAt(x+23*k,y+65*k,54,13,muted,"NO.",g.font_bold);
        textAt(x+82*k,y+65*k,215,13,muted,"MACHINE",g.font_bold);
        textAt(x+345*k,y+65*k,254,13,muted,"DRIVER",g.font_bold);
        I::SetCursorPos({10*k,89*k});
        if (I::BeginChild("fleet",{600*k,body},0,ImGuiWindowFlags_NoNav|ImGuiWindowFlags_NoSavedSettings)) {
            auto listDraw=I::GetWindowDrawList();
            if (!used) {
                auto a=I::GetCursorScreenPos();
                textAt(a.x+15*k,a.y+32*k,535,17,muted,"No drivable vehicles on this site.",g.font_regular);
            }
            for (int j=0;j<used;j++) {
                auto& r=rows[j];
                auto a=I::GetCursorScreenPos();
                float rh=(*r.riders?68:47)*k;
                I::PushID(static_cast<int>(r.choice.slot));
                bool hit=I::InvisibleButton("vehicle",{588*k,rh});
                bool hover=I::IsItemHovered();
                if (hit && r.free) accept=j;
                if (hover && r.free) I::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (scroll && j==selected) I::SetScrollHereY(.5f);
                if (I::IsItemVisible()) {
                    bool focus=j==selected || hover;
                    auto fill=focus?IM_COL32(51,63,70,255):IM_COL32(32,41,48,255);
                    listDraw->AddRectFilled({a.x,a.y+1*k},{a.x+588*k,a.y+rh-2*k},fill,6*k);
                    if (j==selected) listDraw->AddRectFilled({a.x,a.y+8*k},{a.x+3*k,a.y+rh-9*k},gold,1*k);
                    char num[20]; snprintf(num,sizeof num,"%02llu",r.choice.slot+1);
                    textAt(a.x+13*k,a.y+14*k,51,15,muted,num,g.font_mono);
                    textAt(a.x+72*k,a.y+12*k,237,18,ink,r.name,g.font_bold);
                    ImU32 tone=r.here?gold:r.free?mint:r.taken?amber:muted;
                    listDraw->AddCircleFilled({a.x+324*k,a.y+22*k},4*k,tone);
                    textAt(a.x+335*k,a.y+13*k,244,17,tone,r.driver,g.font_regular);
                    if (*r.riders) {
                        char extra[sizeof r.riders+20]; snprintf(extra,sizeof extra,"Passengers   %s",r.riders);
                        textAt(a.x+72*k,a.y+39*k,498,15,muted,extra,g.font_regular);
                    }
                    if (hover && (strlen(r.name)>20 || strlen(r.driver)>20 || *r.riders)) {
                        I::BeginTooltip();
                        I::PushTextWrapPos(I::GetCursorPosX()+(std::min)(480*k,screen.x*0.75f));
                        I::TextUnformatted(r.name); I::TextUnformatted(r.driver);
                        if (*r.riders) I::Text("Passengers   %s",r.riders);
                        I::PopTextWrapPos();
                        I::EndTooltip();
                    }
                }
                I::PopID();
            }
            scroll=false;
        }
        I::EndChild();
        textAt(x+23*k,y+h-37*k,423,15,muted,"Click a free seat   /   Up & Down to select   /   Enter to drive",g.font_regular);
        textAt(x+505*k,y+h-37*k,108,15,gold,"Tab to close",g.font_bold);
    }
    I::End();
    I::PopStyleColor(4); I::PopStyleVar(5);
    if (cancel) closeMenu();
    else if (accept>=0) choose(accept);
}
static void frame(uintptr_t site) {
    if (!visible || disabled) return;
    if (site!=lastSite || !foreground()) { closeMenu(); return; }
    MLImGui g{};
    if (!api->ImGui(&g) || !g.context || !g.alloc || !g.free) {
        closeMenu(); api->Toast("QuickCab needs the loader HUD."); return;
    }
    lastFrame=GetTickCount64();
    ImGui::SetAllocatorFunctions(g.alloc,g.free,g.user);
    ImGui::SetCurrentContext(static_cast<ImGuiContext*>(g.context));
    api->FreeMouse(id,1);
    drawMenu(g);
}
