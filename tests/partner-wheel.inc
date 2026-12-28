// The partner's page on the action wheel and the one button for their next step, through the real capture()/tick() paths.
// Include after tests/k9-wheel.inc: its mocks for the renderer, the context and the direction are used here too.
static patrol::PartnerView partnerWheelLive;
static std::vector<std::pair<patrol::Action,Ped>> partnerWheelSent;
static patrol::PartnerView partnerWheelNow(){return partnerWheelLive;}

static void exercisePartnerWheel(){
    using A=patrol::Action;
    constexpr UINT Dn=XINPUT_GAMEPAD_DPAD_DOWN,Rt=XINPUT_GAMEPAD_DPAD_RIGHT,RB=XINPUT_GAMEPAD_RIGHT_SHOULDER,PA=XINPUT_GAMEPAD_A;
    const Ped mate{71,1},person{72,1};
    // Pure slots: the next step north, the other orders always in the same place. What makes no sense now is muted and says why.
    patrol::PartnerView v{};v.generation=7;v.ped=mate;v.next=A::PartnerWait;
    auto s=actionWheel::partnerLayout(v);
    const A orders[8]{A::PartnerNext,A::PartnerFollow,A::PartnerWait,A::PartnerCuff,A::PartnerCar,A::PartnerSearch,A::PartnerSeat,A::PartnerWatch};
    for(size_t i=0;i<8;++i)require(s[i].kind==actionWheel::Kind::Command && s[i].action==orders[i] && s[i].label[0] && s[i].icon!=FlorinidaIconNone);
    require(!wcscmp(s[0].label,L"Next: Wait") && s[0].enabled && s[1].enabled && s[2].enabled && s[4].enabled);
    require(!s[3].enabled && !wcscmp(s[3].target,L"Order someone to freeze first") && !s[5].enabled && !s[6].enabled && !wcscmp(s[6].target,L"Cuff someone first") && !s[7].enabled);
    v.next=A::PartnerCuff;v.about=person;v.subject=v.loose=true;s=actionWheel::partnerLayout(v);
    require(!wcscmp(s[0].label,L"Next: Cuff") && s[3].enabled && s[5].enabled && s[7].enabled && !s[6].enabled);
    v.next=A::PartnerSeat;v.loose=false;v.held=true;s=actionWheel::partnerLayout(v);
    require(!wcscmp(s[0].label,L"Next: To the car") && !s[3].enabled && s[5].enabled && !s[6].enabled && !wcscmp(s[6].target,L"No patrol car near"));
    v.seat=true;s=actionWheel::partnerLayout(v);require(s[6].enabled);
    for(const auto [next,label]:{std::pair{A::PartnerSearch,L"Next: Search"},std::pair{A::PartnerWatch,L"Next: Guard"},std::pair{A::PartnerCar,L"Next: Get in"},
        std::pair{A::PartnerChase,L"Next: Chase"},std::pair{A::PartnerFollow,L"Next: Follow"}}){v.next=next;s=actionWheel::partnerLayout(v);require(!wcscmp(s[0].label,label) && s[0].enabled);}
    v.busy=true;v.next=A::Release;s=actionWheel::partnerLayout(v);require(!s[0].enabled && !wcscmp(s[0].target,L"Busy with your last order") && s[1].enabled && s[2].enabled);
    v.busy=false;v.aboard=true;v.next=A::PartnerWait;s=actionWheel::partnerLayout(v);require(!s[4].enabled && !wcscmp(s[4].target,L"Already in the car"));
    v.hurt=true;s=actionWheel::partnerLayout(v);for(const auto& slot:s)require(!slot.enabled && !wcscmp(slot.target,L"Your partner is hurt"));

    const auto savedKeys=keys;const auto savedChords=chords;const auto savedSample=padSample;const auto savedState=state;const auto savedRows=rowBindings;
    const auto savedDraw=actionWheel::draw;const auto savedSnapshot=actionWheel::snapshot;const auto savedDispatch=actionWheel::dispatch;
    const auto savedBegin=actionWheel::directionBegin;const auto savedEnd=actionWheel::directionEnd;const auto savedPoll=actionWheel::directionPoll;
    const auto savedK9=actionWheel::k9Snapshot;const auto savedHint=actionWheel::switchHint;const auto savedScene=actionWheel::sceneDispatch;
    const auto savedPartner=actionWheel::partnerSnapshot;const bool savedFoot=patrol::simulatedOnFoot;const auto savedPads=padRows;
    actionWheel::draw=k9WheelDraw;actionWheel::snapshot=k9WheelSnapshot;actionWheel::dispatch=k9WheelDispatch;
    actionWheel::directionBegin=k9WheelBegin;actionWheel::directionEnd=k9WheelEnd;actionWheel::directionPoll=k9WheelPoll;
    actionWheel::k9Snapshot=k9WheelStatusNow;actionWheel::partnerSnapshot=partnerWheelNow;
    actionWheel::sceneDispatch=[](A a,uint64_t,Ped p){partnerWheelSent.push_back({a,p});};
    k9WheelLive={};k9WheelLive.mode=patrol::WheelMode::OnFoot;k9WheelLive.generation=7;k9WheelLive.sectors[k9WheelLive.count++]=A::RequestGround;k9WheelLive.enabled=1;
    hud=&captureHud;padSample=readScriptedPad;scriptedPad={};rowBindings={};padRows.clear();
    loadControls();
    require(chords[QuickPartner]==Rt && keys[QuickPartner]==VK_NUMPAD8 && !wcscmp(controlNames[QuickPartner],L"QuickPartner"));
    require(GetPrivateProfileIntW(L"Controller",L"QuickPartner",0,L".\\Florinida FR.ini")==Rt && GetPrivateProfileIntW(L"Keyboard",L"QuickPartner",0,L".\\Florinida FR.ini")==VK_NUMPAD8);
    state=State::Available;opened=false;ownsHold=false;phoneRequested=false;page->open=0;page->buttons=0;patrol::simulatedOnFoot=true;
    keyEvents.clear();wheel=WheelInput{};partnerWheelSent.clear();partnerWheelLive={};
    const auto pad=[](UINT buttons){
        LONG bits=0;
        for(unsigned i=0;i<menuInput::count;++i)if(menuInput::buttons[i]&buttons)bits|=1L<<i;
        page->buttons=bits;scriptedPad.connected=true;scriptedPad.pad.wButtons=WORD(buttons);tick();
    };
    const auto wheelKey=[](bool down){return capture(keys[Radial],down);};
    const auto next=[]{require(capture('K',true));tick();require(capture('K',false));};
    pad(0);

    // Without a partner the pages are as before. With one, theirs comes first.
    k9WheelDirection=-1;
    require(wheelKey(true));tick();require(k9WheelFooter(L"K K9"));next();require(actionWheel::k9());require(wheelKey(false));tick();
    v={};v.generation=7;v.ped=mate;v.about=person;v.next=A::PartnerCuff;v.subject=v.loose=true;partnerWheelLive=v;
    require(wheelKey(true));tick();require(k9WheelFooter(L"K Partner"));
    next();require(!wcscmp(k9WheelShown.context,L"Partner") && !wcscmp(k9WheelShown.slots[0].label,L"Next: Cuff") && k9WheelFooter(L"K K9"));
    next();require(actionWheel::k9());next();require(!wcscmp(k9WheelShown.context,L"Scene"));next();require(!wcscmp(k9WheelShown.context,L"On foot"));
    require(wheelKey(false));tick();require(partnerWheelSent.empty());
    // The next step goes out with the person it was shown for, every other order with the partner.
    const auto choose=[&](int slot){k9WheelDirection=slot;require(wheelKey(true));tick();next();require(wheelKey(false));tick();};
    choose(0);require(partnerWheelSent.size()==1 && partnerWheelSent[0].first==A::PartnerNext && partnerWheelSent[0].second==person);
    choose(2);require(partnerWheelSent.back().first==A::PartnerWait && partnerWheelSent.back().second==mate);
    choose(6);require(partnerWheelSent.size()==2); // muted
    // Another partner than the one shown: nothing goes out.
    k9WheelDirection=1;require(wheelKey(true));tick();next();partnerWheelLive.ped={73,1};require(wheelKey(false));tick();
    require(partnerWheelSent.size()==2 && notice.find(L"partner changed")!=std::wstring::npos);partnerWheelLive=v;k9WheelDirection=-1;

    // One button. The controller's is the game's own partner button: taken only on foot with a partner, pressed alone.
    patrol::captureActions=true;patrol::capturedAction.reset();
    const auto sent=[&]{const bool yes=patrol::capturedAction && patrol::capturedAction->action==A::PartnerNext;patrol::capturedAction.reset();return yes;};
    const auto rest=[&]{pad(0);wheel=WheelInput{};pad(0);};
    rest();pad(Rt);require(sent() && radialInputFrame() && !opened);pad(Rt);require(!sent() && radialInputFrame()); // once per press, and not the game's
    pad(0);require(!sent() && !radialInputFrame());
    rest();pad(RB);pad(RB|Rt);require(!sent());rest();
    partnerWheelLive={};pad(Rt);require(!sent() && !radialInputFrame());rest();partnerWheelLive=v; // no partner: the game's button
    patrol::simulatedOnFoot=false;pad(Rt);require(!sent() && !radialInputFrame());rest();patrol::simulatedOnFoot=true;
    phoneRequested=true;pad(Rt);require(!sent() && !radialInputFrame());rest();phoneRequested=false;
    state=State::Off;pad(Rt);require(!sent());rest();state=State::Available;
    // With the radio open it chooses a row, and in the wheel it aims.
    toggle(Page::Radio);pad(0);pad(Rt);require(!sent());pad(0);closeRadio();releaseHold();patrol::capturedAction.reset();rest();
    pad(Dn);wheel.since-=wheelHoldMs;pad(Dn);require(actionWheel::active());pad(Dn|Rt);require(!sent());pad(Dn);pad(0);require(!actionWheel::active());rest();
    // The key works from the car as well, and stays the game's without a partner.
    require(capture(VK_NUMPAD8,true));tick();require(sent());require(capture(VK_NUMPAD8,false));tick();
    patrol::simulatedOnFoot=false;require(capture(VK_NUMPAD8,true));tick();require(sent());require(capture(VK_NUMPAD8,false));patrol::simulatedOnFoot=true;
    partnerWheelLive={};require(!capture(VK_NUMPAD8,true));tick();require(!sent());capture(VK_NUMPAD8,false);partnerWheelLive=v;
    // Two buttons together work too. One alone may only be on the D-pad, and not where the radio and the wheel are.
    chords[QuickPartner]=RB|PA;rest();pad(RB|PA);require(sent());rest();chords[QuickPartner]=Rt;
    require(padConflict(Rt,QuickPartner,nullptr).empty() && !padConflict(Dn,QuickPartner,nullptr).empty() && !padConflict(PA,QuickPartner,nullptr).empty());
    require(padConflict(Dn,Radial,nullptr).empty() && padConflict(Rt,Select,nullptr).empty() && !padConflict(Rt,Radial,nullptr).empty());
    keys[QuickPartner]=VK_NUMPAD8;padInUse=true;require(pressFor(QuickPartner)==L"D-pad Right");padInUse=false;require(pressFor(QuickPartner)==L"Num 8");
    // A new partner: what the button does is said once.
    partnerWheelLive={};partnerTold=false;tick();noticeUntil=0;notice.clear();partnerWheelLive=v;tick();
    require(notice.find(L"Num 8")!=std::wstring::npos && notice.find(L"partner")!=std::wstring::npos);notice.clear();noticeUntil=0;
    partnerWheelLive={};tick();partnerWheelLive=v;tick();require(notice.empty());

    rest();patrol::captureActions=false;patrol::capturedAction.reset();menuInput::wheelHold(0);
    keys=savedKeys;chords=savedChords;padSample=savedSample;state=savedState;rowBindings=savedRows;padRows=savedPads;scriptedPad={};page->buttons=0;radialInputFrame();
    actionWheel::draw=savedDraw;actionWheel::snapshot=savedSnapshot;actionWheel::dispatch=savedDispatch;actionWheel::directionBegin=savedBegin;
    actionWheel::directionEnd=savedEnd;actionWheel::directionPoll=savedPoll;actionWheel::k9Snapshot=savedK9;actionWheel::switchHint=savedHint;
    actionWheel::sceneDispatch=savedScene;actionWheel::partnerSnapshot=savedPartner;patrol::simulatedOnFoot=savedFoot;padInUse=false;notice.clear();noticeUntil=0;
    puts("Partner wheel passed: page order, next step, muted orders and reasons, one button on pad and key, left to the game without a partner.");
}
