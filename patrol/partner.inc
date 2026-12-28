// The player's partner: an officer of their own department who comes along from the station, follows on foot, rides in
// the front passenger seat and takes orders. Inside patrol.cpp's anonymous namespace after k9.inc. act() runs the
// orders, run() calls PartnerUnit::tick once per loop. Script fiber only.
Ped partnerHandle{}; // the live partner, for exclusions read before PartnerUnit
bool dutyPartner(Ped p){return p.valid() && p==partnerHandle;}

struct PartnerUnit {
    enum class Mode { Follow,Wait,Watch };
    static constexpr uint64_t modelValid=0x292E82253C0F6216ull,removePed=0x066C9A3A33F10EBFull;
    static constexpr float reach=2.5f,stationRange=30.f,farBehind=60.f,coverRange=4.f;
    static constexpr ULONGLONG orderMs=45000,boardMs=14000;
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
    ULONGLONG nextCheck=0,nextTask=0,boardSince=0,nextBoard=0,nextExit=0,nextMove=0,nearAt=0;
    int exitTries=0;
    bool toldOutside=false;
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
    bool ready() const {return ped.valid() && !hurt && !downSince && !aboard && !order && known() && IS_PED_ON_FOOT(ped);}
    // A car with one passenger door is no use to a prisoner otherwise, so there only the seat they sit in counts.
    bool reserved(Vehicle v,int s) const {
        return ped.valid() && car.valid() && v==car && s==seat && (aboard || (mode!=Mode::Wait && GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(v)>1));
    }
    void forget(){
        marker.update("",{},"blip_style_friendly");
        const auto floor=floorAt;const auto mark=marker;
        *this={};
        floorAt=floor;marker=mark;partnerHandle={};
    }
    // On foot they walk off by themselves. A seated one would stay in the player's car, so that one is removed.
    void clear(const char* why){
        if(!ped.valid())return;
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
    std::wstring command(Action a,Ped me,unsigned gen,ULONGLONG now){
        if(a==Action::PartnerJoin)return join(me,gen);
        if(!ped.valid() || !known())return none;
        if(a==Action::PartnerLeave){
            if(GET_VEHICLE_PED_IS_USING(ped,FALSE).valid())return L"Stop and let your partner out first.";
            clear("sent home");
            return L"Your partner went back to the station.";
        }
        if(hurt || downSince)return L"Your partner is hurt. Call EMS first.";
        switch(a){
            case Action::PartnerFollow:mode=Mode::Follow;order.reset();nextTask=0;return L"Your partner is following you.";
            case Action::PartnerWait:mode=Mode::Wait;order.reset();nextTask=0;return aboard?L"Your partner stays in the car.":L"Your partner waits here.";
            case Action::PartnerWatch:{
                const auto p=subjectNear(me);
                if(!p.valid())return L"Nobody in custody to watch.";
                watched=p;mode=Mode::Watch;order.reset();nextTask=0;
                return L"Your partner is watching the subject.";
            }
            default:break;
        }
        if(aboard)return L"Let your partner out first.";
        const bool cuff=a==Action::PartnerCuff;
        if(const auto* why=Responders::orderProblem(me,gen,a))return why;
        order=a;orderPerson=suspect;orderUntil=now+orderMs;orderReached=0;nextTask=0;
        return cuff?L"Your partner is moving in to cuff the subject.":L"Your partner is moving in to search the subject.";
    }
    void carryOut(Ped me,ULONGLONG now){
        const auto p=orderPerson;
        const bool cuff=*order==Action::PartnerCuff;
        const auto end=[&](std::wstring said){
            order.reset();nextTask=0;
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
                hurt=true;order.reset();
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
    // True while the car owns what they do.
    bool ride(Ped me,Vehicle in,ULONGLONG now){
        const auto mine=GET_VEHICLE_PED_IS_USING(me,FALSE);
        const bool driving=mine.valid() && GET_PED_IN_VEHICLE_SEAT(mine,-1)==me;
        if(aboard){
            boardSince=0;toldOutside=false;
            const bool out=mode==Mode::Watch || (mode==Mode::Follow && mine!=in);
            if(!out){exitTries=0;return true;}
            if(GET_ENTITY_SPEED(in)>1.f || now<nextExit)return true;
            // A blocked door can refuse the exit task for good.
            if(exitTries>=3 && vh::runtime.exists(k9op::warpOut))vh::invoke<void>(k9op::warpOut,ped);
            else TASK_LEAVE_VEHICLE(ped,in,0,{},0,0);
            ++exitTries;nextExit=now+4000;
            return true;
        }
        exitTries=0;
        if(!driving){boardSince=0;toldOutside=false;noSeatIn={};return false;}
        if(mode!=Mode::Follow || order)return false;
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
        if(now<nextBoard)return true;
        vh::invoke<void>(k9op::enterVehicle,ped,mine,10000,seat,gap>7.f?3.f:1.8f,1);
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
    void follow(Ped me,ULONGLONG now){
        if(GET_VEHICLE_PED_IS_USING(me,FALSE).valid())return;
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
        if(now<nextCheck)return;
        nextCheck=now+250;
        if(!known()){fleetSample("Partner / lost");reportUnit(L"You lost contact with your partner. Get a new one at the station.");forget();return;}
        if(IS_ENTITY_DEAD(ped)){reportUnit(L"Officer down. Your partner was killed.");clear("killed");return;}
        int at=-2;
        const auto in=k9op::seatOf(ped,at);
        aboard=in.valid();
        if(aboard){car=in;seat=at;}
        const bool away=!aboard && exists(me) && (mode==Mode::Wait || hurt || !closeTo(me,ped,25.f));
        marker.update(away?"Partner":"",position(ped),"blip_style_friendly",false,"blip_law",true);
        if(incapacitated(aboard,now) || !exists(me) || IS_PED_DEAD_OR_DYING(me,FALSE))return;
        if(ride(me,in,now))return;
        if(order){carryOut(me,now);return;}
        if(mode==Mode::Watch)watch(me,now);
        if(mode==Mode::Follow)follow(me,now);
        else if(mode==Mode::Wait && now>=nextTask){vh::invoke<void>(k9op::standStill,ped,10000);nextTask=now+8000;}
    }
};
PartnerUnit partnerUnit;
bool partnerSeatKept(Vehicle v,int s){return partnerUnit.reserved(v,s);}
bool partnerHurt(Ped p){return dutyPartner(p) && partnerUnit.hurt;}
// They stand by this person now: a frozen subject does not fight the cuffs with two officers there.
bool partnerCovers(Ped p){
    return p.valid() && partnerUnit.mode==PartnerUnit::Mode::Watch && partnerUnit.watched==p && partnerUnit.ready() &&
        closeTo(partnerUnit.ped,p,PartnerUnit::coverRange);
}
// PartnerCuff and PartnerSearch: the officer the prompt stood on. From the radio the backup officer on scene, else the partner.
std::wstring orderOfficer(const Request& r,Ped me){
    if(dutyPartner(r.target) || (!r.target.valid() && partnerUnit.ped.valid() && !responders.partnerReady(me)))
        return partnerUnit.command(r.action,me,r.shift,GetTickCount64());
    return responders.orderPartner(me,r.shift,r.action);
}
