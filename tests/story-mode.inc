// Story mode: every police key, button, prompt, marker and card is off and the game gets its input back whole.
// Holding the radio key or its two buttons brings it back. And the row that puts every control back to default.
static void exerciseStoryMode(){
    wchar_t tmp[MAX_PATH]{},file[MAX_PATH]{};
    require(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"frs",0,file));
    const auto oldPath=settingsPath;const auto oldState=state;const auto* oldUnit=unit;const auto oldSign=signIn;const auto oldAt=officerAt;
    const auto oldKeys=keys,oldChords=chords;const auto oldRows=rowBindings;const auto oldPads=padRows;const auto oldSample=padSample;
    const auto oldAlt=selectAlt,oldMouse=selectMouse,oldEmergency=emergencyKey;
    settingsPath=file;padSample=readScriptedPad;scriptedPad={};keyEvents.clear();captured={};typingHeld={};responseHeld={};heldPhysical=0;
    rowBindings={};padRows.clear();
    require(WritePrivateProfileStringW(L"Dispatch",L"RadioChatter",L"3",file));
    loadControls();
    const auto hook=[](UINT vk,bool down){
        KBDLLHOOKSTRUCT k{};k.vkCode=vk;k.scanCode=0;
        return keyInput(HC_ACTION,down?WM_KEYDOWN:WM_KEYUP,reinterpret_cast<LPARAM>(&k))==1;
    };
    const auto tap=[&](UINT vk){const bool down=hook(vk,true),up=hook(vk,false);tick();return down||up;};
    const auto saved=[&]{return GetPrivateProfileIntW(L"Mode",L"Story",7,file);};
    const auto last=[]{selected=choices(state).size()-1;return std::wstring_view(choices(state)[selected].label);};
    closeRadio();releaseHold();phoneRequested=false;noticeUntil=0;state=State::Off;signIn=SignIn::Groups;unit=nullptr;
    gpsStatus=gps::Result::Idle;page->buttons=0;page->open=0;tick();

    // The first page off duty has the switch, last, and says how to come back.
    require(tap('T') && opened && menu==Page::Radio && !storyMode && !patrol::policeOff());
    require(last()==L"Story mode (police off)" && std::wstring(detail()).find(L"Hold T")!=std::wstring::npos);
    // Enter was pressed on the row: its release still belongs to the radio, everything after it to the game.
    require(hook(VK_RETURN,true));tick();
    require(storyMode && patrol::policeOff() && !opened && saved()==1);
    require(notice.find(L"Hold T")!=std::wstring::npos && GetTickCount64()<noticeUntil);
    require(hook(VK_RETURN,true) && hook(VK_RETURN,false) && !hook(VK_RETURN,true) && !hook(VK_RETURN,false));
    tick();tick();require(!ownsHold && !page->open);
    nearPickup=true;deskSite=patrol::Duty;tutorial::running=true;officerAt=gps::Position{1,2,3};
    for(const UINT vk:{UINT('T'),UINT('Y'),UINT('Z'),UINT('N'),UINT('E'),UINT('F'),UINT(VK_OEM_PERIOD),UINT(VK_UP),UINT(VK_NUMPAD1),UINT(VK_ADD),UINT(VK_END)})
        require(!tap(vk) && !opened && !phoneRequested && !wheel.open && !wheel.pressed && keyEvents.empty());
    require(!tutorial::visible() && !capture(VK_LBUTTON,true) && !capture(VK_LBUTTON,false));
    nearPickup=false;deskSite.reset();tutorial::running=false;officerAt=oldAt;

    // A press is not enough. Holding is, and the key that did it must come up before it opens the radio.
    heldPhysical='T';tick();require(storyHold && storyMode);
    heldPhysical=0;tick();require(!storyHold && storyMode);
    heldPhysical='T';tick();storyHold-=storyHoldMs;tick();
    require(!storyMode && !patrol::policeOff() && saved()==0 && !opened && notice.find(L"Police")!=std::wstring::npos);
    require(!hook('T',true) && !hook('T',true));tick();require(!opened);
    heldPhysical=0;require(!hook('T',false));tick();
    require(tap('T') && opened);

    // The same with the controller: LS + RS held; still down afterwards they do not open the radio, D-pad Down twice does.
    LONG bits=0;
    for(unsigned i=0;i<menuInput::count;++i) if(menuInput::buttons[i]&storyChord()) bits|=1L<<i;
    const auto pad=[&](bool down){page->buttons=down?bits:0;scriptedPad.connected=true;scriptedPad.pad.wButtons=WORD(down?storyChord():0u);tick();};
    const auto twice=[&]{for(int i=0;i<2;++i){scriptedPad.pad.wButtons=WORD(chords[Toggle]);tick();scriptedPad.pad.wButtons=0;tick();}};
    last();activate();require(storyMode);pad(false);
    twice();require(storyMode && !opened);
    pad(true);require(storyMode && storyHold && !opened);
    storyHold-=storyHoldMs;pad(true);require(!storyMode && !opened);
    pad(true);pad(true);require(!opened);pad(false);twice();require(opened);
    closeRadio();releaseHold();

    // On duty Go off duty stays the last row and never this one. Ending the shift lands on the page that has the switch.
    unit=&patrolAudio::callsigns[0];shiftStarted=GetTickCount64();
    for(const auto on:{State::Available,State::Busy}){
        state=on;menu=Page::Radio;require(last()==L"Go off duty");
        for(const auto& row:choices(state)) require(row.tool!=Tool::StoryMode);
    }
    state=State::Available;tick();opened=true;ownsHold=true;menu=Page::Radio;last();activate();
    require(state==State::Off && opened && !storyMode && last()==L"Story mode (police off)");activate();
    require(storyMode && state==State::Off && !unit && !shiftStarted && !opened && saved()==1);
    tick();require(!hudVisible || GetTickCount64()<noticeUntil);
    setStory(false);

    // Default controls: two presses, then keys, buttons and saved shortcuts are as shipped. Other settings stay.
    const auto shippedKeys=keys,shippedChords=chords;
    require(WritePrivateProfileStringW(L"Keyboard",L"Toggle",L"0x4B",file) && WritePrivateProfileStringW(L"Keyboard",L"QuickReady",L"0",file) &&
        WritePrivateProfileStringW(L"Keyboard",L"SelectAlt",L"0",file) && WritePrivateProfileStringW(L"Keyboard",L"EmergencyAssist",L"0x24",file) &&
        WritePrivateProfileStringW(L"Controller",L"Toggle",L"0x0300",file) &&
        WritePrivateProfileStringW(L"RadioActions",L"74",(std::to_wstring(int(Page::Patrol))+L"|Ask for ID").c_str(),file) &&
        WritePrivateProfileStringW(L"RadioPad",L"0x1100",(std::to_wstring(int(Page::Requests))+L"|Fire department").c_str(),file));
    loadControls();
    require(keys[Toggle]=='K' && !keys[QuickReady] && !selectAlt && emergencyKey==VK_HOME && chords[Toggle]==0x0300 && rowBindings['J'] && padRows.size()==1);
    opened=true;ownsHold=true;menu=Page::Hotkeys;positionNote.clear();
    require(last()==L"Default controls");
    startRowEdit();require(!editingRow && !editingControl);positionNote.clear();
    activate();require(keys[Toggle]=='K' && positionNote.find(L"again")!=std::wstring::npos);
    defaultsAsked-=defaultsAskMs;activate();require(keys[Toggle]=='K'); // too late: asks once more
    activate();
    require(keys==shippedKeys && chords==shippedChords && selectAlt==VK_RETURN && selectMouse==VK_LBUTTON && emergencyKey==VK_END);
    require(!rowBindings['J'] && padRows.empty() && positionNote.find(L"default")!=std::wstring::npos);
    require(GetPrivateProfileIntW(L"Dispatch",L"RadioChatter",0,file)==3);
    keys={};chords={};rowBindings={};loadControls();require(keys==shippedKeys && chords==shippedChords); // it was saved
    require(last()==L"Default controls");activate();require(positionNote.find(L"again")!=std::wstring::npos); // armed once per reset

    closeRadio();releaseHold();DeleteFileW(file);DeleteFileW((std::wstring(file)+L".bak").c_str());
    settingsPath=oldPath;state=oldState;unit=oldUnit;signIn=oldSign;officerAt=oldAt;keys=oldKeys;chords=oldChords;rowBindings=oldRows;padRows=oldPads;
    padSample=oldSample;selectAlt=oldAlt;selectMouse=oldMouse;emergencyKey=oldEmergency;scriptedPad={};padDrain=false;noticeUntil=0;positionNote.clear();selected=0;
    
    puts("Story mode: input passes whole, held radio key or buttons bring police back, shift ends first. Default controls: asked twice, saved.");
}
