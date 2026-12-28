static const HudApi* hud;
static void (*tabletFrame)(float,float,float,float)=nullptr;
static void (*screenItems)(float,float,float,float)=nullptr; // the following items go on the car's laptop; w 0 ends
static FlorinidaDashFn dashUnits=nullptr; // the radar and plate reader; null in an older renderer
static void (*cameraMark)(float,float,float,float)=nullptr;
static bool hudVisible;
// In 1080p pixels. Both units and the gaps under them take dashHeight above the status strip.
static float dashWidth(float sx){return (std::min)(400.f,.92f/sx);}
static float dashHeight(float sx){return dashWidth(sx)*(FlorinidaRadarAspect+FlorinidaReaderAspect)+12;}

static void clearHud() {
    if(hudVisible && hud) hud->clear();
    hudVisible=false;
}
static void paintSwitchHint(float sx,float sy,float top);
// 0.8.0: an open wheel queues its snapshot between the HUD draw and publish (a refusing renderer closes it).
static void publishHud() {
    if(actionWheel::active()) {
        if(actionWheel::switchHint) { // above the wheel, whose radius is .32 of the height
            RECT client{};GetClientRect(actionWheel::window,&client);
            const float sx=client.right>0 && client.bottom>0?float(client.bottom)/(1080.f*client.right):1.f/1920.f;
            constexpr float sy=1.f/1080.f,top=132.f;
            paintSwitchHint(sx,sy,top);
        }
        actionWheel::paint();
    }
    hud->publish();
}

static std::wstring menuRowLabel(const Choice& row,size_t i) {
    if(menu==Page::Radio && state==State::Scene && row.tool==Tool::None && i==0) return stop().radioAction;
    if(row.tool==shown && shown==Tool::Show) return L"Hide XYZ";
    if(row.tool==shown && shown==Tool::ShowH) return L"Hide XYZH";
    if(row.tool==Tool::Character) return dialCharacters[dialIndex]==L'<'?L"Delete last":std::wstring(L"Add   ")+dialCharacters[dialIndex];
    return row.label;
}
// Conservative Segoe UI advances keep radio and terminal text inside each column.
static float hudAdvance(wchar_t c,float px) {
    if(c==L' ') return .31f*px;
    if(wcschr(L"ilI.,:!|'()",c)) return .35f*px;
    if(wcschr(L"MWmw@%&#",c)) return .92f*px;
    return (iswupper(c)?.74f:.61f)*px;
}
static std::wstring fitLabel(const std::wstring& label,float width,float px) {
    float used=0;
    size_t end=0;
    for(;end<label.size();++end) {
        used+=hudAdvance(label[end],px);
        if(used>width) break;
    }
    if(end==label.size()) return label;
    while(end && used+px>width) used-=hudAdvance(label[--end],px);
    return label.substr(0,end)+L"…";
}
static std::vector<std::wstring> wrapHud(std::wstring value,float width,float px,size_t maxLines) {
    std::vector<std::wstring> lines;
    while(!value.empty() && lines.size()<maxLines) {
        float used=0;
        size_t end=0,space=0;
        for(;end<value.size() && value[end]!=L'\n';++end) {
            used+=hudAdvance(value[end],px);
            if(used>width) break;
            if(value[end]==L' ') space=end;
        }
        if(end<value.size() && value[end]!=L'\n' && space) end=space;
        if(end<value.size() && lines.size()+1==maxLines) {lines.push_back(fitLabel(value,width,px));break;}
        if(end==0 && value.front()!=L'\n') end=1;
        lines.push_back(value.substr(0,end));
        value.erase(0,end);
        value.erase(0,value.find_first_not_of(L" \n"));
    }
    return lines;
}
#include "ui-kit.inc"
#include "radio-face.inc"
static void paintSwitchHint(float sx,float sy,float top) {
    const look::Canvas at{.5f-150*sx,top*sy,sx,sy};
    at.round(0,0,300,40,9,look::panel);
    at.rect(12,38,276,2,look::gold);
    const wchar_t letter=actionWheel::switchHint[0];
    const UINT button=!actionWheel::controller()?0:letter==L'A'?XINPUT_GAMEPAD_A:letter==L'Y'?XINPUT_GAMEPAD_Y:XINPUT_GAMEPAD_X;
    if(button && shapeDraw)at.buttons(button,13,6,28);
    else at.key(actionWheel::switchHint,13,6,28);
    at.text(std::wstring(L"NEXT PAGE:  ")+actionWheel::nextName(),56,9,21,look::white,1);
}

static std::wstring printedDate(const std::wstring& iso) {
    if(iso.size()!=10 || iso[4]!=L'-' || iso[7]!=L'-') return iso;
    return iso.substr(5,2)+L"/"+iso.substr(8,2)+L"/"+iso.substr(0,4);
}

static void paintLicense(float screenX,const terminal::HeldLicense& card) {
    constexpr float width=728.f,height=424.f;
    const float scale=(std::min)(1.f,.94f/(width*screenX));
    const float dx=screenX*scale,dy=scale/1080.f;
    const float left=(1.f-width*dx)/2,top=(1.f-(height+54)*dy)/2;
    auto rect=[&](float x,float y,float w,float h,uint32_t color){
        hud->rect(left+x*dx,top+y*dy,w*dx,h*dy,color);
    };
    auto text=[&](const std::wstring& value,float x,float y,float px,uint32_t color,int font=0){
        hud->text(value.c_str(),left+x*dx,top+y*dy,px*dy/.06f,color,0,font);
    };
    constexpr uint32_t green=0x12554cff, ink=0x152f32ff;
    auto field=[&](const wchar_t* label,const std::wstring& value,float x,float y,float maxWidth){
        text(label,x,y,13,green,1);
        float units=0;
        for(const auto c:value) units+=hudAdvance(c,1.f);
        const float size=units>0?(std::min)(20.f,maxWidth/units):20.f;
        text(value,x,y+16,size,ink,1);
    };
    hud->licensePaper(left,top,width*dx,height*dy);
    text(L"Leonida",23,9,49,green,2);
    text(L"DRIVER LICENSE",249,26,28,green,1);
    rect(22,68,width-44,2,0x286a6055);
    constexpr float photoX=24,photoY=91,photoW=168,photoH=224;
    rect(photoX-2,photoY-2,photoW+4,photoH+4,0x89aba3ff);
    rect(photoX,photoY,photoW,photoH,0xd5e4dcff);
    text(L"PHOTO",photoX+53,photoY+84,17,green,1);
    text(L"Unavailable",photoX+37,photoY+112,17,ink);
    if(card.subject.portrait)hud->portrait(card.subject.token,left+photoX*dx,top+photoY*dy,photoW*dx,photoH*dy,0,0,0,0);
    const auto& d=card.document;
    field(L"DLN",d.number,215,85,299);
    field(L"CLASS",d.licenseClass,565,85,135);
    text(fitLabel(d.last,475,33),214,133,33,ink,1);
    text(fitLabel(d.first,475,24),215,171,24,ink);
    field(L"ADDRESS",d.address,215,209,477);
    field(L"DATE OF BIRTH",printedDate(d.dob),215,261,184);
    field(L"SEX",d.sex,408,261,75);
    field(L"HEIGHT",d.height,528,261,163);
    rect(22,327,width-44,1,0x286a6077);
    field(L"ISSUED",printedDate(d.issued),24,340,173);
    field(L"EXPIRES",printedDate(d.expires),215,340,177);
    field(L"RESTRICTIONS",d.restrictions,402,340,155);
    field(L"ENDORSEMENTS",d.endorsements,566,340,143);
    text(L"STATE OF LEONIDA   /   MOTOR VEHICLE DIVISION",24,394,13,green,1);
    const look::Canvas at{left,top,dx,dy};
    at.round(10,height+7,width-20,40,9,look::panel);
    at.hint(look::chooseBind(),patrol::mdcInReach()?L"Verify in MDT":L"Verify by radio",24,height+15,24,look::ink);
    at.hint(look::backBind(),L"Back",width-112,height+15,24);
}

#include "ticket-form.inc"
#include "body-cam.inc"

static std::wstring unitStatus() {
    if(state==State::Off) return L"Off duty";
    if(patrol::trafficPursuit()) return L"In call  /  Pursuit";
    if(state==State::Busy) return L"Busy";
    if(state<State::EnRoute) return L"Available";
    return L"In call  /  "+subjectOf(stop());
}
// the choices stand beside the person as the game's own action list does. A thin line with a
// node per row, the key on the highlighted row, white capitals with a dark edge, rows further up or down faded. What the
// person says is a subtitle. Nothing is boxed and no radio is drawn.
static void paintConversation(float sx) {
    constexpr float sy=1.f/1080.f,row=42.f,size=25.f;
    constexpr size_t most=6;
    const float middle=.5f/sx;
    auto rect=[&](float x,float y,float w,float h,uint32_t color){hud->rect(x*sx,y*sy,w*sx,h*sy,color);};
    auto text=[&](const std::wstring& value,float x,float y,float px,uint32_t color,int align){
        const uint32_t edge=0x0a0a0c00u|((color&0xffu)*7u/8u);
        for(const auto& o:{std::pair<float,float>{-1.6f,0.f},{1.6f,0.f},{0.f,-1.6f},{0.f,1.6f},{1.3f,1.3f}})
            hud->text(value.c_str(),(x+o.first)*sx,(y+o.second)*sy,px*sy/.06f,edge,align,1);
        hud->text(value.c_str(),x*sx,y*sy,px*sy/.06f,color,align,1);
    };
    auto disc=[&](float x,float y,float r,uint32_t color){ // an octagon from three bars
        rect(x-r,y-r*.45f,2*r,r*.9f,color);rect(x-r*.45f,y-r,r*.9f,2*r,color);rect(x-r*.75f,y-r*.75f,r*1.5f,r*1.5f,color);
    };
    const auto& rows=choices(state);
    const size_t shownRows=(std::min)(rows.size(),most);
    const size_t first=rows.size()<=most || !selected?0:(std::min)(selected-1,rows.size()-most);
    const float x=(std::min)(middle+190.f,1.f/sx-430.f),top=392.f;
    // Allow dialogue to use the available width. hudAdvance() allows .74 of the
    // height per capital. The same shot measures about .50. Lines may use the room up to the screen edge, 620 at most,
    // and a longer one takes a second line instead of losing its end.
    constexpr float estimate=1.3f; // hudAdvance() width over drawn width, kept below the measured 1.4
    const float room=(std::min)(620.f,1.f/sx-x-34.f-24.f)*estimate;
    std::vector<std::vector<std::wstring>> labels;
    std::vector<float> at;
    float end=top;
    for(size_t k=0;k<shownRows;++k){
        std::wstring label=rows[first+k].label;
        for(auto& c:label)c=towupper(c);
        labels.push_back(wrapHud(label,room,size+4.f,2)); // measured as the larger, selected row: nothing jumps
        if(labels.back().empty())labels.back().push_back(L"");
        at.push_back(end);
        end+=row+(labels.back().size()>1?size+3.f:0.f);
    }
    if(shownRows>1){
        rect(x-2.2f,top,4.4f,at.back()-top,0x0a0a0c78);
        rect(x-1.f,top,2.f,at.back()-top,0xffffffb4);
    }
    for(size_t k=0;k<shownRows;++k){
        const size_t i=first+k;
        const float y=at[k];
        const bool active=i==selected,faded=!active && ((k==0 && first>0) || (k+1==shownRows && i+1<rows.size()));
        if(active){
            const look::Bind pick{keyLabel(keys[Select]),look::chooseBind().chord};
            if(pick.buttons())look::Canvas{0,0,sx,sy}.buttons(pick.chord,x-look::buttonsWidth(pick.chord,36)*.5f,y-18,36);
            else {
            const auto key=pick.name();
            float units=0;for(const auto c:key)units+=hudAdvance(c,14.f);
            const float w=(std::max)(34.f,units+16.f);
            const float left=(std::min)(x-w*.5f,x+20.f-w); // a long key name grows away from the words
            rect(left-1.5f,y-15.f,w+3.f,30.f,0x0a0a0c8c);
            rect(left+2.f,y-17.f,w-4.f,34.f,0xffffffff);rect(left,y-15.f,w,30.f,0xffffffff);
            hud->text(key.c_str(),(left+w*.5f)*sx,(y-9.f)*sy,14.f*sy/.06f,0x15161aff,1,1);
            }
        }else{
            disc(x,y,8.f,faded?0x0a0a0c50:0x0a0a0cb4);disc(x,y,6.2f,faded?0xffffff5a:0xffffffff);
        }
        const float px=active?size+4.f:size;
        for(size_t l=0;l<labels[k].size();++l)
            text(labels[k][l],x+34.f,y-px*.62f+(size+3.f)*float(l),px,active?0xffffffff:faded?0xffffff66:0xffffffe6,0);
    }
    const std::wstring said=detail();
    if(!said.empty() && said!=L"Choose a question."){
        const float wide=(std::min)(900.f,.8f/sx)*estimate;
        const auto lines=wrapHud(said,wide,24,3);
        float y=905.f-30.f*float(lines.size());
        std::wstring who=title();
        for(auto& c:who)c=towupper(c);
        text(who,middle,y-24.f,15,0xf2cf86ff,1);
        for(const auto& line:lines){text(line,middle,y,24,0xffffffff,1);y+=30.f;}
    }
}
#include "field-cards.inc"
#include "tutorial.inc"
// How far a held prompt is, below the middle of the screen. The game's own prompt names the button.
static void paintHold(float sx,const patrol::HoldView& prompt){
    using A=patrol::Action;
    const wchar_t* what=prompt.action==A::KeepControl?L"KEEP CONTROL":prompt.action==A::Release?L"RELEASE":
        prompt.action==A::Search || prompt.action==A::SearchVehicle?L"SEARCH":prompt.action==A::MarkTowVehicle?L"MARK FOR TOW":
        prompt.action==A::EndTrafficStop?L"END STOP":L"KEEP HOLDING";
    const look::Canvas at{.5f,0,sx,1.f/1080.f};
    at.ring(0,800,34,prompt.part);
    at.text(L"HOLD",0,792,15,look::ink,1,1);
    at.text(what,0,848,15,look::ink,1,1);
}
static void paintMenu(HWND game) {
    if(!hud) return;
    RECT client{};
    GetClientRect(game,&client);
    // Layout in units of 1080p height. Preserve the proportions on ultrawide displays.
    float sx=client.right>0 && client.bottom>0 ? float(client.bottom)/(1080.f*client.right) : 1.f/1920.f;
    constexpr float sy=1.f/1080.f;
    constexpr float width=398, pad=15;
    float left=22;
    constexpr uint32_t paper=look::ink, muted=look::muted, accentGold=look::gold;
    float y=36;
    auto rect=[&](float x,float top,float w,float h,uint32_t color){
        hud->rect((left+x)*sx,top*sy,w*sx,h*sy,color);
    };
    auto text=[&](const std::wstring& value,float x,float top,float pixels,uint32_t color,int font=0,int align=0){
        hud->text(value.c_str(),(left+x)*sx,top*sy,pixels/(1080.f*.06f),color,align,font);
    };
    auto note=[&](std::wstring value,uint32_t color){
        while(!value.empty()){
            size_t n=(std::min)(value.size(),size_t(43));
            if(n<value.size()){
                auto space=value.rfind(L' ',n);
                if(space!=std::wstring::npos && space>0) n=space;
            }
            rect(0,y,width,23,0x0b1629f0);
            text(value.substr(0,n),pad,y+2,15,color);
            value.erase(0,n);
            value.erase(0,value.find_first_not_of(L' '));
            y+=23;
        }
    };
    if(state!=State::Off && (!opened || menu!=Page::MDT)) {
        const auto status=unitStatus();
        const uint32_t accent=status==L"Available"?0x75dab3ff:status==L"Busy"?0xf1ba65ff:0x77bdffff;
        const float x=0.024f/sx, top=681.f, w= (std::min)(342.f,.92f/sx);
        look::Canvas{left*sx,0,sx,sy}.round(x,top,w,32,6,0x0b1629e8);
        rect(x,top+6,3,20,accent);
        text(L"STATUS",x+12,top+8,13,accent,1);
        // A granted world interaction can still lose to the game's window
        // prompt. Keep the actual shortcut in the existing status strip.
        const bool towKey=!opened && displayedField.label && displayedField.action==patrol::Action::MarkTowVehicle &&
            (padInUse?chords[MarkTowKey]!=0:keys[MarkTowKey] && keys[MarkTowKey]!='F');
        const auto towText=towKey?pressFor(MarkTowKey)+L"  Mark for tow":std::wstring{};
        const float keyWidth=towKey?173.f:0.f;
        text(fitLabel(status,w-86-keyWidth,towKey?14.f:18.f),x+74,top+(towKey?8.f:5.f),towKey?14.f:18.f,paper,1);
        if(towKey)text(fitLabel(towText,keyWidth,14),x+w-10,top+8,14,accent,1,2);
        if(const auto lidar=patrol::lidarReading()) {
            const auto plate=[](const std::wstring& value,bool seen,wchar_t (&out)[12]){
                std::wstring letters=!seen?L"":value.empty()?L"--------":value;
                for(auto& c:letters)c=towupper(c);
                wcsncpy_s(out,letters.c_str(),_TRUNCATE);
            };
            FlorinidaDashPayload dash{sizeof(dash),x*sx,0,dashWidth(sx)*sx,0};
            dash.y=(top-6)*sy-dash.w/sx*FlorinidaRadarAspect*sy;
            dash.readerY=dash.y-(6+dash.w/sx*FlorinidaReaderAspect)*sy;
            for(int i=0;i<2;++i){
                const auto& r=i?lidar->rear:lidar->front;
                dash.target[i]=r.mph.value_or(-1);dash.closing[i]=r.closing;plate(r.plate,r.hasTarget,dash.plate[i]);
            }
            dash.patrol=lidar->patrolMph.value_or(-1);
            dash.locked=-1;dash.limit=lidar->limit;
            if(const auto& lock=lidar->lock){
                dash.locked=lock->target.mph.value_or(-1);dash.lockedRow=lock->rear;dash.lockedClosing=lock->target.closing;
                plate(lock->target.plate,true,dash.lockedPlate);
            }
            if(dashUnits)dashUnits(&dash);
        }
    }
    paintBodyCam(sx); // first, so every card and page is over it
    tutorial::paint(sx);
    if(const auto blow=patrol::breathTester();blow.since)paintBreathReading(sx,blow);
    const bool showingLicense=opened && menu==Page::MDT && !terminal::pages.empty() &&
        terminal::screen()==terminal::Screen::PresentedLicense && terminal::heldLicense.has_value();
    if(showingLicense) {
        paintLicense(sx,*terminal::heldLicense);
    } else if(opened && menu==Page::MDT && !terminal::pages.empty() && terminal::screen()==terminal::Screen::TicketForm) {
        paintTicketDesk(sx,terminal::preview);
    } else if(const auto view=opened && menu==Page::MDT?patrol::mdcView():patrol::MdcView::Tablet;view==patrol::MdcView::Opening) {
        // The camera is still leaning in.
    } else if(opened && menu==Page::MDT) {
        const bool laptop=view==patrol::MdcView::Laptop;
        const float w=(std::min)(laptop?1152.f:1010.f,.96f/sx); // the laptop's 16:9 at 648 high
        const float side=w>=690.f?186.f:0.f, body=side+22.f, right=w-22.f;
        // The tablet rises into place; the laptop is part of the car.
        const float rise=laptop?0.f:70.f*(1.f-look::ease(look::openedAt,look::openMs));
        const float top=207.f+rise, bottom=855.f+rise;
        constexpr uint32_t white=look::ink;
        left=(1.f/sx-w)*.5f;
        if(laptop)screenItems(left*sx,top*sy,w*sx,(bottom-top)*sy);
        else if(!tabletFrame)rect(-6,top-6,w+12,bottom-top+12,0x11191efa);
        const look::Canvas at{left*sx,0,sx,sy};
        rect(0,top,w,bottom-top,look::panel);
        rect(0,top,w,78,look::bar);
        const bool seal=agency::selected.load()==agency::keyLento;
        if(seal)hud->badge((left+11)*sx,(top+7)*sy,64*sx,64*sy);
        text(agency::current().mdc,seal?86.f:17.f,top+12,25,white,1);
        text(L"Mobile data terminal",seal?87.f:18.f,top+44,16,look::muted);
        SYSTEMTIME time{}; GetLocalTime(&time);
        wchar_t clock[16]{}; swprintf_s(clock,L"%02u:%02u",unsigned(time.wHour),unsigned(time.wMinute));
        text(clock,right,top+25,20,white,1,2);
        rect(0,top+78,w,3,look::gold);
        if(side) {
            rect(0,top+81,side,bottom-top-119,0x0f1c33ff);
            text(L"RECORDS DESK",16,top+108,13,look::muted,1);
            const wchar_t* desks[]{L"Overview",L"Persons",L"Vehicle plates",L"Court docket"};
            constexpr uint32_t deskIcons[]{FlorinidaIconTablet,FlorinidaIconIdCard,FlorinidaIconPlate,FlorinidaMenuStation};
            for(unsigned i=0;i<4;++i) {
                const float row=top+142.f+41*i;
                const bool active=terminal::section()==i;
                if(active) {at.round(8,row,side-16,38,7,look::chosen);rect(8,row+8,3,22,look::gold);}
                const bool drawn=at.icon(deskIcons[i],29,row+19,22);
                text(desks[i],drawn?47.f:17.f,row+8,17,white,active);
            }
            rect(16,bottom-144,side-32,1,look::line);
            text(L"UNIT STATUS",16,bottom-129,13,look::muted,1);
            float statusY=bottom-106;
            for(const auto& line:wrapHud(unitStatus(),side-30,16,2)) {
                text(line,16,statusY,16,white,1);statusY+=20;
            }
        }
        y=top+104;
        text(fitLabel(title(),right-body,27),body,y,27,white,1);
        y+=46;
        const auto message=std::wstring(detail());
        for(const auto& line:wrapHud(message,right-body,17,4)) {
            text(line,body,y,17,look::muted); y+=22;
        }
        y+=13;
        if(!terminal::plateDetails.empty()) {
            const float cellW=(right-body)/2;
            const float cellH=54;
            for(size_t i=0;i<terminal::plateDetails.size();++i) {
                const auto& field=terminal::plateDetails[i];
                float x=body+(i%2)*cellW, row=y+static_cast<float>(i/2)*cellH;
                at.round(x,row,cellW-3,cellH-3,6,look::slot);
                text(field.first,x+10,row+4,13,look::gold,1);
                text(fitLabel(field.second,cellW-22,17),x+10,row+22,17,white,1);
            }
            y+=static_cast<float>((terminal::plateDetails.size()+1)/2)*cellH+10;
        }
        const auto& rows=choices(state);
        const size_t count=static_cast<size_t>((std::max)(1.f,(bottom-49-y)/38.f));
        const size_t first=selected>=count?selected-count+1:0;
        const size_t last=(std::min)(rows.size(),first+count);
        for(size_t i=first;i<last;++i) at.round(body,y+38*float(i-first),right-body,35,6,look::slot);
        if(selected>=first && selected<last) {
            static look::Glide glide;
            const float lit=glide.follow((uint64_t(terminal::pages.size())<<32|uint64_t(terminal::section())<<24|first)+1,y-top+38*float(selected-first))+top;
            at.round(body,lit,right-body,35,6,look::chosen);
            rect(body,lit+7,3,21,look::gold);
        }
        const bool numbered=!padInUse;
        for(size_t i=first;i<last;++i,y+=38) {
            const bool active=i==selected;
            const bool drawn=at.icon(look::rowIcon(rows[i],i),body+(numbered?46.f:26.f),y+17.5f,22);
            if(numbered) text(std::to_wstring(i+1),body+18,y+10,13,active?look::white:look::muted,1,1);
            const float words=body+(drawn && numbered?66.f:46.f);
            text(fitLabel(rows[i].label,right-words-20,17),words,y+7,17,white,active?1:0);
        }
        rect(0,bottom-38,w,38,look::bar);
        float next=15;
        if(terminal::atSectionHome() && numbered) next=at.hint({L"Tab",0},L"Desks",next,bottom-30,22);
        next=at.hint(look::browseBind(),L"Browse",next,bottom-30,22);
        next=at.hint(look::chooseBind(),L"Select",next,bottom-30,22);
        at.hint(look::backBind(),L"Back",next,bottom-30,22);
        text(std::to_wstring(rows.empty()?0:selected+1)+L" / "+std::to_wstring(rows.size()),right,bottom-27,14,white,1,2);
        // Enclose the existing display after drawing it, rounding only its corners.
        if(laptop)screenItems(0,0,0,0);
        else if(tabletFrame)tabletFrame(left*sx,top*sy,w*sx,(bottom-top)*sy);
    } else if(opened && menu==Page::Dialogue) {
        paintConversation(sx);
    } else if(opened && menu!=Page::Tools && menu!=Page::Coordinates && menu!=Page::Dial) {
        paintRadioFace(sx);
    } else if(!opened) {
        if(const auto shot=GetTickCount64()-patrol::photoTaken();shot<1500) { // the phone's viewfinder, then the flash
            constexpr uint32_t frame=0xffffffe0;
            const float frameX=.28f,frameY=.2f,wide=.44f,high=.6f,bx=.03f,t=.004f;
            for(const float cx:{frameX,frameX+wide-bx})for(const float cy:{frameY,frameY+high-t})hud->rect(cx,cy,bx,t,frame);
            for(const float cx:{frameX,frameX+wide-t*9/16})for(const float cy:{frameY,frameY+high-bx*16/9})hud->rect(cx,cy,t*9/16,bx*16/9,frame);
            if(shot>500 && shot<900)hud->rect(0,0,1,1,0xffffff00|uint32_t(200*(900-shot)/400));
            hud->text(L"EVIDENCE PHOTO",.5f,frameY+.02f,16.f/1080.f/.06f,frame,1,1);
        }
        if(terminal::paper && GetTickCount64()<terminal::paper->until)paintTicket(sx,*terminal::paper);
        if(const auto prompt=patrol::holdView();prompt.on)paintHold(sx,prompt);
        // FR's own "H Talk" box sat apart from the native stack. FR never
        // draws Talk: the game draws its own Talk row (focus-actions.inc B45525E9 trial) and physical
        // H stays the shortcut (radio.cpp capture/talkPrompt).
        std::wstring hint;
        const bool tow=displayedField.label && displayedField.action==patrol::Action::MarkTowVehicle;
        // Person actions belong to the game's focus list. Keep keyboard
        // shortcuts active without also drawing a second FR prompt.
        const auto menuActions=targetMask&(patrol::BookPrompt|patrol::StopEscortPrompt|
            patrol::RearLeftPrompt|patrol::RearRightPrompt|patrol::FrontPrompt);
        const bool vehicleHint=displayedField.label && !tow && displayedField.car.valid();
        auto reply=closedNotice(); // a live call offer keeps its prompt when feedback joins it
        const bool replying=!reply.empty();
        if(menuActions || vehicleHint) {
            paintActionCards(sx,menuActions,vehicleHint?&displayedField:nullptr,replying?&reply:nullptr);
            publishHud();
            hudVisible=true;
            return;
        }
        // Bottom-left standalone cards, a third larger, above the status strip and minimap (above the lidar
        // panel while it shows). Same priority as before: reply, coordinates, gas, station point.
        const fieldCards::Painter cards{*hud,sx,1.3f,.024f/sx,patrol::lidarReading()?673.f-dashHeight(sx):673.f};
        constexpr float cardLeft=0, cardY=-fieldCards::cardHeight;
        if(replying){
            const auto [section,body]=splitNotice(reply);
            cards.notice(cardLeft,0,fieldCards::accentDispatch,cardHeader(section),body,true);
        }
        else if(shown!=Tool::None) hint=liveXYZ; // Developer coordinates keep their plain readout.
        else if(const auto gas=look::cardBind(FleetPickup);nearGas && pickupAvailable() && !gas.empty())
            cards.action(cardLeft,cardY,fieldCards::accentDispatch,cardHeader(L"ARROW GAS",gas.wheel),L"Repair and refuel",gas);
        else if(patrol::ownPoints()){
            if(nearPickup && pickupAvailable() && deskReady()){
                const auto [section,label]=*deskSite==patrol::Duty?std::pair{L"DUTY",L"Go on duty"}:
                    !agency::current().desk && (*deskSite==patrol::Armory || *deskSite==patrol::Locker)?std::pair{L"STATION",L"Armory, locker and vehicles"}:*deskSite==patrol::Armory?std::pair{L"ARMORY",L"Weapons"}:
                    *deskSite==patrol::Locker?std::pair{L"LOCKER",L"Uniforms"}:*deskSite==patrol::Workshop?std::pair{L"WORKSHOP",L"Vehicle upgrades"}:
                    std::pair{L"MOTOR POOL",L"Patrol vehicles"};
                cards.action(cardLeft,cardY,fieldCards::accentDispatch,cardHeader(section),
                    keys[FleetPickup]?label:L"Set Motor pool pickup in Hotkeys",look::placeBind(FleetPickup));
            }
        }
        else if(nearPickup && pickupAvailable()){
            if(state==State::Off)cards.action(cardLeft,cardY,fieldCards::accentDispatch,cardHeader(L"MOTOR POOL"),L"Go on duty in the radio",{});
            else cards.action(cardLeft,cardY,fieldCards::accentDispatch,cardHeader(L"MOTOR POOL"),
                keys[FleetPickup]?L"Patrol vehicles":L"Station services",look::placeBind(FleetPickup));
        }
        if(!hint.empty()) {rect(0,y-3,width,3,accentGold);note(hint,paper);}
    } else {
        rect(0,y,width,59,look::bar);
        rect(0,y+59,width,2,accentGold);
        text(L"Florinida Coords",pad,y+8,39,paper,2);
        y+=61;
        const auto& rows=choices(state);
        rect(0,y,width,34,look::slot);
        text(title(),pad,y+7,16,accentGold,1);
        text(std::to_wstring(selected+1)+L" / "+std::to_wstring(rows.size()),width-pad,y+7,16,paper,1,2);
        y+=34;
        if(menu==Page::Radio && state>=State::Offer) {
            note(stop().location,accentGold);
            if(state==State::EnRoute && !routeDistance.empty()) note(routeDistance,muted);
        }
        if(menu==Page::Coordinates || menu==Page::Dial) note(coordText.empty()?L"X, Y, Z":coordText,accentGold);
        if(menu==Page::Tools && shown!=Tool::None) note(liveXYZ,accentGold);
        note(detail(),muted);
        const size_t first=selected<7?0:selected-6;
        for(size_t i=first;i<rows.size() && i<first+7;++i){
            const auto& row=rows[i];
            bool active=i==selected;
            auto label=menuRowLabel(row,i);
            rect(0,y,width,34,active?look::chosen:0x0b1629ec);
            if(active) rect(0,y,4,34,accentGold);
            text(std::to_wstring(i+1),pad,y+8,13,active?paper:muted);
            text(label,pad+24,y+6,18,guideFor(row).why.empty()?paper:muted,active?1:0);
            if(row.tool==Tool::Navigate) text(L">",width-pad,y+6,18,active?paper:accentGold,1,2);
            y+=34;
        }
        rect(0,y,width,29,look::bar);
        text(logFailed?L"Florinida FR.log write failed":padInUse?L"D-pad  Browse     A  Select     B  Back":L"Up/Down  Browse     Right/Enter/LMB  Select     Left  Back",pad,y+6,13,paper,1);
    }
    if(opened && (editingRow || editingControl || (enteringNumber && rowNumber))) {
        constexpr float promptWidth=510;
        const auto lines=wrapHud(positionNote,promptWidth-22,16,3);
        const float x=(1.f/sx-promptWidth)*.5f;
        const float height=14.f+21.f*lines.size();
        look::Canvas{x*sx,.06f,sx,sy}.round(0,0,promptWidth,height,8,0x0b1629fa);
        for(size_t i=0;i<lines.size();++i)
            hud->text(lines[i].c_str(),(x+11)*sx,.06f+(7.f+21.f*i)/1080.f,16.f/1080.f/.06f,0xf5f9fbff,0,1);
    }
    publishHud();
    hudVisible=true;
}
