// "Keep control (hold)": a resisting subject gives a warning first. Held for holdMs in the first part of the struggle, by the
// game's own prompt, F or a controller button, the ordinary arrest runs instead of the breakout. Script fiber only.
struct KeepControl {
    static constexpr ULONGLONG holdMs=600;
    static constexpr unsigned padButtons=XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_X|XINPUT_GAMEPAD_Y|
        XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_RIGHT_SHOULDER;
    HeldPad pad;
    unsigned (*keys)()=FocusActions::readInput;
    bool open=false,keyBefore=false; // keyBefore: F still down from before the warning
    ULONGLONG since=0;
    static bool offered(Ped me,ULONGLONG now){
        if(officer!=me || stage!=Custody::Arresting || !exists(me) || !exists(suspect) || !closeTo(me,suspect,2.5f))return false;
        if(tackle.step!=Tackle::Step::None)return tackle.step==Tackle::Step::Cuffing && tackle.resists;
        const auto* escape=CustodyClips::breakoutFor(resistance.variant);
        if(!escape || resistance.escaped)return false;
        if(custodyClips.dict!=CustodyClips::pair)return lowerHandsUntil!=0;
        // Not in the last two fifths of the breakout: they are already pulling free.
        return !custodyClips.first || now+ULONGLONG(escape->ms)*2/5<custodyClips.finish;
    }
    void win(Ped me,ULONGLONG now){
        if(tackle.step!=Tackle::Step::None){
            tackle.resists=false;tackle.finish-=Tackle::cuffSkipMs; // as if the roll had gone the officer's way
        }else{
            const bool playing=custodyClips.dict==CustodyClips::pair;
            custodyClips.breakout=0; // release() would count the played part as an escape
            custodyClips.release();resistance.clear();
            if(playing)requestArrest(me,suspect,now); // still waiting for hands down: monitor() requests it
        }
        fleetSample("Custody / control kept / arrest goes on");
        report(L"You kept control. Cuffing them now.");
    }
    // shown: the native prompt itself reads as held.
    void tick(Ped me,ULONGLONG now,bool allowed,bool shown=false){
        if(!allowed || !offered(me,now)){open=false;since=0;return;}
        const unsigned in=keys();
        const bool key=(in&FocusActions::Foreground) && (in&FocusActions::FDown);
        pad.update(!open);
        if(!open){
            open=true;since=0;keyBefore=key;
            fleetSample("Custody / struggle / keep control offered");
            report(L"They are pulling away! Hold F, or A on a controller, to keep control.");
            return;
        }
        keyBefore=keyBefore && key;
        if(!(shown || (key && !keyBefore) || (pad.connected && (pad.fresh&padButtons)))){since=0;return;}
        if(!since)since=now;
        if(now-since<holdMs)return;
        open=false;since=0;
        win(me,now);
    }
} keepControl;
// The prompt held now, for the ring on screen: packed as action and part, stamped with its own time. Script fiber writes, radio reads.
std::atomic<uint32_t> heldPrompt{0};
std::atomic<ULONGLONG> heldPromptAt{0};
void publishHold(const KeepControl& control,const FocusActions& focus,const WorldInteraction& world,ULONGLONG now){
    const auto put=[&](Action a,ULONGLONG since,ULONGLONG whole){
        const auto part=since && now>since?(std::min)(now-since,whole)*1000/whole:0ull;
        heldPrompt=(uint32_t(a)<<16)|uint32_t(part);heldPromptAt=GetTickCount64();
    };
    if(control.open)put(Action::KeepControl,control.since,KeepControl::holdMs);
    else if(focus.searchSince && !focus.searchSent)put(Action::Search,focus.searchSince,FocusActions::searchHoldMs);
    else if(focus.releaseSince && !focus.releaseSent)put(Action::Release,focus.releaseSince,FocusActions::releaseHoldMs);
    else if(world.searchSince && !world.searchSent)put(world.shown.action,world.searchSince,WorldInteraction::searchHoldMs);
    else heldPromptAt=0;
}
