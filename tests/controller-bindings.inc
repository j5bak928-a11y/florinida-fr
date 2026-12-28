// 0.8.0 controller bindings: capture after neutral, Y to bind/cancel/clear, [Controller] and [RadioPad]
// persistence, reload, tick routing, conflicts, write failure, pad loss and no leakage after capture.
static menuInput::PadSample scriptedPad{};
static menuInput::PadSample readScriptedPad(ULONGLONG){return scriptedPad;}
static void exerciseControllerBindings(){
    wchar_t temp[MAX_PATH]{},file[MAX_PATH]{};
    require(GetTempPathW(MAX_PATH,temp) && GetTempFileNameW(temp,L"ffr",0,file));
    const auto originalPath=settingsPath;const auto originalKeys=keys;const auto originalChords=chords;
    const auto originalBindings=rowBindings;const auto originalPads=padRows;const auto originalSample=padSample;
    settingsPath=file;padSample=readScriptedPad;rowBindings={};padRows.clear();
    constexpr UINT LB=XINPUT_GAMEPAD_LEFT_SHOULDER,RB=XINPUT_GAMEPAD_RIGHT_SHOULDER,A=XINPUT_GAMEPAD_A,
        X=XINPUT_GAMEPAD_X,Y=XINPUT_GAMEPAD_Y,Up_=XINPUT_GAMEPAD_DPAD_UP,Left_=XINPUT_GAMEPAD_DPAD_LEFT,Right_=XINPUT_GAMEPAD_DPAD_RIGHT;
    // An older file with its two-button chords (the shipped lone D-pad buttons are in pad-gestures.inc).
    chords={};chords[Toggle]=0xc0;chords[Up]=Up_;chords[Down]=XINPUT_GAMEPAD_DPAD_DOWN;chords[Select]=Right_;
    chords[Back]=Left_;chords[Phone]=Up_;chords[PhoneBack]=XINPUT_GAMEPAD_B;chords[ToolsToggle]=0x0180;
    chords[MarkTowKey]=0x0280;chords[Radial]=0x0140;
    const auto pad=[](UINT buttons){scriptedPad.connected=true;scriptedPad.pad.wButtons=WORD(buttons);tick();};
    const auto holdY=[&]{pad(Y);padCapture.since-=padClearMs;pad(Y);}; // held past the clear threshold
    const auto holdBind=[&]{pad(Y);require(!editingRow);bindHold-=padBindMs;pad(Y);}; // any page but Hotkeys starts binding on a hold
    const auto press=[](UINT vk){require(editKey(vk,true));require(editKey(vk,false));};
    auto pick=[](const wchar_t* label){
        const auto& options=choices(state);
        auto row=std::find_if(options.begin(),options.end(),[&](const Choice& c){return std::wstring_view(c.label)==label;});
        require(row!=options.end());selected=size_t(row-options.begin());
    };
    const RowBinding fireRow{Page::Requests,L"Fire department"},plateRow{Page::Traffic,L"Radio plate check"};
    const auto refused=[]{return positionNote.find(L"Choose another")!=std::wstring::npos;};
    opened=true;ownsHold=true;phoneRequested=false;state=State::Available;menu=Page::Requests;positionNote.clear();
    patrol::captureActions=true;patrol::capturedAction.reset();keyEvents.clear();
    pad(0);

    // A tap of Y on a row only says how to bind it. Letting go early leaves no trace.
    pick(L"Fire department");pad(Y);
    require(!editingRow && positionNote==L"Keep holding Y to bind this row.");
    bindHold-=padBindMs-100;pad(Y);require(!editingRow);
    pad(0);require(!editingRow && positionNote.empty());
    // Y with another button, or already down when the radio opened, never starts it.
    pad(Y);pad(Y|LB);pad(Y);require(!bindHold);pad(Y);require(!editingRow);pad(0);
    closeRadio();releaseHold();pad(Y);toggle(Page::Requests);pad(Y);require(!bindHold && !editingRow);pad(0);
    pick(L"Fire department");positionNote.clear();
    // Moving to another row while holding starts again.
    pad(Y);bindHold-=padBindMs;++selected;pad(Y);require(!editingRow);pad(0);
    // Y held on a row starts binding; the Y that opened the editor is never captured.
    pick(L"Fire department");holdBind();require(editingRow && sameRow(*editingRow,fireRow) && !editingControl);
    pad(Y);pad(Y);require(editingRow && !padCapture.armed && !padCapture.chord);
    pad(0);pad(LB);pad(LB|A);require(editingRow && positionNote==L"Release to bind LB + A.");
    pad(0);require(!editingRow && boundChord(fireRow)==(LB|A) && !patrol::capturedAction);
    require(positionNote==L"Controller saved: LB + A");
    wchar_t saved[384]{};
    GetPrivateProfileStringW(L"RadioPad",L"0x1100",L"",saved,384,file);
    require(std::to_wstring(int(Page::Requests))+L"|Fire department"==saved);
    padRows.clear();loadRowBindings();require(boundChord(fireRow)==(LB|A));

    // Routing with the menu open: one action per press, a held chord never repeats.
    pad(LB);pad(LB|A);require(patrol::capturedAction && patrol::capturedAction->action==patrol::Action::RequestFire);
    patrol::capturedAction.reset();pad(LB|A);pad(LB);require(!patrol::capturedAction);pad(0);
    // Closed: the same page+label routing as a key shortcut opens Requests and sends it.
    closeRadio();releaseHold();pad(LB|A);
    require(opened && menu==Page::Requests && patrol::capturedAction && patrol::capturedAction->action==patrol::Action::RequestFire);
    pad(0);closeRadio();releaseHold();patrol::capturedAction.reset();
    {
        // The pad drops out and returns with the buttons still down: neither a radio pad shortcut nor a
        // published control acts again. A release and a fresh press does.
        pad(LB|A);require(patrol::capturedAction.has_value());
        closeRadio();releaseHold();patrol::capturedAction.reset();
        scriptedPad.connected=false;tick();pad(LB|A);require(!opened && !patrol::capturedAction);
        pad(0);pad(LB|A);require(opened && patrol::capturedAction && patrol::capturedAction->action==patrol::Action::RequestFire);
        pad(0);closeRadio();releaseHold();patrol::capturedAction.reset();
        LONG stickBits=0;
        for(unsigned i=0;i<menuInput::count;++i) if(menuInput::buttons[i]&chords[Toggle]) stickBits|=1L<<i;
        const auto published=[&](bool connected){
            page->buttons=connected?stickBits:0;scriptedPad.connected=connected;
            scriptedPad.pad.wButtons=WORD(connected?chords[Toggle]:0u);tick();
        };
        published(true);require(opened && menu==Page::Radio);
        published(false);published(true);require(opened);
        page->buttons=0;pad(0);published(true);require(!opened);
        page->buttons=0;pad(0);closeRadio();releaseHold();patrol::capturedAction.reset();
    }
    {
        // Plain A selects and plain B goes back while the radio is open. A saved shortcut on A works
        // only while it is closed, and a chord that contains A fires nothing but its own row.
        const auto savedRows=padRows;
        const auto both=[&](UINT buttons){
            LONG bits=0;
            for(unsigned i=0;i<menuInput::count;++i) if(menuInput::buttons[i]&buttons) bits|=1L<<i;
            page->buttons=bits;pad(buttons);
        };
        constexpr UINT B=XINPUT_GAMEPAD_B;
        padRows.push_back({A,{Page::Requests,L"EMS"},L"0x1000"});
        toggle(Page::Radio);both(0);pick(L"Police services");
        both(A);require(opened && menu==Page::Patrol && !patrol::capturedAction);
        both(A);require(menu==Page::Patrol && !patrol::capturedAction); // held: once
        both(0);both(B);require(opened && menu==Page::Radio);
        both(B);require(opened && menu==Page::Radio);
        // On the page that holds both rows: the chord sends its own, plain A only the highlighted one.
        both(0);changePage(Page::Requests);pick(L"Fire department");both(LB);both(LB|A);
        require(patrol::capturedAction && patrol::capturedAction->action==patrol::Action::RequestFire);
        both(0);patrol::capturedAction.reset();both(A);
        require(patrol::capturedAction && patrol::capturedAction->action==patrol::Action::RequestFire);
        both(0);patrol::capturedAction.reset();changePage(Page::Radio);
        both(B);require(!opened && ownsHold); // B stays from the game until it is released
        both(0);require(!ownsHold);
        both(A);require(opened && patrol::capturedAction && patrol::capturedAction->action==patrol::Action::RequestEMS);
        both(0);closeRadio();releaseHold();patrol::capturedAction.reset();
        // A control the player put on plain A keeps it.
        // The button that answered a walk-up prompt opens the page and nothing more, even while it stays down.
        chords[Select]=Right_;padRows.clear();
        for(const UINT answer:{Y,A,UINT(XINPUT_GAMEPAD_B)}){
            closeRadio();releaseHold();both(0);patrol::capturedAction.reset();
            patrol::FieldHint point{patrol::Action::StationPoint,{},{},L"Walk-up",1,true};point.key=patrol::MotorPool;point.walkUp=true;
            both(answer);patrol::walkUpForTest=point;both(answer);require(opened && menu==Page::Fleet);
            both(answer);both(answer);require(opened && menu==Page::Fleet && !editingRow && !patrol::capturedAction);
            both(0);require(opened && menu==Page::Fleet);
        }
        both(XINPUT_GAMEPAD_B);both(0);require(menu!=Page::Fleet); // a fresh B works again
        closeRadio();releaseHold();both(0);patrol::capturedAction.reset();
        padRows=savedRows;const auto freeze=std::exchange(chords[QuickFreeze],A);
        toggle(Page::Radio);both(0);pick(L"Police services");both(A);require(menu==Page::Radio);
        both(0);chords[QuickFreeze]=freeze;closeRadio();releaseHold();patrol::capturedAction.reset();
    }
    // Another trainer menu owns the pad, or the phone is up: nothing.
    page->open=1;pad(LB|A);require(!opened && !patrol::capturedAction);pad(0);page->open=0;
    phoneRequested=true;pad(LB|A);require(!opened && !patrol::capturedAction);pad(0);phoneRequested=false;

    // A single button plays the game: never a shortcut, also not one saved by an older version.
    toggle(Page::Traffic);pick(L"Radio plate check");holdBind();pad(0);
    for(UINT alone:{RB,X,A}){pad(alone);pad(0);require(editingRow && refused() && !boundChord(plateRow));}
    clearBindingInput();startControlEdit(QuickSeat);pad(0);pad(RB);pad(0);require(editingControl==QuickSeat && refused() && !chords[QuickSeat]);
    clearBindingInput();closeRadio();releaseHold();pad(0);
    // So are the keys the game walks and picks weapons with.
    toggle(Page::Traffic);pick(L"Radio plate check");startRowEdit();
    for(UINT own:{UINT('2'),UINT('W'),UINT(VK_SPACE),UINT(VK_TAB)})require(!saveEditedKey(own) && refused() && !boundKey(plateRow));
    clearBindingInput();closeRadio();releaseHold();
    {
        const auto oldFile=std::wstring(temp)+L"ffr-old-binds.ini";
        const auto keptPath=std::exchange(settingsPath,oldFile);const auto keptKeys=rowBindings;const auto keptPads=padRows;
        require(WritePrivateProfileStringW(L"RadioPad",L"0x1000",L"0|Accept call",oldFile.c_str()) &&
                WritePrivateProfileStringW(L"RadioActions",L"50",L"4|Ask for ID",oldFile.c_str()) &&
                WritePrivateProfileStringW(L"RadioActions",L"74",L"4|Ask for ID",oldFile.c_str()));
        loadRowBindings();
        require(padRows.empty() && !rowBindings['2'] && rowBindings['J']);
        DeleteFileW(oldFile.c_str());settingsPath=keptPath;rowBindings=keptKeys;padRows=keptPads;
    }
    // Conflicts: equal, nested either way, hardcoded D-pad, navigation, stick-click toggles, Phone back.
    toggle(Page::Traffic);pick(L"Radio plate check");holdBind();pad(0);require(editingRow && sameRow(*editingRow,plateRow));
    for(UINT taken:{LB|A,LB,LB|A|X,Left_,Up_|A,UINT(XINPUT_GAMEPAD_LEFT_THUMB),XINPUT_GAMEPAD_B|X}){
        pad(taken);pad(0);require(editingRow && refused() && !boundChord(plateRow));
    }
    pad(LB|A);pad(0);require(positionNote==L"Conflicts with Fire department. Choose another.");
    pad(Left_);pad(0);require(positionNote==L"One button alone belongs to the game. Choose another, two together.");
    pad(RB|A);pad(0);require(!editingRow && boundChord(plateRow)==(RB|A));
    pad(0);closeRadio();releaseHold();patrol::capturedAction.reset();
    pad(RB|A);require(!opened && patrol::capturedAction && patrol::capturedAction->action==patrol::Action::RadioPlate);
    pad(0);patrol::capturedAction.reset();

    // Y tapped cancels; Y held clears the controller binding only.
    toggle(Page::Requests);pick(L"Fire department");
    holdBind();pad(0);pad(Y);require(positionNote.rfind(L"Release to cancel",0)==0);
    pad(0);require(!editingRow && positionNote==L"Binding cancelled." && boundChord(fireRow)==(LB|A));
    holdBind();pad(0);holdY();require(positionNote==L"Release to clear the controller binding.");
    pad(0);require(!editingRow && !boundChord(fireRow) && positionNote==L"Controller binding cleared.");
    require(!GetPrivateProfileStringW(L"RadioPad",L"0x1100",L"",saved,384,file));
    // A pad-started edit still takes a key; key and pad bindings stay independent.
    holdBind();pad(0);press(VK_F9);require(rowBindings[VK_F9] && sameRow(*rowBindings[VK_F9],fireRow) && !boundChord(fireRow));
    press(VK_F3);press(VK_DELETE);require(!rowBindings[VK_F9]);
    // Losing the pad drops a partial chord; a reconnect with buttons held waits for neutral again.
    holdBind();pad(0);pad(LB);scriptedPad.connected=false;tick();
    require(editingRow && !padCapture.armed && !padCapture.chord);
    pad(LB|A);pad(0);require(editingRow && !boundChord(fireRow));
    press(VK_ESCAPE);require(!editingRow);
    // Y is not a bind button while a control already uses it.
    chords[QuickSeat]=Y;pad(Y);require(!bindHold && !editingRow);pad(0);chords[QuickSeat]=0;

    // Hotkeys: readable controller column, pad-only rows listed and editable.
    changePage(Page::Hotkeys);keys[Radial]=radialDefault;
    pick((L"Action wheel  /  "+keyLabel('Y')+L"  /  LB + Left stick click").c_str());
    // Rebinding is what this page is for: a tap is enough.
    pick(L"Radio plate check  /  Unbound  /  RB + A");pad(0);pad(Y);
    require(editingRow && sameRow(*editingRow,plateRow));
    pad(0);holdY();pad(0);require(!editingRow && !boundChord(plateRow));
    // Physical F3 on the live Action wheel row takes a chord; a hand-edited [Keyboard] Radial stays as written.
    require(WritePrivateProfileStringW(L"Keyboard",L"Radial",L"71",file));keys[Radial]='G';
    pick((L"Action wheel  /  "+keyLabel('G')+L"  /  LB + Left stick click").c_str());
    press(VK_F3);require(editingControl==Radial);
    pad(0);pad(RB);pad(RB|A);pad(0);
    require(!editingControl && chords[Radial]==(RB|A) && GetPrivateProfileIntW(L"Controller",L"Radial",0,file)==(RB|A));
    require(keys[Radial]=='G' && GetPrivateProfileIntW(L"Keyboard",L"Radial",0,file)==71);
    pick((L"Action wheel  /  "+keyLabel('G')+L"  /  RB + A").c_str());
    // The emergency key is refused for the wheel as on restart; the saved key is untouched.
    const UINT savedEmergency=emergencyKey;emergencyKey=VK_F19;
    require(std::none_of(keys.begin(),keys.end(),[](UINT k){return k==VK_F19;}) && !rowBindings[VK_F19]);
    press(VK_F3);require(editingControl==Radial);press(VK_F19);
    require(editingControl==Radial && refused() && keys[Radial]=='G' && GetPrivateProfileIntW(L"Keyboard",L"Radial",0,file)==71);
    press(VK_ESCAPE);require(!editingControl);emergencyKey=savedEmergency;
    // F2 cycles lights on the Lighting page, but never while the action wheel is open.
    menu=Page::Lighting;patrol::capturedAction.reset();actionWheel::isOpen=true;
    require(!handleBindingInput(VK_F2,true) && !patrol::capturedAction);
    actionWheel::isOpen=false;
    require(handleBindingInput(VK_F2,true) && patrol::capturedAction && patrol::capturedAction->action==patrol::Action::CyclePattern);
    patrol::capturedAction.reset();
    {
        // The two reflected-light rows rename themselves with their value, so a saved label would stop
        // matching after one use: F3 and Y refuse them like the dispatch settings.
        const size_t hotkeyRow=selected;
        for(size_t row=patrol::lightPresetCount;row<choices(state).size();++row){
            selected=row;positionNote.clear();press(VK_F3);
            require(!editingRow && positionNote==L"Settings rows cannot be bound.");
            positionNote.clear();holdBind();require(!editingRow && positionNote==L"Settings rows cannot be bound.");pad(0);
        }
        selected=hotkeyRow;positionNote.clear();
    }
    menu=Page::Hotkeys;
    require(WritePrivateProfileStringW(L"Keyboard",L"Radial",nullptr,file));keys[Radial]=radialDefault;
    // The D-pad Right (Select) press that opened a control editor is still held: never captured.
    startControlEdit(Radial);pad(Right_);pad(0);pad(LB);pad(LB|X);pad(0);
    require(!editingControl && chords[Radial]==(LB|X) && GetPrivateProfileIntW(L"Controller",L"Radial",0,file)==(LB|X));
    // A late published press after capture never acts; the next real press does.
    LONG rightBit=0;
    for(unsigned i=0;i<menuInput::count;++i) if(menuInput::buttons[i]==Right_) rightBit=1L<<i;
    page->buttons=rightBit;tick();require(!editingControl && !editingRow);
    page->buttons=0;tick();page->buttons=rightBit;tick();require(editingControl || editingRow);
    page->buttons=0;tick();clearBindingInput();
    // Control conflicts, D-pad reservation and nav clearing; Phone may share D-pad Up with Browse up.
    startControlEdit(QuickSeat);pad(0);pad(LB|X);pad(0);require(positionNote==L"Conflicts with Action wheel. Choose another.");
    pad(Left_);pad(0);require(editingControl && refused());
    pad(Y);pad(0);require(!editingControl && !chords[QuickSeat]);
    startControlEdit(Select);pad(0);holdY();pad(0);
    require(editingControl==Select && chords[Select]==Right_ && positionNote==L"Choose a replacement for this navigation button.");
    pad(Y);pad(0);require(!editingControl);
    chords[Phone]=0;startControlEdit(Phone);pad(0);pad(Up_);pad(0);require(!editingControl && chords[Phone]==Up_);
    // A failed write keeps the old binding and the editor open.
    settingsPath=std::wstring(temp)+L"ffr-missing-7c1e\\pad.ini";
    startControlEdit(QuickSeat);pad(0);pad(RB|X);pad(0);
    require(editingControl==QuickSeat && !chords[QuickSeat] && positionNote==L"Could not save the controller binding to the mod settings.");
    settingsPath=file;clearBindingInput();

    // Reload skips invalid, reserved and ambiguous hand edits without rewriting them; a hand-written name clears.
    require(WritePrivateProfileStringW(L"RadioPad",nullptr,nullptr,file));
    const auto fireValue=std::to_wstring(int(Page::Requests))+L"|Fire department";
    const auto plateValue=std::to_wstring(int(Page::Traffic))+L"|Radio plate check";
    for(const auto& [name,value]:std::initializer_list<std::pair<const wchar_t*,std::wstring>>{
            {L"0x8000",fireValue},{L"0x0001",fireValue},{L"junk",fireValue},{L"0x1200",L"99|Nothing"},
            {L"0x5000",fireValue},{L"0x1000",plateValue},{L"768",plateValue},{L"0x0200",fireValue}})
        require(WritePrivateProfileStringW(L"RadioPad",name,value.c_str(),file));
    loadRowBindings();
    require(padRows.size()==2 && boundChord(fireRow)==0x5000 && boundChord(plateRow)==0x0300);
    require(GetPrivateProfileStringW(L"RadioPad",L"0x8000",L"",saved,384,file)); // left as is
    startControlEdit(Count+256+int(padRowFor(plateRow)-padRows.data()));
    pad(0);holdY();pad(0);require(!boundChord(plateRow) && !GetPrivateProfileStringW(L"RadioPad",L"768",L"",saved,384,file));

    // Action wheel: appended before Count, Y (X is LARP shoot / VODKA shoulder) and D-pad Down
    // by default, each giving way.
    static_assert(radialDefault==0x59);
    require(Radial==Count-2 && QuickPartner==Count-1 && !wcscmp(controlNames[Radial],L"Radial") && !wcscmp(controlLabels[Radial],L"Action wheel"));
    require(GetPrivateProfileIntW(L"Keyboard",L"Radial",0,L".\\Florinida FR.ini")==radialDefault &&
            GetPrivateProfileIntW(L"Controller",L"Radial",0,L".\\Florinida FR.ini")==XINPUT_GAMEPAD_DPAD_DOWN);
    keys[Radial]=keyboardBinding(controlNames[Radial],radialDefault);keys[QuickSeat]=0;
    require(keys[Radial]=='Y' && !resolveKeyConflict(Radial,"Action wheel"));
    keys[QuickSeat]='Y';require(resolveKeyConflict(Radial,"Action wheel") && !keys[Radial] && keys[QuickSeat]=='Y');
    padRows.clear();chords[Radial]=0x0140;require(!resolvePadConflict(Radial,"Action wheel") && chords[Radial]==0x0140);
    chords[ToolsToggle]=LB;require(resolvePadConflict(Radial,"Action wheel") && !chords[Radial]);

    // Ready stance and Tackle bound only to the controller: one action per press.
    pad(0);clearBindingInput();closeRadio();releaseHold();page->buttons=0;tick();phoneRequested=false;
    const auto bitFor=[](UINT mask){LONG bits=0;for(unsigned i=0;i<menuInput::count;++i)if(menuInput::buttons[i]&mask)bits|=1L<<i;return bits;};
    const bool wasReady=std::exchange(patrol::simulatedReady,true),wasOnFoot=std::exchange(patrol::simulatedOnFoot,true);
    for(const auto [control,action]:{std::pair{QuickReady,patrol::Action::ReadyStance},std::pair{QuickTackle,patrol::Action::Tackle}}){
        keys[control]=0;chords[control]=RB|X;patrol::capturedAction.reset();
        page->buttons=bitFor(RB|X);pad(RB|X);
        require(patrol::capturedAction && patrol::capturedAction->action==action);
        patrol::capturedAction.reset();tick();require(!patrol::capturedAction);
        page->buttons=0;pad(0);chords[control]=0;
    }
    patrol::simulatedReady=wasReady;patrol::simulatedOnFoot=wasOnFoot;
    // No action may take the emergency key.
    const UINT keptEmergency=std::exchange(emergencyKey,UINT(VK_END));
    for(const auto control:{QuickSeat,QuickMDT,FleetPickup}){
        const UINT before=keys[control];editingControl=control;
        require(!saveEditedKey(VK_END) && refused() && keys[control]==before);
    }
    emergencyKey=keptEmergency;

    pad(0);clearBindingInput();closeRadio();releaseHold();page->buttons=0;
    settingsPath=originalPath;keys=originalKeys;chords=originalChords;rowBindings=originalBindings;padRows=originalPads;
    padSample=originalSample;patrol::captureActions=false;patrol::capturedAction.reset();
    require(DeleteFileW(file)!=0);
    puts("Controller bindings passed: Y bind, capture after neutral, cancel/clear, save, reload, routing, conflicts, write failure, pad loss, no leakage, Action wheel defaults.");
}
