// The player's partner: an officer of their own department who comes along from the station, follows on foot, rides in
// the front passenger seat, takes orders, takes prisoners to the car, runs after people and shoots back. Inside patrol.cpp's anonymous namespace after k9.inc. act() runs the
// orders, run() calls PartnerUnit::tick once per loop. Script fiber only.
Ped partnerHandle{}; // the live partner, for exclusions read before PartnerUnit
bool dutyPartner(Ped p){return p.valid() && p==partnerHandle;}

struct PartnerUnit {
    enum class Mode { Follow,Wait,Watch };
    static constexpr uint64_t modelValid=0x292E82253C0F6216ull,removePed=0x066C9A3A33F10EBFull;
    static constexpr float reach=2.5f,stationRange=30.f,farBehind=60.f,coverRange=4.f;
    static constexpr ULONGLONG orderMs=45000,boardMs=10000,seatMs=90000,heelMs=5000;
    static constexpr float carRange=40.f,chaseRange=60.f;
    static constexpr uint64_t walkPoint=0x8705C177A43BB734ull; // on foot to a spot, round what is in the way
    static constexpr Site stationSites[]{Duty,Locker,Armory,MotorPool};
    static constexpr const wchar_t* none=L"You have no partner. Get one at the station.";
    Ped ped{};
    unsigned generation=0;
    uint64_t model=0;
    Mode mode=Mode::Follow;
    Ped watched{};
    // Their seat, kept for them while they are outside too, so a prisoner goes in the back.
    Vehicle car{};
    int seat=-2;
    bool aboard=false;
    std::optional<Action> order;
    Ped orderPerson{};
    ULONGLONG orderUntil=0,orderReached=0;
    Vehicle orderCar{};        // PartnerSeat: where the prisoner goes
    Escort escort;             // and the walk there
    ULONGLONG loadingAt=0;
    int refetches=0;
    bool boardedAlone=false;   // told to get in: they stay seated until the player drives off with them or calls
    Ped chased{};              // whom they run after now
    ULONGLONG chaseUntil=0,nearSince=0;
    Responders::Unit cover;    // the backup officers' rules for returning fire
    ULONGLONG nextWatch=0;
    bool fighting=false;
    ULONGLONG nextCheck=0,nextTask=0,boardSince=0,nextBoard=0,nextExit=0,nextMove=0,nearAt=0;
    int exitTries=0;
    bool toldOutside=false,atWheel=false; // atWheel: the player is in, or getting into, a driver's seat
    Vehicle noSeatIn{}; // the car the player was told has no seat
    ULONGLONG downSince=0,upSince=0;
    bool hurt=false;
    Marker marker;
    bool (*floorAt)(gps::Position,float&)=gps::collisionFloor; // replaced only by the host tests

    static std::optional<Site> stationPoint(Vector3 at,float range){
        std::optional<Site> best;
        for(const auto site:stationSites){
            const auto& s=sites[site];
            const float gap=distance(at,{s.p.x,s.p.y,s.p.z,0});
            if(s.set && gap<=range){best=site;range=gap;}
        }
        return best;
    }
    // Every write goes through this: the handle may have been reused.
    bool known() const {
        return exists(ped) && ped!=PLAYER_PED_ID() && IS_ENTITY_A_PED(ped) && !IS_PED_A_PLAYER(ped) && vh::invoke<uint64_t>(modelOf,ped)==model;
    }
    // On foot, unhurt and with nothing else to do.
    bool ready() const {return ped.valid() && !hurt && !downSince && !aboard && !order && !chased.valid() && known() && IS_PED_ON_FOOT(ped);}
    // A car with one passenger door is no use to a prisoner otherwise, so there only the seat they sit in counts.
    bool reserved(Vehicle v,int s) const {
        return ped.valid() && car.valid() && v==car && s==seat && (aboard || order==Action::PartnerCar || (mode!=Mode::Wait && GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(v)>1));
    }
    // Ends the order. A prisoner on the way to the car stays the player's, cuffed and standing.
    void dropOrder(){
        order.reset();nextTask=0;loadingAt=0;refetches=0;orderCar={};
        const auto p=escort.person;
        if(!p.valid())return;
        if(p==suspect && stage==Custody::Cuffed){escort.stop();cuffedHold={GetTickCount64(),0,position(p)};}
        else escort.forget();
    }
    void forget(){
        dropOrder();
        marker.update("",{},"blip_style_friendly");
        const auto floor=floorAt;const auto mark=marker;
        *this={};
        floorAt=floor;marker=mark;partnerHandle={};
    }
    // On foot they walk off by themselves. A seated one would stay in the player's car, so that one is removed.
    void clear(const char* why){
        if(!ped.valid())return;
        dropOrder();
        if(known()){
            Ped left=ped;
            if(!IS_ENTITY_DEAD(ped) && GET_VEHICLE_PED_IS_USING(ped,FALSE).valid())vh::invoke<void>(removePed,&left);
            else{
                if(!IS_ENTITY_DEAD(ped)){passengerEvents(ped,false);TASK_WANDER_STANDARD(ped,1.f,0);}
                vh::invoke<void>(TrafficStop::releaseTraffic,&left);
            }
        }
        fleetSample((std::string("Partner / left / ")+why).c_str());
        forget();
    }
    std::wstring join(Ped me,unsigned gen){
        if(ped.valid())return L"Your partner is already with you.";
        if(!IS_PED_ON_FOOT(me) || GET_VEHICLE_PED_IS_USING(me,FALSE).valid())return L"Exit the vehicle first.";
        if(!stationPoint(position(me),stationRange))return L"Get your partner at the station.";
        const auto officerModel=agency::current().male;
        if(!vh::runtime.spawnPed || !vh::runtime.exists(modelValid) || !vh::invoke<bool>(modelValid,officerModel))return L"A partner is unavailable on this build.";
        FleetModel body(officerModel);
        if(!body.wait(gen))return L"Your partner is not ready yet. Try again.";
        Ped made{};
        // Behind the player: a locker or desk is in front of them.
        if(!vh::runtime.spawnPed(officerModel,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me,{0,-1.8f,0,0}),GET_ENTITY_HEADING(me),&made) ||
           !exists(made) || made==me)return L"No room for your partner here. Try again a few steps away.";
        const bool shownNow=Responders::showCrew(made); // can yield frames, so recheck the request
        if(!shownNow || !sameShift(gen) || PLAYER_PED_ID()!=me || !closeTo(me,made,12.f)){
            vh::invoke<void>(removePed,&made);
            return L"Your partner is not ready yet. Try again.";
        }
        ped=partnerHandle=made;model=officerModel;generation=gen;mode=Mode::Follow;
        passengerEvents(ped,true);
        fleetSample("Partner / joined");
        return L"Your partner is with you.";
    }
    // Whom to stand by: the prisoner or frozen person nearest the player.
    static Ped subjectNear(Ped me){
        Ped best{};float nearest=40.f;
        const auto consider=[&](Ped p){
            if(!exists(p) || IS_ENTITY_DEAD(p))return;
            const float gap=distance(position(me),position(p));
            if(gap<nearest){nearest=gap;best=p;}
        };
        if(officer==me && held(suspect))consider(suspect);
        for(const auto& prior:waitingPrisoners)consider(prior.person);
        for(const auto& other:otherStops)if(other.owner==me)consider(other.person);
        return best;
    }
    static bool held(Ped p){
        return p.valid() && (p==suspect?stage!=Custody::None && stage!=Custody::Fled:underOrder(p));
    }
    // The player's patrol car near this person, with a seat for them. Not the partner's own seat.
    Vehicle carFor(Ped p) const {
        for(const auto v:{car,lastFleetCar})
            if(exists(v) && !IS_ENTITY_DEAD(v) && closeTo(p,v,carRange) && GET_ENTITY_SPEED(v)<=1.f && !k9op::bike(k9op::model(v)) && prisonerSeatIn(v)>=0)return v;
        return {};
    }
    // Loose, on their feet and without a gun: somebody one officer may run at.
    bool loose(Ped p) const {
        return exists(p) && !IS_ENTITY_DEAD(p) && closeTo(ped,p,chaseRange) && subjectOnGround(p) && !hasCustodyRestraint(p) &&
            !Escort::downReason(p) && !Escort::busy(p) && !k9Holding(p) && !underTreatment(p) && !Responders::firearmOut(p);
    }
    // Who needs running after: whoever broke away from the player, a suspect fleeing on foot, or somebody attacking the player
    // whom the player looks at.
    Ped runner(Ped me,Entity look) const {
        if(stage==Custody::Fled && officer==me && loose(suspect))return suspect;
        if(const auto p=Responders::activeRunner();p.valid() && loose(p))return p;
        if(look.valid() && eligible(me,look,12.f,TargetUse::FreezeCommand) && !underOrder(look) && vh::runtime.exists(Responders::pedInCombat) &&
           vh::invoke<bool>(Responders::pedInCombat,look,me) && loose(look))return look;
        return {};
    }
    struct Step { Action action=Action::Release;Ped about{}; };
    // What is left to do for one person of the player's. Release: nothing.
    Action stepFor(Ped me,Ped p) const {
        if(!exists(p) || IS_ENTITY_DEAD(p) || !subjectOnGround(p) || !closeTo(me,p,carRange) || p==pickupSubject || crewEscorts(p))return Action::Release;
        if(p==suspect){
            if(officer!=me)return Action::Release;
            if(stage==Custody::Stopped)return Action::PartnerCuff;
            if(stage==Custody::Dragging)return carFor(p).valid()?Action::PartnerSeat:Action::Release;
            if(stage!=Custody::Cuffed)return Action::Release;
        }else{
            const auto* order_=frozenSubject(p);
            const auto* prior=waitingFor(p);
            if(!canSelectFrozen(me) || (order_?order_->owner!=me:!prior || prior->owner!=me || prior->car.valid()))return Action::Release;
            if(order_)return Action::PartnerCuff;
        }
        if(!personSearched(p))return Action::PartnerSearch;
        if(!underTreatment(p) && carFor(p).valid())return Action::PartnerSeat;
        return mode==Mode::Watch?Action::Release:Action::PartnerWatch;
    }
    // One button for all of it: the person looked at first, then the player's own subject, then the others they hold.
    Step nextStep(Ped me,Entity look) const {
        if(!ped.valid() || hurt || order || chased.valid())return {};
        if(const auto p=runner(me,look);p.valid())return {Action::PartnerChase,p};
        if(look.valid())if(const auto a=stepFor(me,look);a!=Action::Release)return {a,look};
        Step guard{};
        const auto consider=[&](Ped p){
            const auto a=stepFor(me,p);
            if(a==Action::PartnerWatch && !guard.about.valid())guard={a,p};
            return a!=Action::Release && a!=Action::PartnerWatch?Step{a,p}:Step{};
        };
        if(const auto s=consider(suspect);s.about.valid())return s;
        for(const auto& other:otherStops)if(const auto s=consider(other.person);s.about.valid())return s;
        for(const auto& prior:waitingPrisoners)if(const auto s=consider(prior.person);s.about.valid())return s;
        // At the car, or with the prisoner already in it: time to go.
        if(!aboard && ((look.valid() && (look==car || look==lastFleetCar)) || (stage==Custody::Seated && officer==me && exists(transport) && closeTo(ped,transport,carRange))) &&
           ownCar().valid())return {Action::PartnerCar,{}};
        if(guard.about.valid())return guard;
        return {mode==Mode::Follow?Action::PartnerWait:Action::PartnerFollow,{}};
    }
    // The patrol car near them with a seat they could take.
    Vehicle ownCar() const {
        for(const auto v:{car,lastFleetCar})
            if(exists(v) && !IS_ENTITY_DEAD(v) && closeTo(ped,v,carRange) && GET_ENTITY_SPEED(v)<=1.f && pickSeat(v)>=0)return v;
        return {};
    }
    PartnerView view(Ped me,unsigned gen) const {
        if(!ped.valid() || gen!=generation || !exists(me))return {};
        const auto next=nextStep(me,fieldTarget());
        PartnerView v{gen,ped,next.about,next.action,hurt,aboard,order.has_value() || chased.valid()};
        v.subject=subjectNear(me).valid();
        v.loose=(stage==Custody::Stopped && officer==me) || !otherStops.empty();
        v.held=((stage==Custody::Cuffed || stage==Custody::Dragging) && officer==me);
        v.seat=v.held && carFor(suspect).valid();
        return v;
    }
    // Makes this person the current subject, so an order is about them.
    static void choose(Ped p,Ped me){
        if(!p.valid() || p==suspect)return;
        if(auto* order_=frozenSubject(p)){if(canSelectFrozen(me))selectFrozen(*order_);}
        else if(waitingFor(p))selectPrisoner(p,me);
    }
    const wchar_t* seatProblem(Ped me) const {
        if(officer==me && stage==Custody::Seated)return L"Subject is already seated.";
        if(officer!=me || !exists(suspect) || (stage!=Custody::Cuffed && stage!=Custody::Dragging))return L"Cuff someone first.";
        if(transportEscort().person==suspect || pickupSubject==suspect)return L"Transport assigned. Leave the prisoner for the collecting officer.";
        if(underTreatment(suspect))return L"Wait for EMS to finish with the prisoner.";
        if(custodyCarry.owns(suspect) || Escort::downed(suspect) || Escort::busy(suspect) || Escort::heldBy(me)==suspect)
            return L"Wait for the prisoner to stand before handing them over.";
        return carFor(suspect).valid()?nullptr:L"No patrol car with a free seat near the prisoner.";
    }
    std::wstring command(Action a,Ped me,unsigned gen,ULONGLONG now,Entity look={}){
        if(a==Action::PartnerJoin)return join(me,gen);
        if(!ped.valid() || !known())return none;
        if(a==Action::PartnerLeave){
            if(GET_VEHICLE_PED_IS_USING(ped,FALSE).valid())return L"Stop and let your partner out first.";
            clear("sent home");
            return L"Your partner went back to the station.";
        }
        if(hurt || downSince)return L"Your partner is hurt. Call EMS first.";
        if(a==Action::PartnerNext){
            if(order || chased.valid())return L"Your partner is already on it.";
            const auto next=nextStep(me,look);
            choose(next.about,me);
            a=next.action;look=next.about;
        }
        switch(a){
            case Action::PartnerFollow:mode=Mode::Follow;boardedAlone=false;dropOrder();return L"Your partner is following you.";
            case Action::PartnerWait:mode=Mode::Wait;boardedAlone=false;chased={};dropOrder();return aboard?L"Your partner stays in the car.":L"Your partner waits here.";
            case Action::PartnerWatch:{
                const auto p=look.valid() && held(look)?look:subjectNear(me);
                if(!p.valid())return L"Nobody in custody to watch.";
                watched=p;mode=Mode::Watch;boardedAlone=false;dropOrder();
                return L"Your partner is watching the subject.";
            }
            case Action::PartnerCar:{
                if(aboard)return L"Your partner is already in the car.";
                const auto v=ownCar();
                if(!v.valid())return L"No patrol car with a free seat nearby.";
                dropOrder();
                car=v;seat=pickSeat(v);
                order=a;orderPerson={};orderUntil=now+orderMs;nextBoard=0;
                return L"Your partner is getting in the car.";
            }
            case Action::PartnerChase:{
                const auto p=runner(me,look);
                if(!p.valid())return L"Nobody to go after.";
                dropOrder();
                order=a;orderPerson=p;orderUntil=now+orderMs;chased={};nextExit=0;
                return L"Your partner is going after them.";
            }
            case Action::PartnerSeat:{
                if(stage!=Custody::Cuffed && stage!=Custody::Dragging)
                    for(const auto& prior:waitingPrisoners)if(stepFor(me,prior.person)!=Action::Release){choose(prior.person,me);break;}
                if(const auto* why=seatProblem(me))return why;
                dropOrder();
                order=a;orderPerson=suspect;orderCar=carFor(suspect);orderUntil=now+seatMs;nextExit=0;
                return L"Your partner is taking the prisoner to the car.";
            }
            default:break;
        }
        const bool cuff=a==Action::PartnerCuff;
        if(const auto* why=Responders::orderProblem(me,gen,a))return why;
        dropOrder();
        order=a;orderPerson=suspect;orderUntil=now+orderMs;orderReached=0;nextExit=0;
        return cuff?L"Your partner is moving in to cuff the subject.":L"Your partner is moving in to search the subject.";
    }
    void getIn(Ped me,ULONGLONG now){
        const auto end=[&](const wchar_t* said){dropOrder();if(said)reportUnit(said);};
        if(!exists(car) || IS_ENTITY_DEAD(car) || !closeTo(ped,car,farBehind)){end(L"Your partner could not get to the car.");return;}
        if(GET_PED_IN_VEHICLE_SEAT(car,-1)==me){mode=Mode::Follow;end(nullptr);return;} // the ride takes over
        if(!freeSeat(car,seat)){
            seat=pickSeat(car);
            if(seat<0){car={};end(L"No free seat left for your partner.");return;}
        }
        if(now>=orderUntil){
            if(closeTo(ped,car,8.f))sit();
            if(GET_VEHICLE_PED_IS_USING(ped,FALSE)!=car)end(L"Your partner could not get to the car.");
            return;
        }
        if(now<nextBoard || !toDoor(car,seat,now))return;
        vh::invoke<void>(k9op::enterVehicle,ped,car,10000,seat,1.8f,1);
        nextBoard=now+10500;
    }
    // Fetch the prisoner, walk them to a rear door, seat them. The player keeps custody throughout.
    void takeToCar(Ped me,ULONGLONG now){
        const auto p=orderPerson;
        const auto end=[&](const wchar_t* said){dropOrder();if(said)reportUnit(said);};
        if(p!=suspect || officer!=me || !exists(p) || IS_ENTITY_DEAD(p) || (stage!=Custody::Cuffed && stage!=Custody::Dragging) || !hasCustodyRestraint(p)){
            end(p==suspect && stage==Custody::Seated?nullptr:L"Your partner's order was cancelled. The subject changed.");return;
        }
        if(now>=orderUntil){end(L"Your partner could not get the prisoner to the car.");return;}
        const int free=exists(orderCar) && !IS_ENTITY_DEAD(orderCar) && GET_ENTITY_SPEED(orderCar)<=1.f?prisonerSeatIn(orderCar):-2;
        if(free<0){end(L"The patrol car has no room for the prisoner now.");return;}
        if(!escort.person.valid()){
            if(!closeTo(ped,p,2.4f)){
                if(now<nextTask)return;
                vh::invoke<void>(Responders::approach,ped,p,9000,1.f,closeTo(ped,p,8.f)?1.8f:3.f);
                nextTask=now+4000;return;
            }
            if(custodyCarry.owns(p) || Escort::busy(p) || Escort::downed(p))return;
            if(stage==Custody::Dragging)endEscortOnFoot();
            if(!escort.begin(ped,p))return;
            cuffedHold={GetTickCount64(),0,position(p)}; // stood again if the walk ends early
            nextTask=loadingAt=0;
            return;
        }
        const bool there=closeTo(ped,orderCar,3.8f),together=closeTo(p,orderCar,4.5f) && closeTo(p,ped,3.f);
        // As the transport officer does: they went ahead, or the prisoner got stuck. Back for them, twice at most.
        if(!escort.active(ped,p) || (loadingAt?now-loadingAt>=20000 || Escort::busy(p) || Escort::downed(p):!escort.tick(now))){
            if(refetches>=2){end(L"Your partner could not get the prisoner to the car.");return;}
            ++refetches;escort.stop();cuffedHold={GetTickCount64(),0,position(p)};nextTask=loadingAt=0;
            return;
        }
        if(!there){
            if(loadingAt || now<nextTask)return;
            vh::invoke<void>(walkPoint,ped,doorSpot(orderCar,free),1.05f,Entity{},FALSE,0u,0.f);
            nextTask=now+4000;return;
        }
        if(!together){
            if(!loadingAt){loadingAt=now;vh::invoke<void>(Responders::approach,p,ped,20000,.5f,1.02f);}
            return;
        }
        escort.stop();
        end(seatPrisoner(orderCar,free)?L"Your partner put the prisoner in the car.":L"Your partner could not seat the prisoner.");
    }
    // True while they run after somebody. Told to follow they do it unasked; told to wait or watch, only on the order.
    bool chase(Ped me,ULONGLONG now){
        const bool told=order==Action::PartnerChase;
        Ped p=told || mode==Mode::Follow?runner(me,told?Entity(orderPerson):fieldTarget()):Ped{};
        if(p.valid())chaseUntil=now+4000;
        else if(chased.valid() && now<chaseUntil && loose(chased) && !underOrder(chased))p=chased; // the flag flickers
        if(!p.valid() || (told && now>=orderUntil)){
            if(chased.valid())nextTask=0;
            chased={};
            if(told){dropOrder();reportUnit(L"Your partner lost them.");}
            return false;
        }
        if(chased!=p){chased=p;nearSince=0;nextTask=0;fleetSample("Partner / running after a suspect");}
        const float gap=distance(position(ped),position(p));
        if(gap<=8.f){if(!nearSince)nearSince=now;}
        else if(gap>14.f)nearSince=0;
        // At arm's length, or on their heels long enough that they give up.
        if(gap<=2.4f || (nearSince && now-nearSince>=heelMs)){
            leaveStopHold(p);
            takeUnderFreeze(p,me);
            chased={};dropOrder();
            watched=p;mode=Mode::Watch;
            TASK_TURN_PED_TO_FACE_ENTITY(ped,p,3000,0.f,0.f,0.f);
            nextTask=now+3000;
            fleetSample("Partner / suspect stopped");
            reportUnit(L"Your partner stopped them. Cuff them now.");
            return true;
        }
        if(now<nextTask)return true;
        vh::invoke<void>(Responders::approach,ped,p,6000,1.f,3.f);
        nextTask=now+1500;
        return true;
    }
    // Somebody shoots: the backup officers' rules. Only a tracked suspect seen firing, and only until they stop.
    bool guard(Ped me,ULONGLONG now){
        if(!exists(me) || !known())return false;
        if(hurt || downSince || aboard || !IS_PED_ON_FOOT(ped)){
            if(cover.combatTarget.valid())Responders::stopCombat(cover,"partner unavailable",now);
            return false;
        }
        cover.crew=ped;
        return Responders::engage(cover,me,now);
    }
    void carryOut(Ped me,ULONGLONG now){
        if(*order==Action::PartnerCar){getIn(me,now);return;}
        if(*order==Action::PartnerSeat){takeToCar(me,now);return;}
        const auto p=orderPerson;
        const bool cuff=*order==Action::PartnerCuff;
        const auto end=[&](std::wstring said){
            dropOrder();
            if(!said.empty())reportUnit(std::move(said));
        };
        switch(Responders::orderState(p,me,cuff)){
            case Responders::OrderState::Changed:end(L"Your partner's order was cancelled. The subject changed.");return;
            case Responders::OrderState::Done:end({});return;
            case Responders::OrderState::Confirming:return;
            default:break;
        }
        if(now>=orderUntil){end(L"Your partner could not reach the subject.");return;}
        if(!closeTo(ped,p,2.f)){
            orderReached=0;
            if(now<nextTask)return;
            vh::invoke<void>(Responders::approach,ped,p,9000,1.f,closeTo(ped,p,8.f)?1.8f:3.f);
            nextTask=now+4000;return;
        }
        if(!orderReached){orderReached=now;TASK_TURN_PED_TO_FACE_ENTITY(ped,p,1500,0.f,0.f,0.f);return;}
        if(now<orderReached+1200)return;
        if(!cuff){end(L"Your partner's search found: "+searchPerson(p));return;}
        if(!Responders::crewCuffs(me,p))end(L"Your partner's order was cancelled. The subject changed.");
    }
    // Down for two seconds counts. EMS has them from then on, until they stand again and the medics are done.
    bool incapacitated(bool seated,ULONGLONG now){
        const bool down=vh::invoke<int>(Responders::health,ped)<=0 || (seated?IS_PED_DEAD_OR_DYING(ped,FALSE)!=0:Escort::downed(ped));
        if(down){
            upSince=0;
            if(!downSince)downSince=now;
            if(!hurt && now-downSince>=2000){
                hurt=true;chased={};dropOrder();
                fleetSample("Partner / down");
                reportUnit(L"Your partner is down. Call EMS.");
            }
            return true;
        }
        downSince=0;
        if(!hurt)return false;
        if(responders.treating(ped)){upSince=0;return true;}
        if(!upSince)upSince=now;
        if(now-upSince<1500)return true;
        hurt=false;upSince=0;mode=Mode::Follow;nextTask=0;
        fleetSample("Partner / recovered");
        reportUnit(L"Your partner is back on their feet.");
        return false;
    }
    static bool freeSeat(Vehicle v,int s){
        return IS_VEHICLE_SEAT_FREE(v,s) && !exists(GET_PED_IN_VEHICLE_SEAT(v,s)) && !k9PrisonerSeat(v,s) && !k9SeatReserved(v,s);
    }
    static int pickSeat(Vehicle v){
        if(k9op::bike(k9op::model(v)))return -2;
        const int capacity=(std::min)(16,GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(v));
        for(const int s:{0,2,1})if(s<capacity && freeSeat(v,s))return s;
        for(int s=3;s<capacity;++s)if(freeSeat(v,s))return s;
        return -2;
    }
    void sit(){
        if(!freeSeat(car,seat))return;
        SET_PED_INTO_VEHICLE(ped,car,seat);
        boardSince=0;
        fleetSample("Partner / placed in the seat");
    }
    // Beside their own door: right for the front passenger and every other seat but the one behind the driver.
    static Vector3 doorSpot(Vehicle v,int s){
        return GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v,{s==1?-1.9f:1.9f,s==0?.4f:-.9f,0,0});
    }
    // True once they stand there. The way round the car is never through the driver's door.
    bool toDoor(Vehicle v,int s,ULONGLONG now){
        const auto spot=doorSpot(v,s);
        const float x=position(ped).x-spot.x,y=position(ped).y-spot.y;
        if(x*x+y*y<=1.7f*1.7f)return true;
        if(now<nextTask)return false;
        const bool far_=x*x+y*y>49.f;
        vh::invoke<void>(walkPoint,ped,spot,far_?3.f:1.5f,Entity{},FALSE,0u,0.f);
        nextTask=now+2500;
        return false;
    }
    // True while the car owns what they do.
    bool ride(Ped me,Vehicle in,ULONGLONG now){
        const auto mine=GET_VEHICLE_PED_IS_USING(me,FALSE);
        const bool driving=mine.valid() && GET_PED_IN_VEHICLE_SEAT(mine,-1)==me;
        // The player's seat is never theirs, however they got there.
        if(aboard && seat==-1){
            const int s=pickSeat(in);
            if(s<0)TASK_LEAVE_VEHICLE(ped,in,0,{},0,0);
            else{seat=s;sit();}
            return true;
        }
        if(aboard){
            boardSince=0;toldOutside=false;
            if(boardedAlone && mine==in){boardedAlone=false;mode=Mode::Follow;}
            const bool out=order || mode==Mode::Watch || (mode==Mode::Follow && mine!=in);
            if(!out){exitTries=0;return true;}
            if(GET_ENTITY_SPEED(in)>1.f || now<nextExit)return true;
            // A blocked door can refuse the exit task for good.
            if(exitTries>=3 && vh::runtime.exists(k9op::warpOut))vh::invoke<void>(k9op::warpOut,ped);
            else TASK_LEAVE_VEHICLE(ped,in,0,{},0,0);
            ++exitTries;nextExit=now+4000;
            return true;
        }
        exitTries=0;
        // Taking the wheel counts from the handle on: whatever they were walking to ends, and they stay out of the way.
        const bool entering=!driving && mine.valid() && !exists(GET_PED_IN_VEHICLE_SEAT(mine,-1));
        if(!driving){boardSince=0;toldOutside=false;if(!entering)noSeatIn={};}
        if(entering && mode==Mode::Follow && !order && !chased.valid()){
            if(!atWheel){atWheel=true;nextTask=0;}
            const int s=car==mine && seat>=0?seat:pickSeat(mine);
            if(s>=0 && closeTo(ped,mine,farBehind))toDoor(mine,s,now);
            return true;
        }
        if(!driving)atWheel=false;
        if(!driving || mode!=Mode::Follow || order || chased.valid())return false;
        if(!atWheel){atWheel=true;nextTask=0;}
        if(car!=mine || seat<0 || !freeSeat(mine,seat)){
            const int s=pickSeat(mine);
            if(s<0){
                car={};seat=-2;
                if(noSeatIn!=mine){noSeatIn=mine;reportUnit(L"No seat for your partner in this vehicle. They catch up when you stop and get out.");}
                return true;
            }
            car=mine;seat=s;boardSince=0;
        }
        const float gap=distance(position(ped),position(mine));
        if(GET_ENTITY_SPEED(mine)>2.5f){
            if(gap<8.f){sit();return true;} // driving off with them at the door
            if(!toldOutside){toldOutside=true;reportUnit(L"Your partner is still outside. Stop so they can get in.");}
            return true;
        }
        if(gap>farBehind && catchUp(mine,now))return true;
        if(!boardSince){boardSince=now;nextBoard=0;}
        if(now-boardSince>=boardMs && (gap<=6.f || (now-boardSince>=2*boardMs && gap<40.f))){sit();return true;}
        // From the driver's side the game would take them in over the player's seat.
        if(now<nextBoard || !toDoor(mine,seat,now))return true;
        vh::invoke<void>(k9op::enterVehicle,ped,mine,10000,seat,1.8f,1);
        nextBoard=now+10500;
        return true;
    }
    // Set down behind the player, on real ground, with neither spot in view.
    bool catchUp(Entity behind,ULONGLONG now){
        if(now<nextMove)return false;
        nextMove=now+3000;
        if(!vh::runtime.exists(k9op::placeAt) || !vh::runtime.exists(Responders::sphereVisible) || GET_INTERIOR_FROM_ENTITY(behind))return false;
        auto to=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(behind,{0,-9.f,0,0});
        float floor=0;
        if(!floorAt({to.x,to.y,to.z+1.5f},floor) || std::abs(floor-to.z)>3.f)return false;
        to.z=floor+1.f;
        if(vh::invoke<bool>(Responders::sphereVisible,position(ped),1.5f) || vh::invoke<bool>(Responders::sphereVisible,to,1.5f))return false;
        vh::invoke<void>(k9op::placeAt,ped,to,TRUE,TRUE,FALSE,0.f);
        nextTask=0;nearAt=now;
        fleetSample("Partner / caught up out of sight");
        return true;
    }
    // By the driver's door of their car the player is about to get in: they wait at their own.
    bool standClear(Ped me,ULONGLONG now){
        const auto parked=car.valid() && exists(car)?car:lastFleetCar;
        if(!exists(parked) || !closeTo(ped,parked,15.f) || GET_ENTITY_SPEED(parked)>1.f)return false;
        const auto door=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(parked,{-1.9f,.4f,0,0});
        if(distance(position(me),door)>2.2f)return false;
        const int s=parked==car && seat>=0?seat:pickSeat(parked);
        if(s<0)return false;
        nearAt=now;toDoor(parked,s,now);
        return true;
    }
    void follow(Ped me,ULONGLONG now){
        if(GET_VEHICLE_PED_IS_USING(me,FALSE).valid() || standClear(me,now))return;
        const float gap=distance(position(ped),position(me));
        if(gap<=12.f || !nearAt)nearAt=now;
        // Far away, or stuck behind something for a while.
        if((gap>farBehind || now-nearAt>=25000) && catchUp(me,now))return;
        if(gap<=3.f || now<nextTask)return;
        const bool run=gap>7.f;
        vh::invoke<void>(Responders::approach,ped,me,6000,1.8f,run?3.f:1.5f);
        nextTask=now+(run?1500:2500);
    }
    void watch(Ped me,ULONGLONG now){
        const auto mine=GET_VEHICLE_PED_IS_USING(me,FALSE);
        // The prisoner leaves in the player's car: they come along.
        const bool leaving=mine.valid() && GET_VEHICLE_PED_IS_USING(watched,FALSE)==mine && GET_PED_IN_VEHICLE_SEAT(mine,-1)==me;
        if(!exists(watched) || IS_ENTITY_DEAD(watched) || !held(watched) || leaving){
            watched={};mode=Mode::Follow;nextTask=0;return;
        }
        if(now<nextTask)return;
        if(!closeTo(ped,watched,reach)){
            vh::invoke<void>(Responders::approach,ped,watched,6000,1.6f,closeTo(ped,watched,8.f)?1.5f:3.f);
            nextTask=now+2500;return;
        }
        TASK_TURN_PED_TO_FACE_ENTITY(ped,watched,4000,0.f,0.f,0.f);
        nextTask=now+5000;
    }
    void tick(Ped me,bool duty,unsigned gen,ULONGLONG now){
        if(!ped.valid())return;
        if(!duty || gen!=generation){clear(duty?"new shift":"off duty");return;}
        // Between the slower steps: a shot lasts a moment.
        if(now>=nextWatch){
            nextWatch=now+50;
            const bool was=std::exchange(fighting,guard(me,now));
            if(was && !fighting)nextTask=0;
        }
        if(now<nextCheck)return;
        nextCheck=now+250;
        if(!known()){fleetSample("Partner / lost");reportUnit(L"You lost contact with your partner. Get a new one at the station.");forget();return;}
        if(IS_ENTITY_DEAD(ped)){reportUnit(L"Officer down. Your partner was killed.");clear("killed");return;}
        int at=-2;
        const auto in=k9op::seatOf(ped,at);
        aboard=in.valid();
        if(aboard){
            car=in;seat=at;
            if(order==Action::PartnerCar){dropOrder();mode=Mode::Wait;boardedAlone=true;}
        }
        const bool away=!aboard && exists(me) && (mode==Mode::Wait || hurt || !closeTo(me,ped,25.f));
        marker.update(away?"Partner":"",position(ped),"blip_style_friendly",false,"blip_law",true);
        if(incapacitated(aboard,now) || !exists(me) || IS_PED_DEAD_OR_DYING(me,FALSE))return;
        if(fighting || ride(me,in,now))return;
        if(order && order!=Action::PartnerChase){carryOut(me,now);return;}
        if(chase(me,now))return;
        if(mode==Mode::Watch)watch(me,now);
        if(mode==Mode::Follow)follow(me,now);
        else if(mode==Mode::Wait && now>=nextTask){vh::invoke<void>(k9op::standStill,ped,10000);nextTask=now+8000;}
    }
};
PartnerUnit partnerUnit;
Escort& partnerEscort(){return partnerUnit.escort;}
bool partnerSeatKept(Vehicle v,int s){return partnerUnit.reserved(v,s);}
bool partnerHurt(Ped p){return dutyPartner(p) && partnerUnit.hurt;}
// They stand by this person now: a frozen subject does not fight the cuffs with two officers there.
bool partnerCovers(Ped p){
    return p.valid() && partnerUnit.mode==PartnerUnit::Mode::Watch && partnerUnit.watched==p && partnerUnit.ready() &&
        closeTo(partnerUnit.ped,p,PartnerUnit::coverRange);
}
bool partnerBusyWith(Ped p){return partnerUnit.ped.valid() && partnerUnit.order && partnerUnit.orderPerson==p;}
// PartnerCuff and PartnerSearch: the officer the prompt stood on. From the radio the backup officer on scene, else the partner.
std::wstring orderOfficer(const Request& r,Ped me){
    if(dutyPartner(r.target) || (!r.target.valid() && partnerUnit.ped.valid() && !responders.partnerReady(me)))
        return partnerUnit.command(r.action,me,r.shift,GetTickCount64());
    return responders.orderPartner(me,r.shift,r.action);
}
