// Controller buttons already down when a native row registered. The rows' controller inputs are unnamed,
// so any of them may be the one still holding completed(). A button pressed later is a fresh press.
// Unknown while the pad is away: whatever is down when it returns counts as held.
struct HeldPad {
    static menuInput::PadSample readPad(){return menuInput::sample(GetTickCount64());}
    menuInput::PadSample (*read)()=readPad;
    bool connected=false;
    unsigned before=0xFFFF,fresh=0;
    void update(bool firstRead){
        const auto sample=read();
        connected=sample.connected;
        if(!connected){before=0xFFFF;fresh=0;return;}
        const unsigned now=sample.pad.wButtons;
        before=firstRead?now:before&now;
        fresh=now&~before;
    }
    bool down()const{return connected && before!=0;}
    bool carried()const{return down() && !fresh;}
};
struct WorldInteraction {
    static constexpr uint64_t create=0x80354D9FD1E3C19Full, grant=0x1E2183CFA8476A5Bull,
        valid=0xBF3072E0CFFAE89Eull, completed=0xBBCAC00C33D6CC3Cull, remove=0x00F6E2618E1D85F7ull;
    // 0.7.0 Test #5 review 24-25 s: a merged "[H] Talk~n~Request ID" row vanished whenever Cuff
    // and Search filled the group. F stays Request ID; Talk is its own native row (focus-actions.inc
    // B45525E9 trial) and physical H stays the keyboard shortcut.
    static constexpr const char* talkLabel="Request ID";
    // A search takes a held button, on this prompt and on the focus rows: a stray press starts none.
    // So do a tow mark, whose key also opens car doors, and the end of a stop, which cannot be taken back.
    static constexpr ULONGLONG searchHoldMs=800;
    static bool holds(Action a){return a==Action::Search || a==Action::SearchVehicle || a==Action::MarkTowVehicle || a==Action::EndTrafficStop;}
    // A prompt that has just replaced another kind takes no press yet: that press was meant for the old one.
    static constexpr ULONGLONG settleMs=300;
    Action lastKind=Action::Release;
    ULONGLONG lastLive=0,shownAt=0;
    bool replaced=false;
    FieldHint shown{};
    int id=0;
    bool held=false;
    ULONGLONG retryAt=0,nextGrant=0;
    // F was already down when this prompt registered (it answered the previous one, or left a car).
    // completed() is a level, so that press must be released before this prompt acts.
    static bool readF(){return (GetAsyncKeyState('F')&0x8000)!=0;}
    bool (*fDown)()=readF;
    bool heldBefore=false;
    // The same for a controller press: padStale marks a completion that only earlier buttons can explain.
    HeldPad pad;
    bool padStale=false,seen=false;
    ULONGLONG searchSince=0;
    bool searchSent=false;
    static bool same(const FieldHint& a,const FieldHint& b) {
        return a.action==b.action && a.ped==b.ped && a.car==b.car && a.generation==b.generation && a.native==b.native &&
            a.anchorY==b.anchorY && a.anchorZ==b.anchorZ && a.key==b.key && a.walkUp==b.walkUp && a.placed==b.placed &&
            std::hypot(a.at.x-b.at.x,a.at.y-b.at.y,a.at.z-b.at.z)<.3f; // a parked car's measured spot may wobble
    }
    // Walk-up captions, or nullptr for an action that has no walk-up prompt.
    static const char* walkUpLabel(const FieldHint& h) {
        switch(h.action) {
        case Action::Cuff:return "Cuff";
        case Action::Drag:return "Escort";
        case Action::Search:return "Search (hold)";
        case Action::RequestEMS:return "Call EMS";
        case Action::AskID:return "Request passenger ID";
        case Action::PartnerCuff:return h.key?"Partner: cuff them":"Officer: cuff them"; // key: the player's own partner
        case Action::PartnerSearch:return h.key?"Partner: search them":"Officer: search them";
        case Action::PartnerWatch:return "Partner: watch prisoner";
        case Action::PartnerWait:return "Partner: wait here";
        case Action::PartnerFollow:return "Partner: follow me";
        case Action::PartnerCar:return "Partner: get in the car";
        case Action::PartnerSeat:return "Partner: put them in the car";
        case Action::PartnerChase:return "Partner: go after them";
        case Action::PartnerJoin:return "Ride with partner";
        case Action::PartnerTransport:return "Officer: take to jail";
        case Action::Seat:return h.key==0?"Seat in front passenger seat":h.key==1?"Seat in rear left":"Seat in rear right";
        case Action::Book:return "Book at jail intake";
        case Action::Freeze:return "Freeze";
        case Action::Unseat:return "Take prisoner out";
        case Action::KeepControl:return "Keep control (hold)";
        case Action::BreathTest:return "Breath test";
        case Action::ServeTicket:return "Hand over the ticket";
        case Action::DriverOut:return "Ask driver out";
        case Action::EndTrafficStop:return "End the stop (hold)";
        case Action::SearchVehicle:return h.key==2?"Search without consent (hold)":h.key==1?"Search the trunk (hold)":"Search the car (hold)";
        case Action::K9Stay:return "K9: stay";
        case Action::K9Recall:return "K9: follow";
        case Action::K9Enter:return "Load K9";
        case Action::K9Exit:return "Let K9 out";
        case Action::Photograph:return "Photograph evidence";
        case Action::CollectEvidence:return h.key?"Get bags from your trunk first":"Collect evidence";
        case Action::TakeBags:return h.key?"Store evidence":"Take evidence bags";
        case Action::StationPoint:return h.key==Duty?"Go on duty":h.key==Armory?"Armory":h.key==Locker?"Locker":h.key==MotorPool?"Motor pool":nullptr;
        default:return nullptr;
        }
    }
    void clear() {
        if(id && vh::invoke<bool>(valid,id)) vh::invoke<void>(remove,id);
        id=0; shown={}; held=false; heldBefore=false; padStale=seen=false; searchSince=0; searchSent=false;
    }
    std::optional<FieldHint> poll(FieldHint target,ULONGLONG now,bool (*label)(int,const char*)=promptLabel::set) {
        if(id){lastKind=shown.action;lastLive=now;}
        if(id && (!same(shown,target) || !vh::invoke<bool>(valid,id))) clear();
        const bool tow=target.action==Action::MarkTowVehicle;
        const char* text=target.walkUp?walkUpLabel(target):tow?"Mark for tow (hold)":target.action==Action::AskID?talkLabel:nullptr;
        if(!target.native || !text)return {};
        // The field snapshot can outlive the actor between script frames.
        // Never create, poll completion or re-grant on a vanished anchor.
        const Entity anchor=tow?target.car:target.ped;
        if(!target.placed && !exists(anchor)){clear();return {};}
        if(!id) {
            if(now<retryAt)return {};
            retryAt=now+300;
            // The definition is the game's single-press standalone interaction.
            // At a place it takes the world position, no entity, no offset and no offset flag.
            id=target.placed?vh::invoke<int>(create,0x86466347u,target.at,Entity{},Vector3{},FALSE,FALSE,0,FALSE):
                vh::invoke<int>(create,0x86466347u,Vector3{},anchor,Vector3{0,target.anchorY,tow?target.anchorZ:.35f,0},TRUE,FALSE,0,FALSE);
            if(!id){
                if(tow)fleetSample("Tow / native registration declined");
                retryAt=now+1000;return {};
            }
            if(!label(id,text)) {
                if(tow)fleetSample("Tow / native label unavailable");
                vh::invoke<void>(remove,id); id=0; retryAt=now+5000;return {};
            }
            vh::invoke<void>(grant,id);
            shown=target;nextGrant=now+500;heldBefore=fDown();pad.update(true);
            shownAt=now;replaced=lastLive && now-lastLive<1500 && lastKind!=target.action;
            if(tow)fleetSample("Tow / native interaction granted");
            else if(target.walkUp)fleetSample((std::string("Walk-up / shown / ")+text).c_str());
            return {};
        }
        const bool down=vh::invoke<bool>(completed,id);
        const bool key=fDown();
        pad.update(false);
        if(down && !seen && pad.carried() && (heldBefore || !key))padStale=true;
        if(down && !seen && replaced && now-shownAt<settleMs){
            if(pad.connected && pad.fresh && !key){pad.before|=pad.fresh;pad.fresh=0;padStale=true;}
            else heldBefore=true;
        }
        seen=down;
        const bool earlier=heldBefore || padStale;
        const bool released=earlier && !(heldBefore && key) && !(padStale && pad.down());
        // The engine may revoke a grant while a stock door prompt has priority.
        // Also re-grant to clear a completion that outlived an earlier press.
        if((!down || released) && now>=nextGrant){vh::invoke<void>(grant,id);nextGrant=now+500;}
        if(earlier){heldBefore=heldBefore && (down || key);padStale=padStale && down;return {};}
        if(holds(shown.action)){
            // Held: it still reads completed, or its own key or a fresh button is still down after it did.
            const bool on=down || (searchSince && (key || (pad.connected && pad.fresh)));
            if(!on){searchSince=0;searchSent=false;}
            else if(!searchSince)searchSince=now;
            else if(!searchSent && now-searchSince>=searchHoldMs){searchSent=true;retryAt=now+500;return shown;}
            return {};
        }
        const bool previouslyHeld=std::exchange(held,down);
        if(down && !previouslyHeld) {
            retryAt=now+500;
            return shown;
        }
        return {};
    }
};
