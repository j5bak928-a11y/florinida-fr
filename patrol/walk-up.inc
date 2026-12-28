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
        if(stage==Custody::Arresting || tackle.step!=Tackle::Step::None || resistance.variant)return {};
        const auto next=responders.nextOrder(me);
        if(const auto focus=fieldTarget();focus.valid())return next.action!=Action::Release && focus==next.crew?person(next.action,next.crew):FieldHint{};
        if(officer==me && (stage==Custody::Dragging || stage==Custody::Cuffed || stage==Custody::Seated)){
            const auto held=contextFor(me,Entity{});
            if(held.target==suspect && (held.mask&BookPrompt))return person(Action::Book,suspect);
            if(stage==Custody::Dragging){
                if(!held.door.car.valid())return {}; // "Stop escort" keeps its own row
                auto seat=person(Action::Seat,suspect);
                seat.car=held.door.car;seat.key=uint64_t(held.door.seat);
                return seat;
            }
        }
        const auto stopped=frozenInReach(me),prisoner=wheelPrisoner(me);
        // The backup officer beside us takes the next step instead, unless our own subject stands closer.
        if(next.action!=Action::Release){
            const auto own=stopped.valid()?stopped:prisoner;
            if(!own.valid() || distance(position(me),position(next.crew))<distance(position(me),position(own)))return person(next.action,next.crew);
        }
        if(stopped.valid())return person(Action::Cuff,stopped);
        if(prisoner.valid())
            return person(evidenceDesk.before(prisoner,evidence::Person)?Action::Drag:Action::Search,prisoner); // one search, then the escort
        if(evidenceDesk.job(me)==Action::TakeBags){
            const auto car=evidenceDesk.ownTrunk(me);
            Vector3 lo{},hi{};
            if(!RecoveryUnit::dimensions(car,lo,hi)){lo={-.9f,-2.3f,-.7f,0};hi={.9f,2.3f,.7f,0};}
            return place(Action::TakeBags,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(car,{0,lo.y+.1f,lo.z+(hi.z-lo.z)*.6f,0}),evidenceDesk.carried?1:0);
        }
        // The item at the officer's feet, photographed first. The photo takes in everything else nearby.
        if(const auto* item=evidenceDesk.nearest(me)){
            auto at=EvidenceDesk::where(*item);
            at.z+=.35f;
            return place(item->photo?Action::CollectEvidence:Action::Photograph,at);
        }
    }
    if(const auto spot=stationSpot(position(me),duty))return place(Action::StationPoint,spot->at,spot->opens);
    return {};
}
// Script fiber only: whether the walk-up prompt shows instead of what the field sample offers without aim.
bool walkUpWins(const FieldHint& walk,const FieldHint& field){
    switch(walk.action){
        case Action::Seat: case Action::Book:return true;
        case Action::Cuff: case Action::Drag: case Action::Search:
        case Action::PartnerCuff: case Action::PartnerSearch: case Action::PartnerTransport:return field.action!=Action::RequestEMS && field.action!=Action::Coroner;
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
        case Action::PartnerCuff: case Action::PartnerSearch:return r; // responders.orderPartner() finds both again
        case Action::TakeBags: case Action::Photograph: case Action::CollectEvidence:return r;
        default:return std::nullopt;
    }
}
