// 0.8.0 action wheel input. Included by radio.cpp after hud-menu.inc; radio thread only (the LL hooks run
// on this thread's message loop). Keyboard: a genuine press of [Keyboard] Radial shows the wheel while held,
// the mouse and arrows aim, release confirms, Esc cancels. Controller: a fresh [Controller] Radial chord on
// the connected sample opens, right stick or D-pad aims, releasing the chord confirms, B cancels. One D-pad button alone
// is held for the wheel and pressed twice for the radio: a tap stays the game's (D-pad Down only shows its HUD).
// Anything that blocks the wheel closes it without acting; reopening needs a fresh press.
struct WheelInput {
    bool open=false, pad=false;                   // open: this layer owns an open actionWheel
    bool pressed=false, released=false, cancel=false; // set by the keyboard hook, consumed by wheelTick
    bool k9=false;                                // keyboard K9 page switch, consumed by wheelTick
    UINT padPrev=0xFFFFu;                         // all held: a chord held at start or reconnect is never fresh
    UINT button=0;                                // the lone button of a gesture that is under way
    ULONGLONG since=0, tapped=0;                  // when it went down (0: up), and when its last tap ended
    UINT drain=0;                                 // navigation buttons still down from a closed pad wheel
};
static WheelInput wheel;
static constexpr ULONGLONG wheelHoldMs=180,doubleTapMs=350;
static bool padPartner=false; // the partner's lone button was pressed: tick() sends the order
static bool padRadio=false; // the radio's lone button was pressed twice: tick() opens it
// What wheelHold blocks (VH_BLOCK_PAD_NAV). Unblocked while still down, the game would see a new press.
static constexpr UINT wheelNav=XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_DOWN|
    XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_RIGHT;
// The buttons this close must drain. A keyboard wheel only carries on an earlier pad wheel's drain.
static UINT wheelDrain(UINT buttons) { return buttons&(wheel.pad?wheelNav:wheel.drain); }

static bool wheelAllowed() {
    return hud && actionWheel::draw && state!=State::Off && !opened && !ownsHold && !enteringNumber &&
        !editingRow && !editingControl && (!page || InterlockedCompareExchange(&page->open,0,0)==0);
}
// Ends this layer's ownership; the caller has already released or cancelled actionWheel.
static void wheelEnd(UINT buttons) {
    wheel.drain=wheelDrain(buttons);
    if(wheel.open && !wheel.drain) menuInput::wheelHold(0);
    if(wheel.pad) padDrain=true; // late-published D-pad or B presses from the wheel must not act
    wheel.open=wheel.pad=false;
}
// Focus loss or any abort: nothing confirms, pending hook events are dropped, the pad must read a release.
// buttons: the connected pad's, to drain. Focus loss passes none and frees the pad at once.
static void wheelAbort(UINT buttons=0) {
    actionWheel::cancel();
    const UINT drain=wheelDrain(buttons);
    if((wheel.open || wheel.drain) && !drain) menuInput::wheelHold(0);
    wheel=WheelInput{};
    wheel.drain=drain;
}
// The buttons that hold the wheel open do not aim it.
static void aimWheel(XINPUT_GAMEPAD pad) {
    pad.wButtons&=WORD(~chords[Radial]);
    actionWheel::update(wheel.pad?pad:XINPUT_GAMEPAD{});
}
static int wheelCapture(UINT vk,bool down) {
    const bool live=wheel.open || wheel.pressed;
    if(vk==VK_ESCAPE && (live || captured[vk])) {
        if(down && live) wheel.cancel=true;
        captured[vk]=down; // Esc never reaches the game's pause menu, press or paired release
        return 1;
    }
    const UINT key=keys[Radial];
    if(key && vk==key) {
        if(!down) {
            if(!captured[vk]) return -1;
            captured[vk]=false; wheel.released=true;
            if(panel) PostMessageW(panel,inputReady,0,0);
            return 1;
        }
        if(captured[vk]) return 1; // auto-repeat while held
        // Genuine presses only: not a repeat of a key held while blocked, not a modifier chord.
        if((GetAsyncKeyState(int(vk))&0x8000) || (GetAsyncKeyState(VK_MENU)&0x8000) || (GetAsyncKeyState(VK_CONTROL)&0x8000) ||
           !gameFocused() || !wheelAllowed()) return -1;
        captured[vk]=true; wheel.pressed=true;
        if(panel) PostMessageW(panel,inputReady,0,0);
        return 1;
    }
    // K9 page switch (J when K opens the wheel): one switch per press on a shown keyboard wheel; repeats and
    // the paired release are taken too, so the game never sees them.
    if(key && vk==actionWheel::k9Key(key) && ((live && !wheel.pad) || captured[vk])) {
        if(down && !captured[vk] && wheel.open && !wheel.pad) {
            wheel.k9=true;
            if(panel) PostMessageW(panel,inputReady,0,0);
        }
        captured[vk]=down;
        return 1;
    }
    if(!live || captured[vk]) return -1; // a press taken before the wheel keeps its paired release
    // Open wheel: movement, arrows (aim) and every other key reach the game untouched, with no FFR
    // shortcut, phone latch or Talk behind them.
    return 0;
}
// Lone buttons of [Controller] Radial and Toggle. True: held long enough for the wheel.
static bool loneTick(const menuInput::PadSample& s,UINT buttons,UINT before,ULONGLONG now) {
    const UINT hold=lone(chords[Radial])?chords[Radial]:0u, twice=lone(chords[Toggle])?chords[Toggle]:0u;
    const auto drop=[]{wheel.button=0;wheel.since=wheel.tapped=0;};
    // The game's phone is browsed with the same button, and an open menu owns it.
    if(!s.connected || !(hold|twice) || wheel.open || opened || ownsHold || phoneRequested || editingRow || editingControl || enteringNumber ||
       (page && InterlockedCompareExchange(&page->open,0,0))) {drop();return false;}
    const UINT now1=buttons&padValid, fresh=now1&~before;
    if(wheel.since) {
        if(!now1) {wheel.tapped=now-wheel.since<=doubleTapMs?now:0;wheel.since=0;return false;}
        if(now1!=wheel.button) {drop();return false;} // a combination of the game's
    }else if(fresh && (now1==hold || now1==twice)) {
        const bool again=now1==twice && wheel.button==now1 && wheel.tapped && now-wheel.tapped<=doubleTapMs;
        drop();
        if(again) {padRadio=true;return false;}
        wheel.button=now1;wheel.since=now;
    }else {
        if(now1) drop();
        return false;
    }
    if(wheel.button!=hold || !wheelAllowed()) return false;
    const bool ripe=now-wheel.since>=wheelHoldMs;
    // The game has its own use for holding it, but with a scope up a tap still zooms.
    if(ripe || s.pad.bLeftTrigger<=60) {wheel.drain|=wheel.button&wheelNav;menuInput::wheelHold(now);}
    if(ripe) drop();
    return ripe;
}
// The lone button of [Controller] QuickPartner. The game uses D-pad Right for its own companion, so it is taken from the
// game only on foot with a partner on duty, pressed alone and fresh, and until it is let go.
static void partnerPad(const menuInput::PadSample& s,UINT buttons,UINT before,ULONGLONG now) {
    const UINT own=lone(chords[QuickPartner])?chords[QuickPartner]:0u;
    if(!s.connected || !own || (buttons&padValid)!=own || (before&own) || wheel.open || phoneRequested ||
       !partnerAllowed() || !patrol::playerOnFoot()) return;
    padPartner=true;
    wheel.drain|=own&wheelNav;menuInput::wheelHold(now);
}
// Once per focused tick, before any other radio action. True: tick() takes no other action now.
static bool wheelTick(HWND game,const menuInput::PadSample& s,ULONGLONG now) {
    const UINT buttons=s.connected?s.pad.wButtons:0u, chord=chords[Radial];
    const bool chordHeld=chord && (buttons&chord)==chord;
    const bool ripe=loneTick(s,buttons,wheel.padPrev,now);
    partnerPad(s,buttons,wheel.padPrev,now);
    const bool chordFresh=lone(chord)?ripe:chordHeld && (wheel.padPrev&chord)!=chord;
    const bool cancelPad=(buttons&XINPUT_GAMEPAD_B) && !(wheel.padPrev&XINPUT_GAMEPAD_B);
    const UINT k9Button=actionWheel::k9Button(chord);
    const bool k9Pad=k9Button && (buttons&k9Button) && !(wheel.padPrev&k9Button);
    wheel.padPrev=s.connected?buttons:0xFFFFu;
    if(wheel.drain) {
        wheel.drain&=buttons; // let go, or the pad is gone
        if(wheel.drain) menuInput::wheelHold(now);
        else if(!wheel.open) menuInput::wheelHold(0);
    }
    const bool keyPress=std::exchange(wheel.pressed,false), keyRelease=std::exchange(wheel.released,false),
               escape=std::exchange(wheel.cancel,false), k9Key=std::exchange(wheel.k9,false);
    if(wheel.open) {
        // Renderer refusal, menu, duty, other trainer menu, Esc, B, a stale or missing pad: close, act on nothing.
        if(!actionWheel::active() || !wheelAllowed() || escape || (wheel.pad && (!s.connected || cancelPad))) {
            wheelAbort(buttons); wheel.padPrev=s.connected?buttons:0xFFFFu;
            return true;
        }
        if(wheel.pad?!chordHeld:keyRelease) {
            wheelEnd(buttons);
            Ped prisoner{};
            const wchar_t* refused=nullptr;
            patrol::FieldHint talk{};
            if(actionWheel::release(&prisoner,&refused,&talk)) { if(!opened) toggle(Page::MDT); if(opened) changePage(Page::MDT); }
            else if(prisoner.valid()) terminal::beginBooking(patrol::Action::Book,prisoner);
            else if(talk.ped.valid()) openConversation(talk.ped,"Dialogue / action wheel");
            else if(refused) { // never a silent release: these picks do not reach patrol::result()
                inform(refused);
                char line[160]; sprintf_s(line,"Action wheel / refused / %ls",refused); record(line);
            }
            return true;
        }
        if(wheel.pad?k9Pad:k9Key) actionWheel::nextPage();
        menuInput::wheelHold(now);
        aimWheel(s.pad);
        return true;
    }
    // A press and release between two ticks is a tap: never an action.
    if((!keyPress && !chordFresh) || (keyPress && keyRelease) || escape || !wheelAllowed()) return keyPress;
    actionWheel::switchHint=keyPress?actionWheel::k9KeyLabel(actionWheel::k9Key(keys[Radial])):actionWheel::k9ButtonLabel(k9Button);
    if(!actionWheel::begin(game,!keyPress)) return true; // nothing to show in this situation
    phoneRequested=false; // like Tackle, a deliberate wheel press ends a stale phone latch
    wheel.open=true; wheel.pad=!keyPress;
    menuInput::wheelHold(now);
    aimWheel(s.pad);
    return true;
}
