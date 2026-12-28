// Menu coordinates inside the handset display, in design pixels.
static void paintRadioFace(float screenX) {
    // Twice the resource crop (186,18)..(414,582). The live LCD replaces the
    // photographed UI from (232,275) to (368,503) on the original 600px square.
    constexpr float bodyW=456, bodyH=1128;
    const float scale=(std::min)(.88f,.95f/(bodyW*screenX));
    const float dx=screenX*scale, dy=scale/1080.f;
    const float left=1.f-bodyW*dx-22.f*screenX;
    const float top=(1.f-bodyH*dy)*.5f+.09f*(1.f-look::ease(look::openedAt,look::openMs));
    hud->handset(left,top,bodyW*dx,bodyH*dy);
    constexpr float faceX=92, faceY=514, w=272, h=456;
    const look::Canvas at{left+faceX*dx,top+faceY*dy,dx,dy};
    at.rect(0,0,w,h,look::panel);
    at.rect(0,0,w,32,look::bar);
    at.text(L"FLORINIDA FR",11,7,16,look::ink,1);
    at.text(unit?unit->label:signIn<=SignIn::Departments?L"RADIO":agency::current().code,w-38,8,14,look::gold,1,2);
    for(int i=0;i<4;++i) at.rect(w-29+5.f*i,20-4.f*i,3,4.f*(i+1),look::ink);
    at.rect(0,32,w,48,look::slot);
    at.rect(0,80,w,2,look::gold);
    const auto& rows=choices(state);
    const std::wstring heading=title();
    const float headX=at.icon(look::pageIcon(menu),25,56,28)?46.f:11.f,headW=w-headX-46;
    if(fitLabel(heading,headW,19)==heading) at.text(heading,headX,46,19,look::ink,1);
    else {
        const auto header=wrapHud(heading,headW,16,2);
        float lineY=header.size()==1?48.f:38.f;
        for(const auto& line:header) { at.text(line,headX,lineY,16,look::ink,1); lineY+=19; }
    }
    at.text(std::to_wstring(selected+1)+L"/"+std::to_wstring(rows.size()),w-10,49,15,look::gold,1,2);
    float y=91;
    auto lines=[&](std::wstring message,bool strong,size_t maxLines){
        for(auto& line:wrapHud(std::move(message),w-24,16,maxLines)) {
            at.text(line,12,y,16,strong?look::ink:look::muted,strong?1:0); y+=20;
        }
    };
    if(menu==Page::Radio && state>=State::Offer) {
        lines(stop().location,true,2);
        if(state==State::EnRoute && !routeDistance.empty()) lines(routeDistance,false,1);
    }
    lines(detail(),false,5);
    y+=8;
    // Every selected row has room for two lines, including long workshop and booking actions.
    const size_t capacity=static_cast<size_t>((std::max)(1,int((h-38-y)/45)));
    const size_t first=selected>=capacity?selected-capacity+1:0;
    const float rowsY=y;
    const size_t last=(std::min)(rows.size(),first+capacity);
    for(size_t i=first;i<last;++i) at.round(6,rowsY+45*float(i-first)+2,w-12,41,7,look::slot);
    if(selected>=first && selected<last) {
        static look::Glide glide;
        const bool dim=rows[selected].tool==Tool::Soon || !guideFor(rows[selected]).why.empty();
        const float lit=glide.follow((uint64_t(menu)<<32|uint64_t(state)<<24|first)+1,rowsY+45*float(selected-first));
        at.round(6,lit+2,w-12,41,7,dim?0x3a4a66ff:look::chosen);
        at.rect(6,lit+10,3,25,look::gold);
    }
    for(size_t i=first;i<last;++i,y+=45) {
        const bool active=i==selected;
        const bool soon=rows[i].tool==Tool::Soon,dim=soon || !guideFor(rows[i]).why.empty();
        // The number is the keyboard's Alt shortcut. A pad has no use for it.
        const bool numbered=!padInUse || !shapeDraw;
        const bool drawn=at.icon(look::rowIcon(rows[i],i),numbered?36.f:29.f,y+22.5f,23,!dim);
        if(numbered) at.text(std::to_wstring(i+1),drawn?17.f:22.f,y+(drawn?16.f:14.f),drawn?11.f:14.f,active?look::white:look::muted,1,1);
        const float size=soon?15.f:17.f;
        const auto wrapped=wrapHud(menuRowLabel(rows[i],i),rows[i].tool==Tool::Navigate?200.f:209.f,size,2);
        float lineY=y+(wrapped.size()>1?4.f:13.f);
        for(const auto& line:wrapped) {
            at.text(line,52,lineY,size,active?look::white:dim?0x8592a8ff:look::ink,active); lineY+=18;
        }
        if(rows[i].tool==Tool::Navigate) at.text(L">",w-14,y+13,16,active?look::white:look::gold,1,2);
    }
    at.rect(0,h-34,w,34,look::bar);
    at.rect(0,h-34,w,1,look::line);
    const wchar_t* extra=menu==Page::Lighting?L"Cycle":L"Bind";
    float x=at.hint(look::chooseBind(),L"Select",10,h-26,18);
    if(padInUse && shapeDraw) {
        x=at.hint(look::backBind(),L"Back",x,h-26,18);
        at.hint({L"F3",padBind},menu==Page::Hotkeys?L"Bind":L"Hold: bind",x,h-26,18);
    } else {
        x=at.hint({menu==Page::Lighting?L"F2":L"F3",0},extra,x,h-26,18);
        at.hint({L"Alt",0},L"+ row",x,h-26,18);
    }
}
