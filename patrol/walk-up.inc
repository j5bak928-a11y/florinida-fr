// Walk-up prompts: the next step with our own people, evidence or a station point, as the game's own single-press
// prompt and without aiming. Aiming brings the full focus list instead (focus-actions.inc), and a stranger still
// needs aim. One WorldInteraction shows them together with the licence and tow prompts, so never two at once.
Ped frozenInReach(Ped me){
    Ped best{};
    float range=2.5f;
    const auto consider=[&](Ped p){
        if(!eligible(me,p,2.5f,TargetUse::Cuff))return;
        const float gap=distance(position(me),position(p));
        if(gap<=range){best=p;range=gap;}
    };
    if(stage==Custody::Stopped && officer==me)consider(suspect);
    if(canSelectFrozen(me))for(const auto& order:otherStops)if(order.owner==me)consider(order.person);
    return best;
}
// A suspect of ours nobody holds yet, in front of the officer: who broke free, someone ordered out of the stopped car or
// the subject of the call. Freeze needs no aim for them. Anyone else could be a bystander.
Ped looseInReach(Ped me){
    constexpr float reach=4.f;
    if(!exists(me) || !IS_PED_ON_FOOT(me))return {};
    const auto here=position(me),ahead=k9op::ahead(me);
    Ped best{};
    float range=reach;
    const auto consider=[&](Ped p,TargetUse use){
        if(!p.valid() || !eligible(me,p,reach,use))return;
        const auto at=position(p);
        const float gap=distance(here,at);
        if(gap>range || (at.x-here.x)*ahead.x+(at.y-here.y)*ahead.y<gap*.6f || !HAS_ENTITY_CLEAR_LOS_TO_ENTITY(me,p,TRUE,FALSE))return;
        best=p;range=gap;
    };
    if(stage==Custody::Fled && officer==me)consider(suspect,TargetUse::FreezeCommand);
    for(const auto p:trafficStop.orderedOut)consider(p,TargetUse::NewFreeze);
    for(size_t i=0;i<incidentPeds.size();++i)if(!releasedFromStop[i])consider(incidentPeds[i],TargetUse::NewFreeze);
    return best;
}
// The officer stands at this seated prisoner's own door: their side, level with their seat. The other doors stay the game's.
bool atPrisonerDoor(Ped me,Ped p,Vehicle car,int seat){
    if(!exists(p) || IS_ENTITY_DEAD(p) || !exists(car) || !closeTo(me,car,6.f) || GET_ENTITY_SPEED(car)>1.f || GET_PED_IN_VEHICLE_SEAT(car,seat)!=p)return false;
    const auto at=GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car,position(me)),in=GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car,position(p));
    const float side=seat==1?-1.f:seat==0 || seat==2?1.f:in.x<0.f?-1.f:1.f;
    return at.x*side>.6f && std::abs(at.x-in.x)<2.f && std::abs(at.y-in.y)<.75f && std::abs(at.z-in.z)<2.f;
}
struct SeatedPrisoner { Ped person{}; Vehicle car{}; };
SeatedPrisoner prisonerAtDoor(Ped me){
    if(!exists(me) || !IS_PED_ON_FOOT(me))return {};
    if(stage==Custody::Seated && officer==me && !seatRetryDeadline && atPrisonerDoor(me,suspect,transport,prisonerSeat))return {suspect,transport};
    if(canSelectFrozen(me))for(const auto& prior:waitingPrisoners)
        if(prior.owner==me && prior.car.valid() && atPrisonerDoor(me,prior.person,prior.car,prior.seat))return {prior.person,prior.car};
    return {};
}
// Out of the car again, still cuffed and in custody. The standing hold waits until they are outside (holdAfterSeat).
std::wstring unseatPrisoner(Ped me,Ped wanted){
    const auto found=prisonerAtDoor(me);
    if(!found.person.valid() || found.person!=wanted)return L"Stand at the prisoner's door.";
    if(found.person!=suspect && !selectPrisoner(found.person,me))return L"Finish the current handoff first.";
    TASK_LEAVE_VEHICLE(suspect,found.car,0,{},0,0);
    forgetPrisonerSeat();
    stage=Custody::Cuffed;cuffedHold=holdAfterSeat(suspect,GetTickCount64());
    fleetSample("Custody / prisoner taken out of the car");
    return L"Prisoner getting out. Stay with them.";
}
struct StationSpot { Site opens=SiteCount; Vector3 at{}; };
std::optional<StationSpot> stationSpot(Vector3 here,bool duty){
    std::optional<Site> found;
    if(ownPoints())found=deskPoint({here.x,here.y,here.z},duty);
    else{ // Key Lento: no duty point of its own, so its working points start the shift
        float range=2.5f;
        for(const auto site:{MotorPool,Locker,Armory}){
            const auto& s=sites[site];
            const float gap=distance(here,{s.p.x,s.p.y,s.p.z,0});
            if(s.set && gap<=range){found=site;range=gap;}
        }
    }
    if(!found || *found==Workshop)return {}; // a car stands there: the radio key opens it
    const auto& p=sites[*found].p;
    return StationSpot{duty?*found:Duty,{p.x,p.y,p.z+.35f,0}};
}
// The stopped car, by where the officer stands. At the driver's window the papers first (the licence keeps its own prompt),
// then the test or the ticket, then the end. One step behind the window the driver's door, on the far side the cabin and
// behind the car the trunk. Action::Release: nothing here.
FieldHint stopPrompt(Ped me,unsigned generation){
    const auto make=[&](Action action,Vehicle car,uint64_t key=0){
        FieldHint h{action,{},car,L"Walk-up",generation,true};
        h.walkUp=true;h.key=key;return h;
    };
    const auto size=[](Vehicle car,Vector3& lo,Vector3& hi){
        if(!RecoveryUnit::dimensions(car,lo,hi)){lo={-.9f,-2.3f,-.7f,0};hi={.9f,2.3f,.7f,0};}
    };
    const auto at=[](FieldHint h,Vector3 local){
        h.placed=true;h.at=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(h.car,local);return h;
    };
    if(ticketDesk.within(me)){auto h=make(Action::ServeTicket,trafficStop.vehicle);h.ped=ticketDesk.order.driver;return h;}
    // The back of the stopped car, of one its driver left behind and of the call's car.
    for(const auto car:{trafficStop.vehicle,evidenceDesk.stopCar,incidentVehicle}){
        if(!car.valid() || (car==trafficStop.vehicle && !trafficStop.canInspectVehicle(me)) || !EvidenceDesk::atRear(me,car))continue;
        if(MdcScreen::policeCar(car) || GET_ENTITY_SPEED(car)>1.f || evidenceDesk.before(car,evidence::Trunk))continue;
        Vector3 lo{},hi{};size(car,lo,hi);
        const auto driver=car==trafficStop.vehicle?trafficStop.driver:evidenceDesk.stopDriver;
        return at(make(Action::SearchVehicle,car,evidenceDesk.refusedSearch(car,driver)?2:1),{0,lo.y+.1f,lo.z+(hi.z-lo.z)*.6f,0});
    }
    const auto car=trafficStop.vehicle;const auto driver=trafficStop.driver;
    if(!trafficStop.canInspectVehicle(me) || !exists(driver) || ticketDesk.asked || breathTests.busy(GetTickCount64()))return {};
    Vector3 lo{},hi{};size(car,lo,hi);
    const auto here=GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car,position(me));
    if(here.y<lo.y+.35f || here.y>hi.y || std::abs(here.x)>hi.x+1.2f)return {};
    const bool seated=GET_PED_IN_VEHICLE_SEAT(car,-1)==driver;
    const auto seat=GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car,position(driver));
    const float side=seated && seat.x>0.f?1.f:-1.f;
    const auto withDriver=[&](FieldHint h){h.ped=driver;return h;};
    if(seated && here.x*side>0.f){
        const float back=seat.y-here.y;
        if(back>=.75f && back<2.2f)return at(withDriver(make(Action::DriverOut,car)),{side*hi.x,seat.y-1.1f,.2f,0});
        if(!besideDriverWindow(me,driver,car) || !stopSeen.licence(driver))return {};
        const bool blown=stopSeen.blown==driver,ticketed=stopSeen.ticketed==driver;
        if((blown && stopSeen.bac>=8) || (ticketed && stopSeen.refused))return withDriver(make(Action::DriverOut,car));
        return withDriver(make(blown || ticketed?Action::EndTrafficStop:Action::BreathTest,car));
    }
    const float mine=here.x>0.f?1.f:-1.f;
    if(!evidenceDesk.before(car,evidence::Cabin))
        return at(withDriver(make(Action::SearchVehicle,car,evidenceDesk.refusedSearch(car,driver)?2:0)),{mine*hi.x,.1f,.2f,0});
    if(!seated && here.x*side>0.f && stage==Custody::None && otherStops.empty())
        return at(withDriver(make(Action::EndTrafficStop,car)),{mine*hi.x,.1f,.2f,0});
    return {};
}
// Standing still and turned to somebody of our own beside the officer.
bool turnedTo(Ped me,Ped who){
    const auto from=position(me),to=position(who),ahead=k9op::ahead(me);
    return GET_ENTITY_SPEED(me)<=.3f && (to.x-from.x)*ahead.x+(to.y-from.y)*ahead.y>=distance(from,to)*.7f;
}
// The partner's next order, while the officer is turned to them: they are always near, so being close is not enough.
FieldHint partnerPrompt(Ped me,unsigned generation,bool aimedAt){
    if(!partnerUnit.ready() || !closeTo(me,partnerUnit.ped,aimedAt?7.f:PartnerUnit::reach) || (!aimedAt && !turnedTo(me,partnerUnit.ped)))return {};
    FieldHint h{Action::Release,partnerUnit.ped,{},L"Walk-up",generation,true};
    h.walkUp=true;h.key=1;
    const auto next=responders.nextFor(me);
    if(next!=Action::Release)h.action=next;
    else if(officer==me && stage==Custody::Cuffed && partnerUnit.mode!=PartnerUnit::Mode::Watch && closeTo(me,suspect,40.f))h.action=Action::PartnerWatch;
    else h.action=partnerUnit.mode==PartnerUnit::Mode::Follow?Action::PartnerWait:Action::PartnerFollow;
    return h;
}
// The K9's next order: in and out at the rear half of the patrol car, stay and follow when the officer turns to it.
FieldHint k9Prompt(Ped me,unsigned generation,bool aimedAt){
    if(!k9.dog.valid() || k9.leaving || k9.handler!=me || k9.hunt.target.valid())return {};
    FieldHint h{Action::Release,k9.dog,{},L"Walk-up",generation,true};
    h.walkUp=true;h.key=k9.serial;
    const bool aboard=k9.ride.aboard();
    const auto car=aboard?k9.ride.unit:k9.ride.last.valid()?k9.ride.last:lastFleetCar;
    if(!aimedAt && car.valid() && exists(car) && closeTo(me,car,6.f) && GET_ENTITY_SPEED(car)<=1.f && (aboard || k9.dogOnFoot)){
        Vector3 lo{},hi{};
        if(!RecoveryUnit::dimensions(car,lo,hi)){lo={-.9f,-2.3f,-.7f,0};hi={.9f,2.3f,.7f,0};}
        const auto here=GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(car,position(me));
        const bool behind=here.y<lo.y+.35f && here.y>lo.y-1.6f && std::abs(here.x)<hi.x+.5f;
        const bool rearDoor=here.y>=lo.y+.35f && here.y<-.35f && std::abs(here.x)>hi.x*.6f && std::abs(here.x)<hi.x+1.1f;
        if(!behind && !rearDoor)return {}; // F at a front door gets in
        h.action=aboard?Action::K9Exit:Action::K9Enter;h.car=car;h.placed=true;
        h.at=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car,behind?Vector3{0,lo.y+.1f,lo.z+(hi.z-lo.z)*.6f,0}:Vector3{here.x>0.f?hi.x:-hi.x,-.9f,.2f,0});
        return h;
    }
    if(aboard || !k9.dogOnFoot || !closeTo(me,k9.dog,aimedAt?7.f:2.2f))return {};
    if(!aimedAt && !turnedTo(me,k9.dog))return {};
    h.action=k9.mode==K9Unit::Mode::Follow?Action::K9Stay:Action::K9Recall;
    return h;
}
// Script fiber only. Action::Release: nothing to offer here.
FieldHint walkUpTarget(Ped me,unsigned generation,bool duty){
    if(!exists(me) || IS_PED_DEAD_OR_DYING(me,FALSE) || !IS_PED_ON_FOOT(me) || GET_VEHICLE_PED_IS_USING(me,FALSE).valid())return {};
    const auto person=[&](Action action,Ped p){
        FieldHint h{action,p,{},L"Walk-up",generation,true};
        h.walkUp=true;return h;
    };
    const auto place=[&](Action action,Vector3 at,uint64_t key=0){
        FieldHint h{action,{},{},L"Walk-up",generation,true};
        h.walkUp=h.placed=true;h.at=at;h.key=key;return h;
    };
    if(duty){
        if(keepControl.open)return person(Action::KeepControl,suspect);
        if(stage==Custody::Arresting || tackle.step!=Tackle::Step::None || resistance.variant)return {};
        const auto next=responders.nextOrder(me);
        const auto focus=fieldTarget();
        // At the jail the booking comes first, also while looking at the car or at the prisoner in it.
        if(!focus.valid() || !IS_ENTITY_A_PED(focus) || focus==suspect || waitingFor(focus)){
            const auto here=contextFor(me,focus.valid() && IS_ENTITY_A_PED(focus)?focus:Entity{});
            if((here.mask&BookPrompt) && (here.target!=suspect || officer==me))return person(Action::Book,here.target);
        }
        if(focus.valid()){
            if(next.action!=Action::Release && focus==next.crew)return person(next.action,next.crew);
            if(k9Dog(focus))return k9Prompt(me,generation,true);
            if(dutyPartner(focus))return partnerPrompt(me,generation,true);
            // The driver or the car they sit in: the same step as without aim, as the licence prompt does.
            if((focus==trafficStop.vehicle || (focus==trafficStop.driver && !underOrder(focus) && !IS_PED_ON_FOOT(focus))) && stage!=Custody::Dragging)
                return stopPrompt(me,generation);
            return {};
        }
        if(officer==me && (stage==Custody::Dragging || stage==Custody::Cuffed || stage==Custody::Seated)){
            const auto held=contextFor(me,Entity{});
            if(stage==Custody::Dragging){
                if(!held.door.car.valid())return {}; // "Stop escort" keeps its own row
                auto seat=person(Action::Seat,suspect);
                seat.car=held.door.car;seat.key=uint64_t(held.door.seat);
                return seat;
            }
        }
        const auto stopped=frozenInReach(me),prisoner=wheelPrisoner(me);
        const auto own=stopped.valid()?stopped:prisoner;
        const auto mate=partnerPrompt(me,generation,false);
        if(mate.action!=Action::Release && mate.action!=Action::PartnerWait && mate.action!=Action::PartnerFollow &&
           (!own.valid() || distance(position(me),position(mate.ped))<distance(position(me),position(own))))return mate;
        // The backup officer beside us takes the next step instead, unless our own subject stands closer.
        if(next.action!=Action::Release){
            if(!own.valid() || distance(position(me),position(next.crew))<distance(position(me),position(own)))return person(next.action,next.crew);
        }
        if(stopped.valid())return person(Action::Cuff,stopped);
        if(const auto loose=looseInReach(me);loose.valid())return person(Action::Freeze,loose);
        if(prisoner.valid())
            return person(evidenceDesk.before(prisoner,evidence::Person)?Action::Drag:Action::Search,prisoner); // one search, then the escort
        if(const auto seated=prisonerAtDoor(me);seated.person.valid() && GetTickCount64()-seatedAt>2500){
            auto h=person(Action::Unseat,seated.person);
            h.car=seated.car;return h;
        }
        if(evidenceDesk.job(me)==Action::TakeBags){
            const auto car=evidenceDesk.ownTrunk(me);
            Vector3 lo{},hi{};
            if(!RecoveryUnit::dimensions(car,lo,hi)){lo={-.9f,-2.3f,-.7f,0};hi={.9f,2.3f,.7f,0};}
            return place(Action::TakeBags,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car,{0,lo.y+.1f,lo.z+(hi.z-lo.z)*.6f,0}),evidenceDesk.carried?1:0);
        }
        // The item at the officer's feet, photographed first. The photo takes in everything else nearby.
        const auto* item=evidenceDesk.nearest(me);
        if(!item || (item->photo && !evidenceDesk.bags))
            if(const auto step=stopPrompt(me,generation);step.action!=Action::Release)return step;
        if(item){
            auto at=EvidenceDesk::where(*item);
            at.z+=.35f;
            return place(item->photo?Action::CollectEvidence:Action::Photograph,at,item->photo && !evidenceDesk.bags?1:0);
        }
    }
    if(const auto spot=stationSpot(position(me),duty))return place(Action::StationPoint,spot->at,spot->opens);
    if(!duty)return {};
    // The duty point has no other use during a shift.
    if(!partnerUnit.ped.valid() && ownPoints() && sites[Duty].set){
        const auto& p=sites[Duty].p;
        if(distance(position(me),{p.x,p.y,p.z,0})<=2.5f)return place(Action::PartnerJoin,{p.x,p.y,p.z+.35f,0});
    }
    if(const auto mate=partnerPrompt(me,generation,false);mate.action!=Action::Release)return mate;
    return k9Prompt(me,generation,false);
}
// Script fiber only: whether the walk-up prompt shows instead of what the field sample offers without aim.
bool walkUpWins(const FieldHint& walk,const FieldHint& field){
    switch(walk.action){
        case Action::Seat: case Action::Book: case Action::KeepControl:return true;
        case Action::Cuff: case Action::Drag: case Action::Search:
        case Action::Freeze: case Action::Unseat: case Action::ServeTicket: case Action::BreathTest: case Action::DriverOut: case Action::EndTrafficStop:
        case Action::PartnerCuff: case Action::PartnerSearch: case Action::PartnerTransport: case Action::PartnerWatch:return field.action!=Action::RequestEMS && field.action!=Action::Coroner;
        case Action::SearchVehicle: // a passenger at this window shows ID first
            return field.action!=Action::RequestEMS && field.action!=Action::Coroner &&
                !(field.action==Action::AskID && field.car.valid() && !stopSeen.licence(field.ped));
        case Action::PartnerWait: case Action::PartnerFollow: case Action::PartnerJoin:
        case Action::K9Stay: case Action::K9Recall: case Action::K9Enter: case Action::K9Exit: // behind everything else
            return field.action!=Action::RequestEMS && field.action!=Action::Coroner && !field.native && !(field.action==Action::AskID && field.car.valid());
        case Action::CollectEvidence:
            if(!evidenceDesk.bags && field.label)return false; // pressing it could only say to fetch bags
            [[fallthrough]];
        case Action::Photograph: case Action::TakeBags: case Action::StationPoint:
            return field.action!=Action::RequestEMS && field.action!=Action::Coroner && !(field.native && field.action==Action::AskID);
        default:return false;
    }
}
// Script fiber only: what the field sample already offers, as the same native prompt once beside the person. A casualty,
// or a passenger at the stopped car's window. While focus rows show, those come first.
FieldHint fieldWalkUp(Ped me,const FieldHint& field,const TargetPrompt& rows){
    if(!field.label || field.native || field.walkUp || rows.mask || !IS_PED_ON_FOOT(me))return {};
    if(field.action!=Action::RequestEMS && !(field.action==Action::AskID && field.car.valid()))return {};
    if(field.action==Action::AskID && stopSeen.licence(field.ped))return {}; // shown once already
    if(!closeTo(me,field.ped,3.f) || (field.action==Action::AskID && fieldTarget().valid()))return {}; // aimed at: Request ID and Talk rows
    auto h=field;
    h.native=h.walkUp=true;
    return h;
}
// The press as an ordinary request, rechecked by its handler. Nothing for Book, the officer's
// drive to jail and station points: the radio opens their page.
std::optional<Request> walkUpRequest(const FieldHint& press){
    Request r{press.action,0,press.generation};
    switch(press.action){
        case Action::Cuff:r.target=press.ped;r.aimed=r.fromFocus=true;return r;
        case Action::Drag: case Action::Search:r.target=press.ped;r.aimed=r.fromWheel=true;return r; // the wheel's own need no aim either
        case Action::AskID:r.target=press.ped;r.fromWheel=true;return r; // askID() checks the window again
        case Action::RequestEMS:r.target=press.ped;return r;
        case Action::Seat:r.target=press.ped;r.doorCar=press.car;r.key=press.key;r.aimed=true;return r;
        case Action::Freeze:r.target=press.ped;r.aimed=r.fromWheel=true;return r; // custody() checks looseInReach() again
        case Action::Unseat:r.target=press.ped;r.doorCar=press.car;return r;
        case Action::BreathTest:r.target=press.ped;return r;
        case Action::ServeTicket:return r;
        case Action::DriverOut: case Action::EndTrafficStop:r.target=press.ped;r.doorCar=press.car;r.fromWheel=true;return r; // wheelStale()
        case Action::SearchVehicle:
            r.doorCar=press.car;
            if(press.car==trafficStop.vehicle){r.target=trafficStop.driver;r.fromWheel=true;}
            return r;
        case Action::K9Stay: case Action::K9Recall: case Action::K9Enter: case Action::K9Exit:
            r.key=press.key;r.fromK9=true;r.k9Dog=press.ped;return r; // K9Unit::command() checks both again
        case Action::PartnerCuff: case Action::PartnerSearch: // orderOfficer() finds the subject again
        case Action::PartnerWatch: case Action::PartnerWait: case Action::PartnerFollow: case Action::PartnerJoin:r.target=press.ped;return r;
        case Action::TakeBags: case Action::Photograph: case Action::CollectEvidence:return r;
        default:return std::nullopt;
    }
}
