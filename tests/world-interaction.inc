void exerciseWorldInteraction() {
    using W=patrol::WorldInteraction;
    static bool live,buttonDown,granted,despawned;
    static int sequence,removed;
    static Entity anchor;
    static Vector3 placedAt;
    static std::string caption;
    const auto original=vh::runtime.call;
    vh::runtime.call=[]()->uint64_t* {
        std::fill(std::begin(ret),std::end(ret),0);
        if(current==0xD1F0E9882BD42914ull){ret[0]=!despawned;return ret;}
        if(current==W::create) {
            expect(!live && args.size()==11 && args[0]==0x86466347u && !args[8] && !args[10]);
            std::memcpy(&placedAt,&args[1],sizeof placedAt);
            anchor={args[3],args[4]}; live=true; granted=false; caption.clear();ret[0]=++sequence;
        } else {
            expect(int(args[0])==sequence);
            if(current==W::valid)ret[0]=live;
            else if(current==W::completed){expect(granted);ret[0]=buttonDown;}
            else if(current==W::grant){expect(live && !caption.empty());granted=true;}
            else if(current==W::remove){expect(live);live=false;++removed;}
            else expect(false);
        }
        return ret;
    };
    auto label=[](int id,const char* text){expect(id==sequence && live && !granted);caption=text;return true;};
    const patrol::FieldHint driver{patrol::Action::AskID,civilian,car,L"Driver",7,true};
    const patrol::FieldHint tow{patrol::Action::MarkTowVehicle,{},car,L"Tow",7,true};
    W prompt;
    expect(!prompt.poll(driver,1000,label) && anchor==civilian && caption=="Request ID" && caption.find('|')==std::string::npos);
    buttonDown=true;
    auto pressed=prompt.poll(driver,1010,label);
    expect(pressed && W::same(*pressed,driver) && !prompt.poll(driver,1020,label));
    buttonDown=false;
    expect(!prompt.poll(tow,1700,label) && removed==1 && live && anchor==car && caption=="Mark for tow (hold)");
    // A press meant for the prompt that was there a moment ago is not for this one.
    buttonDown=true;
    expect(!prompt.poll(tow,1710,label) && !prompt.poll(tow,1715+W::searchHoldMs,label));
    buttonDown=false;expect(!prompt.poll(tow,2540,label));
    // A car is marked by holding: a tap at its door gets in, as always.
    buttonDown=true;expect(!prompt.poll(tow,2560,label));buttonDown=false;expect(!prompt.poll(tow,2600,label));
    buttonDown=true;expect(!prompt.poll(tow,2620,label));
    pressed=prompt.poll(tow,2620+W::searchHoldMs,label);
    expect(pressed && W::same(*pressed,tow) && !prompt.poll(tow,3500,label));
    expect(!prompt.poll({},3510,label) && removed==2 && !live);
    buttonDown=false;
    prompt.poll(driver,4400,label);live=false; // a save reload invalidated the script-owned interaction
    prompt.poll(driver,4450,label);expect(!live && sequence==3);
    prompt.poll(driver,4900,label);expect(sequence==4 && live && removed==2);
    prompt.clear();
    prompt.poll(driver,5600,[](int,const char*){return false;});
    expect(!live && !prompt.id && !granted);
    prompt.poll(driver,11000,label);
    expect(live);
    buttonDown=true;despawned=true;
    expect(!prompt.poll(driver,11010,label) && !live);
    expect(!prompt.poll(tow,13000,label) && !live);
    buttonDown=despawned=false;
    // F held through the driver's Request ID never marks a car when the prompt moves to it.
    {
        static bool fKey;
        W carry;carry.fDown=[]()->bool{return fKey;};
        fKey=false;
        expect(!carry.poll(driver,20000,label) && live);
        fKey=buttonDown=true;pressed=carry.poll(driver,20100,label);
        expect(pressed && W::same(*pressed,driver));
        expect(!carry.poll(tow,20200,label) && !live && !carry.poll(tow,20600,label) && live && caption=="Mark for tow (hold)");
        expect(!carry.poll(tow,20650,label) && !carry.poll(tow,21200,label));                  // was: marked at 20650
        fKey=buttonDown=false;expect(!carry.poll(tow,21300,label));
        fKey=buttonDown=true;expect(!carry.poll(tow,21350,label));pressed=carry.poll(tow,21350+W::searchHoldMs,label);
        expect(pressed && W::same(*pressed,tow));
        carry.clear();fKey=buttonDown=false;
    }
    // The same with a controller button: F is up the whole time.
    {
        static menuInput::PadSample padNow;
        const auto holdPad=[&](unsigned buttons){padNow.connected=true;padNow.pad.wButtons=WORD(buttons);};
        W stick;stick.fDown=[]()->bool{return false;};
        stick.pad.read=[]()->menuInput::PadSample{return padNow;};
        holdPad(0);
        expect(!stick.poll(driver,22000,label) && live);
        holdPad(XINPUT_GAMEPAD_X);buttonDown=true;pressed=stick.poll(driver,22100,label);
        expect(pressed && W::same(*pressed,driver));
        expect(!stick.poll(tow,22200,label) && !live && !stick.poll(tow,22600,label) && live && caption=="Mark for tow (hold)");
        expect(!stick.poll(tow,22650,label) && !stick.poll(tow,23200,label));                  // was: marked at 22650
        holdPad(0);buttonDown=false;expect(!stick.poll(tow,23300,label));
        holdPad(XINPUT_GAMEPAD_X);buttonDown=true;expect(!stick.poll(tow,23350,label));pressed=stick.poll(tow,23350+W::searchHoldMs,label);
        expect(pressed && W::same(*pressed,tow));
        stick.clear();padNow={};buttonDown=false;
    }
    // Walk-up prompts: the next step, on a person or at a place, through the same prompt and press rules.
    {
        using A=patrol::Action;
        W walk;ULONGLONG at=30000;
        const auto person=[](A action,uint64_t key=0){patrol::FieldHint h{action,civilian,{},L"Walk-up",7,true};h.key=key;h.walkUp=true;return h;};
        const auto place=[](A action,Vector3 spot,uint64_t key=0){patrol::FieldHint h{action,{},{},L"Walk-up",7,true};h.key=key;h.walkUp=h.placed=true;h.at=spot;return h;};
        const auto shows=[&](const patrol::FieldHint& h){buttonDown=false;walk.poll(h,at+=1100,label);walk.poll(h,at+=1100,label);return live?caption:std::string();};
        expect(shows(person(A::Cuff))=="Cuff" && anchor==civilian && !placedAt.x && !placedAt.y && !placedAt.z);
        expect(shows(person(A::Drag))=="Escort" && shows(person(A::Book))=="Book at jail intake");
        expect(shows(person(A::Seat,0))=="Seat in front passenger seat" && shows(person(A::Seat,1))=="Seat in rear left" && shows(person(A::Seat,2))=="Seat in rear right");
        expect(shows(place(A::Photograph,{5,6,7,0}))=="Photograph evidence" && !anchor.valid() && placedAt.x==5.f && placedAt.y==6.f && placedAt.z==7.f);
        expect(shows(place(A::CollectEvidence,{5,6,7,0}))=="Collect evidence" && shows(place(A::TakeBags,{5,6,7,0}))=="Take evidence bags" && shows(place(A::TakeBags,{5,6,7,0},1))=="Store evidence");
        expect(shows(place(A::StationPoint,{5,6,7,0},patrol::Duty))=="Go on duty" && shows(place(A::StationPoint,{5,6,7,0},patrol::Armory))=="Armory" &&
               shows(place(A::StationPoint,{5,6,7,0},patrol::Locker))=="Locker" && shows(place(A::StationPoint,{5,6,7,0},patrol::MotorPool))=="Motor pool");
        // A spot measured a hand's width apart is the same prompt; another place is a new one.
        const int kept=sequence;walk.poll(place(A::StationPoint,{5.1f,6,7,0},patrol::MotorPool),at+=20,label);expect(sequence==kept && live);
        walk.poll(place(A::StationPoint,{9,6,7,0},patrol::MotorPool),at+=1100,label);expect(sequence==kept+1 && live);
        // One press acts once and carries what it was pressed on.
        buttonDown=true;pressed=walk.poll(place(A::StationPoint,{9,6,7,0},patrol::MotorPool),at+=20,label); // the same kind of prompt: at once
        expect(pressed && pressed->action==A::StationPoint && pressed->key==patrol::MotorPool && !walk.poll(place(A::StationPoint,{9,6,7,0},patrol::MotorPool),at+=20,label));
        // Freeze turned into the end of the stop under the thumb: that press ends nothing, and ending it takes a hold.
        {
            buttonDown=false;walk.clear();walk.poll(person(A::Freeze),at+=1100,label);walk.poll(person(A::Freeze),at+=400,label);
            const auto end=person(A::EndTrafficStop);
            walk.poll(end,at+=20,label);expect(live && caption=="End the stop (hold)");
            const auto cuffNow=person(A::Cuff);
            walk.poll(cuffNow,at+=400,label);expect(live && caption=="Cuff");
            buttonDown=true;expect(!walk.poll(cuffNow,at+=60,label) && !walk.poll(cuffNow,at+=600,label));
            buttonDown=false;walk.poll(cuffNow,at+=20,label);
            buttonDown=true;pressed=walk.poll(cuffNow,at+=20,label);expect(pressed && pressed->action==A::Cuff);
            // Once it stood there a moment, a press counts at once.
            buttonDown=false;walk.poll(end,at+=600,label);walk.poll(end,at+=600,label);
            buttonDown=true;expect(!walk.poll(end,at+=20,label));pressed=walk.poll(end,at+=W::searchHoldMs,label);
            expect(pressed && pressed->action==A::EndTrafficStop);
            buttonDown=false;walk.poll(end,at+=20,label);
        }
        expect(shows(place(A::CollectEvidence,{5,6,7,0},1))=="Get bags from your trunk first");
        // Searches have to be held, by the key or a controller button: a tap does nothing and a full hold searches once.
        expect(shows(person(A::Search))=="Search (hold)" && shows(person(A::SearchVehicle))=="Search the car (hold)" &&
               shows(person(A::SearchVehicle,1))=="Search the trunk (hold)" && shows(person(A::SearchVehicle,2))=="Search without consent (hold)");
        {
            static bool heldKey;static menuInput::PadSample heldPad;
            heldKey=false;heldPad={};heldPad.connected=true;
            walk.fDown=[]()->bool{return heldKey;};walk.pad.read=[]()->menuInput::PadSample{return heldPad;};
            for(const auto& search:{person(A::Search),person(A::SearchVehicle,1)})for(int pad=0;pad<2;++pad){
                const auto hold=[&](bool on){buttonDown=on;if(pad)heldPad.pad.wButtons=WORD(on?XINPUT_GAMEPAD_X:0);else heldKey=on;};
                const auto step=[&](ULONGLONG later){return walk.poll(search,at+=later,label);};
                hold(false);walk.clear();step(1100);expect(live && !step(20));
                hold(true);expect(!step(20) && !step(300));hold(false);expect(!step(20));       // a tap
                hold(true);expect(!step(20) && !step(W::searchHoldMs-20));
                buttonDown=false;                                                                // the prompt may read completed for a moment only
                pressed=step(20);expect(pressed && pressed->action==search.action && pressed->key==search.key);
                expect(!step(300) && !step(1500));                                               // still held: once
                hold(false);step(20);hold(true);step(20);expect(bool(step(W::searchHoldMs)));
                walk.clear();step(1100);expect(live && !step(20) && !step(1500));                // held from before this prompt
                hold(false);step(20);hold(true);step(20);expect(bool(step(W::searchHoldMs)));
                hold(false);step(20);
            }
            walk.fDown=W::readF;walk.pad.read=patrol::HeldPad::readPad;
        }
        // An unmarked hint of the same action is not a walk-up prompt.
        auto plain=person(A::Cuff);plain.walkUp=false;expect(!walk.poll(plain,at+=1100,label) && !live);
        walk.clear();buttonDown=false;
    }
    vh::runtime.call=original;
    puts("Native driver and tow interactions: entity, caption, press edge, retarget, invalidation and cleanup passed.");
}
