// Controller buttons that leave the game's own alone: one D-pad button is held for the wheel and pressed twice for the
// radio, nothing acts on a bare D-pad Left or Right, and every hint names a controller button while one is in use.
static void exercisePadGestures(){
    wchar_t tmp[MAX_PATH]{},file[MAX_PATH]{};
    require(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"frg",0,file));
    const auto oldPath=settingsPath;const auto oldState=state;const auto* oldUnit=unit;const auto oldKeys=keys,oldChords=chords;
    const auto oldRows=rowBindings;const auto oldPads=padRows;const auto oldSample=padSample;const auto oldNotice=notice;const auto oldUntil=noticeUntil;
    const auto oldDraw=actionWheel::draw;const auto oldSnapshot=actionWheel::snapshot;const auto oldDispatch=actionWheel::dispatch;
    const auto oldBegin=actionWheel::directionBegin;const auto oldEnd=actionWheel::directionEnd;const auto oldPoll=actionWheel::directionPoll;
    const auto oldK9=actionWheel::k9Snapshot;const auto oldClient=testClient;const auto oldField=displayedField;const auto oldMask=targetMask;
    const auto oldAlt=selectAlt,oldMouse=selectMouse,oldEmergency=emergencyKey;
    settingsPath=file;padSample=readScriptedPad;scriptedPad={};rowBindings={};padRows.clear();keyEvents.clear();
    constexpr UINT Dn=XINPUT_GAMEPAD_DPAD_DOWN,Lf=XINPUT_GAMEPAD_DPAD_LEFT,Rt=XINPUT_GAMEPAD_DPAD_RIGHT,Up_=XINPUT_GAMEPAD_DPAD_UP,
        LB=XINPUT_GAMEPAD_LEFT_SHOULDER,RB=XINPUT_GAMEPAD_RIGHT_SHOULDER,LS=XINPUT_GAMEPAD_LEFT_THUMB,RS=XINPUT_GAMEPAD_RIGHT_THUMB,
        A=XINPUT_GAMEPAD_A,B=XINPUT_GAMEPAD_B;

    // Shipped buttons, in the code and in the file: no stick clicks (Focus), no bumper (weapon wheel, cover, shooting).
    loadControls();
    require(chords[Radial]==Dn && chords[Toggle]==Dn && !chords[ToolsToggle] && !chords[MarkTowKey]);
    for(const int c:{int(Toggle),int(Radial),int(ToolsToggle),int(MarkTowKey)})
        require(GetPrivateProfileIntW(L"Controller",controlNames[c],99,L".\\Florinida FR.ini")==chords[c]);
    for(int i=0;i<Count;++i) require(!(chords[i]&(LB|RB|LS|RS)));

    // Both layers of the pad, as in the game: the published buttons and the whole sample.
    const auto pad=[](UINT buttons){
        LONG bits=0;
        for(unsigned i=0;i<menuInput::count;++i) if(menuInput::buttons[i]&buttons) bits|=1L<<i;
        page->buttons=bits;scriptedPad.connected=true;scriptedPad.pad.wButtons=WORD(buttons);tick();
    };
    const auto tap=[&](UINT b){pad(b);pad(0);};
    const auto rest=[&]{pad(0);wheel=WheelInput{};pad(0);}; // a tap long ago
    const auto holdDown=[&]{pad(Dn);wheel.since-=wheelHoldMs;pad(Dn);};
    static patrol::WheelContext live;live={};live.mode=patrol::WheelMode::OnFoot;live.generation=7;
    live.sectors[live.count++]=patrol::Action::RequestGround;live.enabled=1;
    static int sent,aim;static UINT polled;sent=0;aim=-1;polled=0;
    actionWheel::draw=radialInputDraw;actionWheel::snapshot=[]{return live;};
    actionWheel::dispatch=[](patrol::Action,const patrol::WheelContext&){++sent;return true;};
    actionWheel::directionBegin=radialInputBegin;actionWheel::directionEnd=radialInputEnd;
    actionWheel::directionPoll=[](const XINPUT_GAMEPAD& p){polled=p.wButtons;return aim;};
    actionWheel::k9Snapshot=[]{return patrol::K9Status{};};
    hud=&captureHud;closeRadio();releaseHold();phoneRequested=false;noticeUntil=0;state=State::Available;unit=&patrolAudio::callsigns[0];
    patrol::captureActions=true;patrol::capturedAction.reset();displayedField={};targetMask=0;pad(0);rest();

    // One tap is the game's: nothing opens. Its button is kept from the game while it might become a hold.
    pad(Dn);require(!actionWheel::active() && !opened && radialInputFrame());
    pad(0);require(!actionWheel::active() && !opened && !radialInputFrame());
    // Held: the wheel. The button that holds it open does not aim it.
    rest();holdDown();
    require(actionWheel::active() && actionWheel::controller() && !opened && radialInputFrame() && !(polled&Dn));
    aim=6;pad(Dn);pad(0);require(!actionWheel::active() && sent==1 && !opened && !radialInputFrame());
    // B cancels, and the button still down neither reopens it nor reaches the game.
    rest();holdDown();pad(Dn|B);require(!actionWheel::active() && sent==1);
    pad(Dn);wheel.since-=wheelHoldMs;pad(Dn);require(!actionWheel::active() && radialInputFrame());pad(0);
    // Twice: the radio, on duty and off. The second press is not a hold and does not move the highlight.
    rest();tap(Dn);pad(Dn);require(opened && menu==Page::Radio && selected==0 && !actionWheel::active());
    pad(Dn);require(selected==0);pad(0);
    tap(Dn);require(opened && selected==1);tap(Dn);require(opened && selected==2); // open: they browse
    tap(B);require(!opened);pad(0);
    state=State::Off;rest();holdDown();require(!actionWheel::active() && !opened && !radialInputFrame());pad(0); // off duty the hold is the game's
    rest();tap(Dn);tap(Dn);require(opened);closeRadio();releaseHold();pad(0);state=State::Available;
    // Too slow, another button between, or another button with it: not twice.
    rest();tap(Dn);wheel.tapped-=doubleTapMs+1;tap(Dn);require(!opened);
    rest();tap(Dn);tap(A);tap(Dn);require(!opened);
    rest();tap(Dn);pad(Dn|XINPUT_GAMEPAD_START);require(!opened);pad(0);
    rest();pad(Dn);pad(Dn|XINPUT_GAMEPAD_START);require(!wheel.since);pad(0);require(!actionWheel::active() && !radialInputFrame()); // some other combination
    // The game's phone is browsed with the D-pad.
    rest();phoneRequested=true;holdDown();require(!actionWheel::active() && !radialInputFrame());pad(0);
    rest();tap(Dn);tap(Dn);require(!opened);phoneRequested=false;
    // Aiming with a scope: a tap still zooms. The hold opens the wheel, because K9 orders need the aim.
    rest();scriptedPad.pad.bLeftTrigger=255;pad(Dn);require(!radialInputFrame());
    wheel.since-=wheelHoldMs;pad(Dn);require(actionWheel::active() && radialInputFrame());aim=-1;pad(0);scriptedPad.pad.bLeftTrigger=0;
    // The sticks alone are Focus, and a bumper with a stick click does nothing here any more.
    rest();for(const UINT own:{LS|RS,LB|LS,LB|RS,RB|RS}){tap(own);require(!opened && !actionWheel::active() && !patrol::capturedAction);}

    // Bare D-pad Left and Right are the game's radio and explosives, also beside a prisoner. A bound button still acts.
    const auto oldOptions=patrol::targetForTest;
    patrol::targetForTest=patrol::TargetPrompt{patrol::EscortPrompt|patrol::CuffPrompt,Ped{77,1},{}};
    pad(0);tap(Lf);tap(Rt);require(!patrol::capturedAction);
    chords[Freeze]=RB|A;pad(0);pad(RB|A);require(patrol::capturedAction && patrol::capturedAction->action==patrol::Action::Drag);
    pad(0);patrol::capturedAction.reset();chords[Freeze]=0;patrol::targetForTest=oldOptions;targetMask=0;

    // An older file keeps its own buttons, together and at once as before.
    chords[Toggle]=LS|RS;chords[Radial]=LB|LS;rest();
    pad(LS|RS);require(opened);pad(0);closeRadio();releaseHold();pad(0);
    pad(LB|LS);require(actionWheel::active());pad(0);
    loadControls();rest();
    // The wheel and the radio may share one D-pad button. Nothing else may, and no other lone button is allowed.
    require(padConflict(Up_,Radial,nullptr).empty()==false && padConflict(A,Radial,nullptr).empty()==false && padConflict(Dn,Radial,nullptr).empty());
    require(padConflict(Dn,Toggle,nullptr).empty() && !padConflict(Dn,QuickSeat,nullptr).empty() && !padConflict(LB|Dn,QuickSeat,nullptr).empty());
    require(padConflict(Dn,Down,nullptr).empty());

    // Words name the button of what is in the player's hands.
    keys[Toggle]='T';keys[Radial]='Y';
    padInUse=true;require(pressFor(Toggle)==L"D-pad Down twice" && pressFor(Radial)==L"hold D-pad Down");
    padInUse=false;require(pressFor(Toggle)==L"T" && pressFor(Radial)==L"Y");
    padInUse=true;chords[QuickSeat]=LB|A;require(pressFor(QuickSeat)==L"LB + A");chords[QuickSeat]=0;
    // Coming back from story mode is not the lone button: the game holds that one for itself.
    require(storyChord()==(LS|RS) && storyWayBack().find(L"Left stick click + Right stick click")!=std::wstring::npos);

    // A call on screen says how a controller answers it, and it does.
    state=State::Offer;gpsStatus=gps::Result::Idle;notice=std::wstring(dispatchPrompt)+L"Test";noticeUntil=GetTickCount64()+9000;
    require(closedNotice().find(L"D-pad Down twice, then A")!=std::wstring::npos && closedNotice().find(L"N Decline")==std::wstring::npos && closedNotice().find(L"Test")!=std::wstring::npos);
    padInUse=false;require(closedNotice().rfind(dispatchPrompt,0)==0);
    menu=Page::Radio;selected=3;rest();tap(Dn);tap(Dn);require(opened && menu==Page::Radio && selected==0 && std::wstring_view(choices(state)[0].label).find(L"ccept")!=std::wstring_view::npos);
    closeRadio();releaseHold();pad(0);state=State::Available;gpsStatus=gps::Result::Idle;noticeUntil=0;

    // Cards: no key name while a controller is in use. Without a button of its own an action is on the wheel.
    testClient={0,0,1920,1080};shapeDraw=captureShape;look::cardsAt=look::openedAt=0;
    keys[FieldAction]=VK_NUMPAD0;keys[FleetPickup]='E';keys[Freeze]=0;
    displayedField={patrol::Action::Tow,{},{32,1},L"Dispatch tow for marked vehicle",1};
    padInUse=true;paintCards("pad-tow");
    require(cardTexts(cardCommands,L"Num 0")==0 && shapes(FlorinidaShapePad,Dn)==1 && cardTextContains(cardCommands,L"HOLD FOR WHEEL"));
    padInUse=false;paintCards("key-tow");require(cardTexts(cardCommands,L"Num 0")==1 && !cardTextContains(cardCommands,L"HOLD FOR WHEEL"));
    displayedField={};targetMask=patrol::BookPrompt;
    paintCards("key-book");require(shapesOf(FlorinidaShapePad)==0 && cardTexts(cardCommands,L"Y")==1 && cardTextContains(cardCommands,L"HOLD FOR WHEEL"));
    padInUse=true;paintCards("pad-book");require(shapes(FlorinidaShapePad,Dn)==1 && shapes(FlorinidaShapePad,Lf)==0);
    targetMask=0;nearGas=true;paintCards("pad-gas");require(cardTexts(cardCommands,L"E")==0 && shapes(FlorinidaShapePad,Dn)==1);nearGas=false;
    displayedField={patrol::Action::MarkTowVehicle,{},{32,1},L"Mark vehicle for tow",1};keys[MarkTowKey]=VK_NUMPAD9;
    paintCards("pad-mark");require(!cardTextContains(cardCommands,L"Num 9"));displayedField={};
    // The tutorial's first card shows the button twice, and pages name no key.
    tutorial::running=true;tutorial::step=tutorial::OpenRadio;const auto oldAt=officerAt;officerAt=gps::Position{1,2,3};
    paintCards("pad-tutorial");require(shapes(FlorinidaShapePad,Dn)==2);tutorial::running=false;officerAt=oldAt;
    toggle(Page::Radio);
    for(const Page each:{Page::Hotkeys,Page::Lighting}){
        menu=each;selected=0;positionNote.clear();
        const std::wstring said=detail();
        require(said.find(L"F2")==std::wstring::npos && said.find(L"F3")==std::wstring::npos);
    }
    menu=Page::Requests;selected=0;startRowEdit();require(editingRow && positionNote.find(L"Esc")==std::wstring::npos && positionNote.find(L"hold Y")!=std::wstring::npos);clearBindingInput();positionNote.clear();
    // A renderer without button pictures names them in words.
    shapeDraw=nullptr;menu=Page::Radio;paintCards("pad-words");
    require(cardTexts(cardCommands,L"A")==1 && cardTexts(cardCommands,L"B")==1 && cardTexts(cardCommands,L"Enter")==0 && cardTexts(cardCommands,L"F3")==0);
    closeRadio();releaseHold();

    pad(0);rest();menuInput::wheelHold(0);patrol::captureActions=false;patrol::capturedAction.reset();
    settingsPath=oldPath;state=oldState;unit=oldUnit;keys=oldKeys;chords=oldChords;rowBindings=oldRows;padRows=oldPads;padSample=oldSample;
    notice=oldNotice;noticeUntil=oldUntil;testClient=oldClient;displayedField=oldField;targetMask=oldMask;scriptedPad={};radialInputFrame();page->buttons=0;
    actionWheel::draw=oldDraw;actionWheel::snapshot=oldSnapshot;actionWheel::dispatch=oldDispatch;actionWheel::directionBegin=oldBegin;
    actionWheel::directionEnd=oldEnd;actionWheel::directionPoll=oldPoll;actionWheel::k9Snapshot=oldK9;
    selectAlt=oldAlt;selectMouse=oldMouse;emergencyKey=oldEmergency;shapeDraw=nullptr;padInUse=false;menu=Page::Radio;selected=0;positionNote.clear();
    require(DeleteFileW(file)!=0);
    puts("Pad gestures: hold for the wheel, twice for the radio, taps and combinations left to the game, controller words on every hint.");
}
