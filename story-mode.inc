// Story mode: the police mod steps aside so the game plays as it shipped. No radio, prompts, markers or keys, and
// the game's own police are back (patrol::setPoliceOff). Off until the radio key or its buttons are held.
// Included by radio.cpp before tick(). Radio thread only; [Mode] Story keeps the choice for the next start.
static constexpr ULONGLONG storyHoldMs=2000,storyHintMs=600,storyNoticeMs=8000;
static ULONGLONG storyHold=0; // when the way back went down; 0: not held
static bool storyHinted=false,storyTold=false;
// The game holds the lone D-pad button for itself, so there the way back is both sticks.
static UINT storyChord() {return lone(chords[Toggle])?UINT(XINPUT_GAMEPAD_LEFT_THUMB|XINPUT_GAMEPAD_RIGHT_THUMB):chords[Toggle];}
static std::wstring storyWayBack() {
    return L"Hold "+(padInUse && chords[Toggle]?padLabel(storyChord()):keyLabel(keys[Toggle]))+L" for 2 seconds to bring police back.";
}
static bool storyKeyDown() {return keys[Toggle] && (GetAsyncKeyState(int(keys[Toggle]))&0x8000)!=0;}
static void storyNotice(const std::wstring& words) {inform(words.c_str());noticeUntil=GetTickCount64()+storyNoticeMs;}
static void setStory(bool on) {
    storyMode=on;storyHold=0;storyHinted=false;storyTold=true;
    patrol::setPoliceOff(on);
    // Nothing pressed, shown or half typed crosses over.
    emergency={};phoneRequested=false;keyEvents.clear();dispatchReply=0;clearBindingInput();pendingTalk={};displayedField={};targetMask=0;
    wheelAbort();
    shown=Tool::None;nearPickup=nearGas=atBay=false;deskSite.reset();
    if(opened) closeRadio();
    padDrain=true;wasFocused=false;
    storyKey=!on && storyKeyDown()?keys[Toggle]:0;
    saveDispatchSetting(L"Mode",L"Story",on?1u:0u,"story mode");
    record(on?"Mode / story / police off":"Mode / police / back on");
    if(on) storyNotice(L"Story mode. "+storyWayBack());
    else storyNotice(L"Police is back. Press "+pressFor(Toggle)+L" for the radio.");
}
// True while story mode is on: tick() then does nothing else.
static bool storyTick(HWND game,LONG published) {
    if(!storyMode) return false;
    patrol::allowFieldInteractions(false);
    patrol::setHandheld(0);patrol::wantMdc(false);
    keyEvents.clear();
    // The press that chose the row stays with the closing menu until it is up.
    if(ownsHold) {if(published&0xffc) InterlockedIncrement(&page->heartbeat);else releaseHold();}
    const auto now=GetTickCount64();
    const auto pad=padSample(now);
    notePad(pad);
    const UINT back=storyChord();
    const bool buttons=pad.connected && back && (pad.pad.wButtons&back)==back;
    const bool key=storyKeyDown() && !(GetAsyncKeyState(VK_MENU)&0x8000) && !(GetAsyncKeyState(VK_CONTROL)&0x8000);
    if(!buttons && !key) {storyHold=0;storyHinted=false;}
    else if(!storyHold) storyHold=now;
    else if(now-storyHold>=storyHoldMs) {setStory(false);drawHud(game);return true;}
    else if(now-storyHold>=storyHintMs && !std::exchange(storyHinted,true)) inform(L"Keep holding to bring police back.");
    // Started in story mode: say so once the player is in the world.
    static ULONGLONG nextLook=0;
    if(!storyTold && now>=nextLook) {
        nextLook=now+500;
        gps::Position here{};
        if(gps::playerPosition(here)) {storyTold=true;storyNotice(L"Story mode. "+storyWayBack());}
    }
    drawHud(game);
    return true;
}
