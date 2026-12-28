// The first shift: one card at a time, finished by doing the thing it teaches, skippable and replayable, saved once.
static void exerciseTutorial(){
    wchar_t tmp[MAX_PATH]{},file[MAX_PATH]{};
    require(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"frt",0,file));
    const auto oldPath=settingsPath;const auto oldState=state;const auto* oldUnit=unit;const auto oldAt=officerAt;const auto oldSign=signIn;
    const auto oldKeys=keys,oldChords=chords;const auto oldClient=testClient;const auto oldDraw=actionWheel::draw;
    settingsPath=file;require(WritePrivateProfileStringW(L"Keyboard",L"MarkTow",L"0x46",file));
    if(GetEnvironmentVariableW(L"FFR_CARD_PREVIEW",nullptr,0)>0)require(fopen_s(&cardPreview,"tutorial-preview.tsv","w")==0 && cardPreview);
    closeRadio();releaseHold();phoneRequested=false;noticeUntil=0;displayedField={};targetMask=0;testClient={0,0,1920,1080};
    state=State::Off;signIn=SignIn::Groups;officerAt=gps::Position{1,2,3};
    actionWheel::draw=[](const FlorinidaRadialPayload*){return 1;};
    keys[Toggle]='T';chords[Toggle]=XINPUT_GAMEPAD_LEFT_THUMB|XINPUT_GAMEPAD_RIGHT_THUMB;keys[Radial]='G';chords[Radial]=XINPUT_GAMEPAD_LEFT_SHOULDER;
    keys[QuickStop]=VK_ADD;chords[QuickStop]=0;
    shapeDraw=captureShape;padInUse=false;
    const auto shows=[](const wchar_t* words){return cardTextContains(cardCommands,words);};
    using namespace tutorial;
    // Off: nothing on screen and nothing moves.
    running=false;update(1000,{});paintCards("none");require(!shows(L"FIRST SHIFT"));

    start();
    require(running && step==OpenRadio && visible());
    paintCards("tutorial-radio");
    require(shows(L"FIRST SHIFT") && shows(L"Open your radio") && cardTexts(cardCommands,L"T")==1);
    padInUse=true;paintCards("tutorial-radio-pad");
    require(cardTexts(cardCommands,L"T")==0 && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_LEFT_THUMB)==1 && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_RIGHT_THUMB)==1);
    // Doing it ticks the card, and only then comes the next one.
    ULONGLONG now=10000;
    const auto finish=[&](Seen seen,Step after){
        const auto before=step;
        update(now,seen);require(step==before && tickedAt==now);
        paintCards("tutorial-tick");require(shapes(FlorinidaShapeIcon,FlorinidaMenuCheck)==1);
        update(now+tickMs-1,{});require(step==before); // even if it is undone at once
        update(now+tickMs,seen);require(step==after && !tickedAt);
        now+=5000;
    };
    Seen seen{};
    update(now,seen);require(step==OpenRadio);
    seen.radio=true;finish(seen,GoOnDuty);
    paintCards("tutorial-duty");require(shows(L"Go on duty") && shows(L"agency"));
    seen.duty=true;seen.radio=false;finish(seen,Wheel);
    state=State::Available;unit=&patrolAudio::callsigns[0];
    paintCards("tutorial-wheel");require(shows(L"action wheel") && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_LEFT_SHOULDER)==1);
    seen.wheel=true;finish(seen,PullOver);seen.wheel=false;
    // Pull over has a key, but no pad button: with the pad it is taught through the wheel.
    paintCards("tutorial-pull");require(shows(L"Pull Over") && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_LEFT_SHOULDER)==1);
    padInUse=false;paintCards("tutorial-pull-key");require(cardTexts(cardCommands,keyLabel(VK_ADD))==1);
    // A call has priority over a lesson.
    state=State::EnRoute;require(!visible());state=State::Available;require(visible());
    seen.stop=true;finish(seen,Window);
    paintCards("tutorial-window");require(shows(L"window"));
    seen.licence=true;finish(seen,EndStop);
    require(GetPrivateProfileIntW(L"Tutorial",L"Done",0,file)==0);
    seen.stop=false;finish(seen,Finished);
    // Done is saved once, beside everything else in the file; the last card leaves by itself.
    require(GetPrivateProfileIntW(L"Tutorial",L"Done",0,file)==1 && GetPrivateProfileIntW(L"Keyboard",L"MarkTow",0,file)==0x46);
    paintCards("tutorial-done");require(shows(L"on your own"));
    update(now,seen);require(running);update(now+finishedMs,seen);require(!running);

    // A driver who is gone before the window is not a dead end.
    start();step=Window;seen={};seen.duty=true;update(now,seen);update(now+tickMs,seen);require(step==EndStop);
    // Without a wheel there is no wheel lesson.
    step=GoOnDuty;actionWheel::draw=nullptr;finish(seen,PullOver);
    actionWheel::draw=[](const FlorinidaRadialPayload*){return 1;};

    // Nothing over the records, a conversation or a loading screen.
    step=PullOver;opened=true;menu=Page::MDT;require(!visible());menu=Page::Dialogue;require(!visible());menu=Page::Radio;require(visible());
    opened=false;officerAt.reset();require(!visible());officerAt=gps::Position{1,2,3};
    phoneRequested=true;require(!visible());phoneRequested=false;

    // The row that stops and starts it: last on the duty page and in Dispatch settings.
    state=State::Off;signIn=SignIn::Station;unit=nullptr;toggle(Page::Radio);
    const auto last=[]{selected=choices(state).size()-1;return std::wstring_view(choices(state)[selected].label);};
    require(last()==L"Skip the tutorial");activate();
    require(!running && GetPrivateProfileIntW(L"Tutorial",L"Done",0,file)==1 && last()==L"Start the tutorial");
    activate();require(running && step==OpenRadio && GetPrivateProfileIntW(L"Tutorial",L"Done",9,file)==0);
    state=State::Available;unit=&patrolAudio::callsigns[0];changePage(Page::Dispatch);
    require(last()==L"Skip the tutorial");activate();require(!running && menu==Page::Dispatch);

    if(cardPreview){fclose(cardPreview);cardPreview=nullptr;}
    closeRadio();releaseHold();DeleteFileW(file);
    settingsPath=oldPath;state=oldState;unit=oldUnit;officerAt=oldAt;signIn=oldSign;keys=oldKeys;chords=oldChords;testClient=oldClient;
    actionWheel::draw=oldDraw;shapeDraw=nullptr;padInUse=false;positionNote.clear();selected=0;
    puts("Tutorial: each card ends by doing it, names the button in use, yields to calls, skips, replays, and saves once.");
}
