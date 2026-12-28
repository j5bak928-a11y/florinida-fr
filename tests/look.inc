// The new look: row icons, the buttons of whatever is in the player's hands, a highlight that slides, and pages that
// rise into place. Runs through the real paintMenu. With FFR_CARD_PREVIEW set, every scene is written to look-preview.tsv,
// which "hud-test replay" draws with the real renderer.
static int captureShape(uint32_t kind,uint32_t value,float x,float y,float w,float h,uint32_t rgba){
    cardCommands.push_back({"shape",x,y,w,h,0,rgba,int(kind),int(value),{}});
    return 1;
}
static size_t shapes(uint32_t kind,uint32_t value){
    return size_t(std::count_if(cardCommands.begin(),cardCommands.end(),[&](const CardCommand& c){
        return !strcmp(c.kind,"shape") && c.align==int(kind) && c.font==int(value);}));
}
static size_t shapesOf(uint32_t kind){
    return size_t(std::count_if(cardCommands.begin(),cardCommands.end(),[&](const CardCommand& c){return !strcmp(c.kind,"shape") && c.align==int(kind);}));
}
static float litRow(){ // top of the highlighted row
    for(const auto& c:cardCommands)if(!strcmp(c.kind,"shape") && c.align==int(FlorinidaShapeRound) && c.rgba==look::chosen)return c.y;
    return -1;
}
static void paintAtRest(const char* scene){ // after the highlight has arrived
    paintCards("moving");Sleep(DWORD(look::glideMs)+30);paintCards(scene);
}
static void exerciseLook(){
    const auto oldClient=testClient;const auto oldState=state;const auto* oldUnit=unit;const auto oldKeys=keys,oldChords=chords;
    const auto oldField=displayedField;const auto oldMask=targetMask;const auto oldSample=padSample;const auto oldUntil=noticeUntil;
    if(GetEnvironmentVariableW(L"FFR_CARD_PREVIEW",nullptr,0)>0)require(fopen_s(&cardPreview,"look-preview.tsv","w")==0 && cardPreview);
    closeRadio();releaseHold();phoneRequested=false;noticeUntil=0;displayedField={};targetMask=0;
    testClient={0,0,1920,1080};state=State::Available;unit=&patrolAudio::callsigns[0];
    shapeDraw=captureShape;padInUse=false;look::openedAt=0;look::cardsAt=0;

    // Every fixed row on every page says what it is with an icon.
    toggle(Page::Radio);require(opened);
    for(const Page each:{Page::Radio,Page::Patrol,Page::Requests,Page::Traffic,Page::Occupants,Page::Scene,Page::Custody,Page::K9,
            Page::Lighting,Page::Workshop,Page::Hotkeys,Page::Dispatch,Page::StationServices,Page::Tools}){
        menu=each;selected=0;
        const auto& rows=choices(state);
        for(size_t i=0;i<rows.size();++i)if(!look::rowIcon(rows[i],i))throw std::runtime_error("no icon on page "+std::to_string(int(each))+" row "+std::to_string(i+1));
    }

    // Keyboard: numbers for Alt, key caps in the footer, no pad buttons.
    menu=Page::Radio;selected=3;
    paintAtRest("radio-keyboard");
    require(cardTexts(cardCommands,L"Enter")==1 && cardTexts(cardCommands,L"Select")==1 && cardTexts(cardCommands,L"F3")==1 && cardTexts(cardCommands,L"4")==1);
    require(shapesOf(FlorinidaShapePad)==0 && shapesOf(FlorinidaShapeIcon)>=5 && shapes(FlorinidaShapeIcon,FlorinidaIconPullOver)==1);
    // Pad: its own buttons, and no keyboard numbers.
    padInUse=true;
    paintAtRest("radio-pad");
    require(shapes(FlorinidaShapePad,XINPUT_GAMEPAD_A)==1 && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_B)==1 && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_Y)==1);
    require(cardTexts(cardCommands,L"Enter")==0 && cardTexts(cardCommands,L"4")==0 && cardTexts(cardCommands,L"Traffic stop")==1);
    menu=Page::Custody;selected=1;paintAtRest("custody-pad");
    menu=Page::Lighting;selected=2;padInUse=false;paintAtRest("lighting-keyboard");require(cardTexts(cardCommands,L"F2")==1);
    // A renderer without the export: words and rectangles, nothing lost.
    padInUse=true;shapeDraw=nullptr;menu=Page::Radio;selected=3;
    paintCards("plain");
    require(shapesOf(FlorinidaShapePad)==0 && cardTexts(cardCommands,L"Enter")==0 && cardTexts(cardCommands,L"A")==1 && cardTexts(cardCommands,L"4")==0 && cardRects(cardCommands,look::chosen)==1);
    shapeDraw=captureShape;

    // The highlight slides from row to row and rests on the new one.
    selected=0;paintCards("slide-a");Sleep(DWORD(look::glideMs)+30);paintCards("slide-a");const float a=litRow();
    selected=1;paintCards("slide-b");const float leaving=litRow();
    Sleep(DWORD(look::glideMs)+30);paintCards("slide-c");const float b=litRow();
    require(a>0 && b>a+.02f && leaving<b-.005f && leaving>=a-.001f);
    // Opening: it starts lower and settles.
    look::openedAt=GetTickCount64();paintCards("rise");const float low=litRow();
    Sleep(DWORD(look::openMs)+30);paintCards("settled");
    require(low>litRow()+.01f && std::abs(litRow()-b)<1e-4f);

    // The computer has the same rows and the same buttons.
    closeRadio();releaseHold();look::openedAt=0;toggle(Page::MDT);
    if(opened){
        changePage(Page::MDT);chords[Up]=XINPUT_GAMEPAD_DPAD_UP;chords[Down]=XINPUT_GAMEPAD_DPAD_DOWN;
        padInUse=true;paintCards("mdt-pad");
        require(shapes(FlorinidaShapePad,XINPUT_GAMEPAD_A)==1 && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_B)==1 && cardTexts(cardCommands,L"Tab")==0);
        require(litRow()>0 && shapesOf(FlorinidaShapeIcon)>=5 && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_DOWN)==1);
        padInUse=false;paintCards("mdt-keyboard");
        require(shapesOf(FlorinidaShapePad)==0 && cardTexts(cardCommands,L"Tab")==1 && cardTexts(cardCommands,L"Enter")==1);
    }
    closeRadio();releaseHold();

    // Cards show the button that works for the input in use; an action without a pad button is on the wheel.
    keys[FieldAction]=VK_NUMPAD0;chords[FieldAction]=XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_A;
    displayedField={patrol::Action::TrafficStop,{14,1},{31,1},L"Pull over vehicle ahead",1};
    padInUse=true;paintCards("card-pad");
    require(shapes(FlorinidaShapePad,XINPUT_GAMEPAD_LEFT_SHOULDER)==1 && shapes(FlorinidaShapePad,XINPUT_GAMEPAD_A)==1 && cardTexts(cardCommands,L"Num 0")==0);
    padInUse=false;paintCards("card-keyboard");
    require(shapesOf(FlorinidaShapePad)==0 && cardTexts(cardCommands,L"Num 0")==1);
    chords[FieldAction]=0;chords[Radial]=XINPUT_GAMEPAD_DPAD_DOWN;padInUse=true;paintCards("card-on-wheel");
    require(shapes(FlorinidaShapePad,XINPUT_GAMEPAD_DPAD_DOWN)==1 && cardTexts(cardCommands,L"Num 0")==0);
    chords[Radial]=0;paintCards("card-unbound"); // no button for either: the key still works
    require(shapesOf(FlorinidaShapePad)==0 && cardTexts(cardCommands,L"Num 0")==1);
    // A held prompt fills a ring, over everything else on screen, and disappears with the press.
    {
        const auto dots=[](uint32_t c){return cardRects(cardCommands,c);};
        displayedField={};paintCards("no-hold");require(dots(look::ringLit)==0 && dots(look::ringTrack)==0);
        patrol::mockHold={patrol::Action::Search,.5f,true};paintCards("hold-half");
        require(dots(look::ringLit)==look::ringDots/2 && dots(look::ringTrack)==look::ringDots-look::ringDots/2 && cardTexts(cardCommands,L"SEARCH")==1);
        for(const auto& c:cardCommands)if(c.rgba==look::ringLit)require(c.x>.4f && c.x<.6f && c.y>.6f && c.y<.85f);
        patrol::mockHold={patrol::Action::KeepControl,0.f,true};paintCards("hold-offered");
        require(dots(look::ringLit)==0 && dots(look::ringTrack)==look::ringDots && cardTexts(cardCommands,L"KEEP CONTROL")==1);
        displayedField={patrol::Action::TrafficStop,{14,1},{31,1},L"Pull over vehicle ahead",1};
        patrol::mockHold={patrol::Action::Release,1.f,true};paintCards("hold-over-card");require(dots(look::ringLit)==look::ringDots);
        patrol::mockHold={};
    }
    displayedField={};targetMask=patrol::BookPrompt;keys[Freeze]=0;padInUse=false;paintCards("card-dpad");
    require(shapesOf(FlorinidaShapePad)==0); // bare D-pad Left is the game's radio
    targetMask=0;

    // Whatever was used last decides. A resting stick is not use, and neither is a pad that left.
    menuInput::PadSample pad{true,{}};
    padInUse=false;notePad(pad);require(!padInUse);
    pad.pad.sThumbLX=4000;notePad(pad);require(!padInUse);
    pad.pad.sThumbLX=-30000;notePad(pad);require(padInUse);
    KBDLLHOOKSTRUCT press{};press.vkCode=VK_F13;press.flags=LLKHF_INJECTED;
    keyInput(HC_ACTION,WM_KEYDOWN,reinterpret_cast<LPARAM>(&press));require(padInUse);
    press.flags=0;keyInput(HC_ACTION,WM_KEYDOWN,reinterpret_cast<LPARAM>(&press));require(!padInUse);
    pad.pad={};pad.pad.wButtons=XINPUT_GAMEPAD_A;notePad(pad);require(padInUse);
    notePad({});require(!padInUse);

    if(cardPreview){fclose(cardPreview);cardPreview=nullptr;}
    shapeDraw=nullptr;padInUse=false;padSample=oldSample;look::openedAt=look::cardsAt=0;
    testClient=oldClient;state=oldState;unit=oldUnit;keys=oldKeys;chords=oldChords;displayedField=oldField;targetMask=oldMask;noticeUntil=oldUntil;
    menu=Page::Radio;selected=0;positionNote.clear();
    puts("Look: row icons, pad and keyboard buttons by last use, sliding highlight, rising pages, plain fallback.");
}
