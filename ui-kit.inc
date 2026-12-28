// One look for the radio, the cards and the MDT: the wheel's navy, gold and ivory, row icons, and the buttons of whatever
// the player last used. Everything here has a plain fallback for a renderer without FlorinidaShape.
static FlorinidaShapeFn shapeDraw=nullptr;
namespace look {
constexpr uint32_t panel=0x0b1629ff, bar=0x060d1cff, slot=0x14233dff, chosen=0x2e5ca2ff, line=0x26375aff,
    gold=0xe0a92eff, ink=0xf4f2ecff, muted=0xb3bccbff, cap=0xf4eedcff, capInk=0x0b1a26ff, white=0xffffffff;
constexpr ULONGLONG openMs=180, glideMs=90;
static ULONGLONG openedAt=0,cardsAt=0; // set by drawHud(); 0: at rest

static float ease(ULONGLONG since,ULONGLONG length) {
    const auto passed=GetTickCount64()-since;
    if(!since || passed>=length) return 1.f;
    const float rest=1.f-float(passed)/float(length);
    return 1.f-rest*rest*rest;
}
// The highlight slides to the next row. Another list, or the same one scrolled, starts at rest.
struct Glide {
    uint64_t list=0; float from=0,to=0; ULONGLONG since=0;
    float now() const {return from+(to-from)*ease(since,glideMs);}
    float follow(uint64_t which,float y) {
        if(which!=list) {list=which;from=to=y;since=0;}
        else if(y!=to) {from=now();to=y;since=GetTickCount64();}
        return now();
    }
};
constexpr UINT dpad=XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_DOWN|XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_RIGHT;
constexpr UINT buttonOrder[]{XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB,
    dpad,XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_BACK,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_Y};
static float buttonWidth(UINT button,float h) {return button&(XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_RIGHT_SHOULDER)?h*1.45f:h;}
static float buttonsWidth(UINT chord,float h) {
    float w=0;
    for(const UINT b:buttonOrder) if(chord&b) w+=(w>0?h*.18f:0.f)+buttonWidth(b,h);
    return w;
}
static float keyWidth(const std::wstring& name,float h) {
    float units=0;
    for(const auto c:name) units+=hudAdvance(c,h*.6f);
    return (std::max)(h,units+h*.55f);
}
// What to press: a key name, a pad chord, or both. The pad's is shown while the pad is in use, or when it is the only one.
struct Bind {
    std::wstring key; UINT chord=0;
    bool twice=false;  // the pad's button is pressed two times
    bool wheel=false;  // it opens the action wheel, which has the action
    bool pad() const {return chord && (padInUse || key.empty());}
    bool buttons() const {return pad() && shapeDraw;}
    std::wstring name() const {return pad()?padLabel(chord)+(twice?L" twice":L""):key;}
    bool empty() const {return key.empty() && !chord;}
    float width(float h) const {return !buttons()?keyWidth(name(),h):buttonsWidth(chord,h)*(twice?2.f:1.f)+(twice?h*.18f:0.f);}
};
static Bind bound(Control c) {return {keys[c]?keyLabel(keys[c]):std::wstring{},chords[c],c==Toggle && lone(chords[c])};}
// For an action the wheel has too: its own key or button, else the wheel's on what is in the player's hands.
static Bind cardBind(Control c) {
    const auto& own=padInUse?chords:keys;
    if(own[c] || !own[Radial]) return bound(c);
    auto bind=padInUse?Bind{{},chords[Radial]}:Bind{keyLabel(keys[Radial]),0};
    bind.wheel=true;
    return bind;
}
// For an action with nothing else to press on a controller: the game's own prompt is there, so no key is named.
static Bind placeBind(Control c) {return padInUse && !chords[c]?Bind{}:bound(c);}

constexpr int ringDots=48;
constexpr uint32_t ringLit=0xfffffff0,ringTrack=0xffffff38;
// A page in 1080p pixels: dx and dy are the size of one, in screen widths and heights.
struct Canvas {
    float left,top,dx,dy;
    void rect(float x,float y,float w,float h,uint32_t color) const {hud->rect(left+x*dx,top+y*dy,w*dx,h*dy,color);}
    void text(const std::wstring& value,float x,float y,float px,uint32_t color,int font=0,int align=0) const {
        hud->text(value.c_str(),left+x*dx,top+y*dy,px*dy/.06f,color,align,font);
    }
    void round(float x,float y,float w,float h,float radius,uint32_t color) const {
        if(!shapeDraw || !shapeDraw(FlorinidaShapeRound,uint32_t(radius*dy*10800.f+.5f),left+x*dx,top+y*dy,w*dx,h*dy,color))rect(x,y,w,h,color);
    }
    // Centred on x, y. False: nothing was drawn.
    bool icon(uint32_t id,float x,float y,float size,bool on=true) const {
        return id && shapeDraw && shapeDraw(FlorinidaShapeIcon,id,left+(x-size*.5f)*dx,top+(y-size*.5f)*dy,size*dx,size*dy,on?0xffffffff:0xffffff78);
    }
    // Centred on x, y, filling clockwise from the top.
    void ring(float x,float y,float radius,float part) const {
        const int lit=int(std::clamp(part,0.f,1.f)*ringDots+.5f);
        constexpr float dot=6;
        for(int i=0;i<ringDots;++i){
            const float turn=6.283185307f*(float(i)+.5f)/ringDots;
            rect(x+radius*std::sin(turn)-dot*.5f,y-radius*std::cos(turn)-dot*.5f,dot,dot,i<lit?ringLit:ringTrack);
        }
    }
    // Both return the width they took.
    float buttons(UINT chord,float x,float y,float h) const {
        float at=x;
        for(const UINT b:buttonOrder) if(chord&b) {
            if(at>x) at+=h*.18f;
            const float w=buttonWidth(b,h);
            shapeDraw(FlorinidaShapePad,chord&b,left+at*dx,top+y*dy,w*dx,h*dy,0xffffffff);
            at+=w;
        }
        return at-x;
    }
    float key(const std::wstring& name,float x,float y,float h) const {
        const float w=keyWidth(name,h);
        round(x,y,w,h,h*.22f,cap);
        text(name,x+w*.5f,y+h*.2f,h*.6f,capInk,1,1);
        return w;
    }
    float bind(const Bind& b,float x,float y,float h) const {
        if(!b.buttons()) return key(b.name(),x,y,h);
        buttons(b.chord,x,y,h);
        if(b.twice) buttons(b.chord,x+buttonsWidth(b.chord,h)+h*.18f,y,h);
        return b.width(h);
    }
    // "[A] Select": returns where the next one starts.
    float hint(const Bind& b,const wchar_t* words,float x,float y,float h,uint32_t color=muted) const {
        if(b.empty()) return x;
        x+=bind(b,x,y,h)+h*.32f;
        const float px=h*.78f;
        text(words,x,y+(h-px)*.5f,px,color);
        for(const wchar_t* c=words;*c;++c) x+=hudAdvance(*c,px)*.86f;
        return x+h*.75f;
    }
};
// In the open radio plain A and B work unless the player moved a control onto them.
static Bind chooseBind() {return {L"Enter",menuButton(XINPUT_GAMEPAD_A)?UINT(XINPUT_GAMEPAD_A):chords[Select]};}
static Bind backBind() {return {L"\u2190",menuButton(XINPUT_GAMEPAD_B)?UINT(XINPUT_GAMEPAD_B):chords[Back]};}
static Bind browseBind() {return {L"\u2191\u2193",(chords[Up]|chords[Down])&~dpad?0u:chords[Up]|chords[Down]};}

// Once per drawn tick: the radio and the MDT rise into place when they open, a card when it appears.
static void motion() {
    static bool wasOpen=false,hadCard=false;
    const bool card=!opened && (displayedField.label || targetMask);
    if(opened && !std::exchange(wasOpen,opened)) openedAt=GetTickCount64();
    if(card && !std::exchange(hadCard,card)) cardsAt=GetTickCount64();
    wasOpen=opened;hadCard=card;
}
static uint32_t actionIcon(patrol::Action action) {
    using A=patrol::Action;
    switch(action) {
        case A::Freeze: case A::ToggleFreeze: case A::K9Contain: case A::PartnerWait: return FlorinidaIconFreeze;
        case A::Cuff: case A::ToggleCuff: case A::PartnerCuff: return FlorinidaIconCuffs;
        case A::Drag: case A::PartnerFollow: case A::PartnerNext: case A::PartnerChase: return FlorinidaIconEscort;
        case A::Seat: case A::PartnerSeat: return FlorinidaIconSeat;
        case A::Release: case A::Unseat: case A::DriverOut: case A::PassengersOut: return FlorinidaIconPersonOut;
        case A::Book: case A::LockRadar: return FlorinidaIconLock;
        case A::Spawn: case A::Livery: case A::NextLivery: case A::Paint: case A::Pickup: case A::PartnerTransport: case A::PartnerJoin:
        case A::RequestGround: case A::PartnerCar: case A::K9Enter: case A::K9Exit: return FlorinidaIconPatrolCar;
        case A::Issue: return FlorinidaMenuPistol;
        case A::Wear: return FlorinidaMenuShirt;
        case A::LightBar: case A::FlashPattern: case A::CyclePattern: return FlorinidaMenuLight;
        case A::Search: case A::SearchOccupants: case A::PartnerSearch: case A::PartnerWatch: return FlorinidaIconSearchPerson;
        case A::SearchVehicle: return FlorinidaIconSearchVehicle;
        case A::TrafficStop: return FlorinidaIconPullOver;
        case A::EndTrafficStop: return FlorinidaIconEndStop;
        case A::ReadPlate: case A::RadioPlate: return FlorinidaIconPlate;
        case A::Equipment: case A::ToggleRadar: return FlorinidaIconRadar;
        case A::SaveWheels: case A::CycleWheels: case A::GasService: return FlorinidaMenuWrench;
        case A::AskID: return FlorinidaIconIdCard;
        case A::RequestAir: return FlorinidaIconHelicopter;
        case A::RequestEMS: case A::Coroner: case A::K9Heal: return FlorinidaIconMedical;
        case A::RequestFire: return FlorinidaMenuFire;
        case A::Tow: case A::Flatbed: case A::MarkTowVehicle: return FlorinidaIconTowHook;
        case A::DismissResponders: case A::CancelRecovery: case A::ClearSceneProps: case A::K9Dismiss: case A::PartnerLeave: return FlorinidaMenuCross;
        case A::Talk: case A::TalkChoice: case A::BreathTest: return FlorinidaIconTalk;
        case A::Roadblock: case A::PlaceBarrier: return FlorinidaIconRoadblock;
        case A::FindNewSpot: return FlorinidaIconNewSpot;
        case A::ServeTicket: return FlorinidaIconTicket;
        case A::TakeBags: case A::CollectEvidence: return FlorinidaIconEvidence;
        case A::Photograph: return FlorinidaIconCamera;
        case A::PlaceCone: return FlorinidaMenuCone;
        case A::StationPoint: return FlorinidaMenuStation;
        case A::K9Spawn: case A::K9Adopt: case A::K9Recall: return FlorinidaIconDog;
        case A::K9Stay: return FlorinidaIconDogStay;
        case A::K9Sit: return FlorinidaIconDogSit;
        case A::K9Lie: return FlorinidaIconDogLie;
        case A::K9Track: case A::K9Distance: return FlorinidaIconPaw;
        case A::K9Tackle: case A::K9Attack: return FlorinidaIconDogLeap;
        case A::K9Auto: return FlorinidaMenuGear;
        default: return 0;
    }
}
static uint32_t pageIcon(Page of) {
    switch(of) {
        case Page::Coordinates: case Page::Dial: return FlorinidaMenuPin;
        case Page::Tools: case Page::Hotkeys: case Page::Dispatch: return FlorinidaMenuGear;
        case Page::Patrol: case Page::Fleet: return FlorinidaIconPatrolCar;
        case Page::Armory: return FlorinidaMenuPistol;
        case Page::Locker: return FlorinidaMenuShirt;
        case Page::Workshop: return FlorinidaMenuWrench;
        case Page::Notebook: return FlorinidaMenuNotebook;
        case Page::Board: return FlorinidaMenuList;
        case Page::MDT: return FlorinidaIconTablet;
        case Page::Traffic: return FlorinidaIconPullOver;
        case Page::Dialogue: return FlorinidaIconTalk;
        case Page::Custody: return FlorinidaIconCuffs;
        case Page::StationServices: return FlorinidaMenuStation;
        case Page::Occupants: return FlorinidaIconSearchVehicle;
        case Page::Lighting: return FlorinidaMenuLight;
        case Page::K9: return FlorinidaIconDog;
        case Page::Scene: return FlorinidaIconEvidence;
        default: return FlorinidaMenuRadio;
    }
}
static uint32_t recordIcon(const terminal::Item& item) {
    using C=terminal::Command;using S=terminal::Screen;
    switch(item.cmd) {
        case C::ScreenLink: switch(S(_wtoi(item.value.c_str()))) {
            case S::Name: case S::Matches: case S::Person: case S::LicenseCheck: return FlorinidaIconIdCard;
            case S::Plate: case S::Registration: return FlorinidaIconPlate;
            case S::Tickets: case S::Violations: case S::TicketForm: return FlorinidaIconTicket;
            case S::Charges: case S::Priors: case S::Booking: case S::BookingReview: return FlorinidaIconCuffs;
            case S::EvidenceList: return FlorinidaIconEvidence;
            case S::Docket: case S::Case: case S::Warrants: case S::ConfirmWarrant: return FlorinidaMenuStation;
            case S::History: return FlorinidaMenuNotebook;
            default: return FlorinidaMenuList;
        }
        case C::Contact: case C::Find: case C::OpenPerson: case C::Driver: case C::VerifyLicense: return FlorinidaIconIdCard;
        case C::RunPlate: return FlorinidaIconPlate;
        case C::OwnedVehicle: return FlorinidaIconPatrolCar;
        case C::Offense: case C::NewTicket: case C::Violation: case C::TicketLimit: case C::TicketSpeed: case C::TicketCrash:
        case C::TicketRemark: case C::PrintTicket: return FlorinidaIconTicket;
        case C::OpenCase: case C::RequestWarrant: case C::IssueWarrant: return FlorinidaMenuStation;
        case C::ToggleCharge: case C::BookingNext: return FlorinidaIconCuffs;
        case C::File: case C::SubmitBooking: case C::Done: return FlorinidaMenuCheck;
        case C::Back: case C::Erase: return FlorinidaMenuCross;
        case C::ReadAhead: return FlorinidaMenuNotebook;
        default: return FlorinidaMenuList;
    }
}
// 0: the row keeps only its number (typing a character, an empty list).
static uint32_t rowIcon(const Choice& row,size_t i) {
    switch(row.tool) {
        case Tool::PatrolAction: case Tool::K9Command: return actionIcon(patrol::Action(row.arg));
        case Tool::Navigate: return pageIcon(Page(row.arg));
        case Tool::Terminal: return i<terminal::items.size()?recordIcon(terminal::items[i]):0;
        case Tool::BeginShift: case Tool::Submit: case Tool::Disposition: return FlorinidaMenuCheck;
        case Tool::Tutorial: return FlorinidaMenuNotebook;
        case Tool::AgencyGroup: case Tool::Department: case Tool::Soon: return FlorinidaMenuStation;
        case Tool::Station: case Tool::Waypoint: case Tool::Coordinates: case Tool::Show: case Tool::ShowH: return FlorinidaMenuPin;
        case Tool::StandDown: case Tool::StoryMode: return FlorinidaMenuCross;
        case Tool::ReadEntry: case Tool::FileLocally: case Tool::FileOffline: case Tool::Log: case Tool::Copy: case Tool::CopyH:
        case Tool::Paste: return FlorinidaMenuNotebook;
        case Tool::EditBinding: case Tool::DefaultControls: case Tool::DispatchSetting: case Tool::Dial: return FlorinidaMenuGear;
        case Tool::LightSetting: return FlorinidaMenuLight;
        case Tool::BodyCam: return FlorinidaIconCamera;
        case Tool::RadarLimit: return FlorinidaIconRadar;
        case Tool::InspectVehicle: return FlorinidaIconSearchVehicle;
        case Tool::Interview: case Tool::DialogueChoice: return FlorinidaIconTalk;
        case Tool::SelectUnit: case Tool::PreviewCall: case Tool::ReadTransmission: case Tool::DriverReport: case Tool::FollowLead: return FlorinidaMenuRadio;
        case Tool::None: break;
        default: return 0;
    }
    if(std::string_view(row.event).find("declined")!=std::string_view::npos) return FlorinidaMenuCross;
    switch(row.next) {
        case State::Available: return FlorinidaMenuCheck;
        case State::Busy: case State::Off: return FlorinidaMenuClock;
        case State::EnRoute: return state==State::Offer?FlorinidaMenuCheck:FlorinidaMenuPin;
        default: return FlorinidaMenuRadio;
    }
}
}
