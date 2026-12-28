// The player's partner (patrol/partner.inc): joining at the station, following, riding along, orders, going down and
// leaving. A local native mock with explicit times, the harness call() restored at the end. Simulated only.
{
    static const Ped poMe{971,1},poMate{972,1},poSus{973,1},poDog{974,1};
    static const Vehicle poCar{975,1};
    static Vector3 poMePos{},poMatePos{},poSusPos{},poCarPos{},poPlaced{};
    static Ped poSeats[4]{};                       // seats -1..2 of poCar
    static float poCarSpeed=0.f,poPace=0.f;
    static uint64_t poCarModel=0x77ull,poMateModel=0;
    static int poCapacity=3;
    static bool poGone=false,poDead=false,poDown=false,poSeen=false,poCuffed=false,poEnterWorks=true,poFloor=true;
    static int poSpawns=0,poWalks=0,poEnters=0,poPuts=0,poLeaves=0,poWarpOuts=0,poPlaces=0,poTurns=0,poStands=0,poWanders=0,
        poReleases=0,poDeletes=0,poCuffWrites=0,poHealth=200;
    static Entity poWalkTo{};static int poEnterSeat=-2;
    const auto poOriginal=vh::runtime.call;const auto poSpawn=vh::runtime.spawnPed;
    const auto poSites=std::vector<Location>(std::begin(sites.rows[agency::selected.load()]),std::end(sites.rows[agency::selected.load()]));
    const auto poSuspect=suspect;const auto poOfficer=officer;const auto poStage=stage;const auto poCompliance=compliance;
    const auto poWaiting=waitingPrisoners;const auto poStops=otherStops;const auto poNotices=sceneNotices;const auto poTransport=transport;
    const int poPrisonerSeat=prisonerSeat;const bool poTasks=freezeOwnsTasks,poDuty=desired.duty,poOnline=online,poApplied=cuffApplied;
    const auto poSearched=std::exchange(evidenceDesk.searched,{});const auto poBags=std::exchange(evidenceDesk.open,{});const auto poFleet=lastFleetCar;
    const auto poAimed=aimed;aimed={};lastFleetCar={};
    waitingPrisoners.clear();otherStops.clear();suspect={};officer={};stage=Custody::None;transport={};prisonerSeat=-2;
    desired.duty=true;online=true;
    vh::runtime.call=[]()->uint64_t*{
        std::fill(std::begin(ret),std::end(ret),0);
        auto ent=[](size_t i){Entity e;if(args.size()>i+1){e.a=args[i];e.b=args[i+1];}return e;};
        auto giveF=[](float f){std::memcpy(ret,&f,sizeof f);};
        auto giveV=[](Vector3 p){std::memcpy(ret,&p,sizeof p);};
        auto giveE=[](Entity e){std::memcpy(ret,&e,sizeof e);};
        auto seatedIn=[](Entity e){for(const Ped& p:poSeats)if(p==e)return true;return false;};
        auto where=[&](Entity e){return e==poMe?poMePos:e==poMate?poMatePos:e==poSus?poSusPos:poCarPos;};
        const Entity e0=ent(0),e1=ent(2);
        switch(current){
            case 0x6471F11FF69D8A77ull:giveE(poMe);break;                                   // PLAYER_PED_ID
            case 0xD1F0E9882BD42914ull:ret[0]=e0==poMe || (e0==poMate && !poGone) || e0==poSus || e0==poCar || e0==poDog;break;
            case 0xD225B15A307E896Eull:ret[0]=e0!=poCar;break;                              // IS_ENTITY_A_PED
            case 0x18AFB44582A4E077ull:case 0x7736AFC7CCE82124ull:ret[0]=e0==poMate && poDead;break;
            case 0x73934974EDACB3CBull:ret[0]=e0==poMe;break;                               // IS_PED_A_PLAYER
            case 0x566D8862467FF9E2ull:ret[0]=e0!=poDog && e0!=poCar;break;                 // IS_PED_HUMAN
            case Responders::health:ret[0]=uint64_t(e0==poMate?poHealth:200);break;
            case Responders::maxHealth:ret[0]=200;break;
            case 0x6DEF2C9A2589560Cull:ret[0]=e0==poCar?poCarModel:e0==poMate?poMateModel:0x1234ull;break;
            case 0xE2DA35F466854298ull:ret[0]=seatedIn(e0);break;
            case 0xE5D157829F6B52FEull:if(seatedIn(e0))giveE(poCar);break;                  // vehicle in use
            case RecoveryUnit::isVehicle:ret[0]=e0==poCar;break;
            case 0x4C80A64DFE011982ull:ret[0]=!seatedIn(e0);break;                          // on foot
            case 0xEA19D1F9563AA0E3ull:ret[0]=uint64_t(poCapacity);break;                   // passenger capacity
            case 0x8F49AC9944BF22DDull:{const int s=static_cast<int>(args.at(2));if(e0==poCar && s>=-1 && s<=2)giveE(poSeats[s+1]);break;}
            case 0x355B131B1FAD3E4Eull:{const int s=static_cast<int>(args.at(2));ret[0]=e0==poCar && s>=-1 && s<=2 && !poSeats[s+1].valid();break;}
            case 0x5ACC207E04945AEFull:giveF(e0==poCar?poCarSpeed:0.f);break;
            case 0x6C660BB25792A0F9ull:giveV(where(e0));break;
            case 0xD3651963B68394E5ull:{Vector3 off{};std::memcpy(&off,&args.at(2),sizeof off);const auto at=where(e0);giveV({at.x+off.x,at.y+off.y,at.z+off.z,0});break;}
            case 0x4F1ED7B7E7660CD7ull:{Vector3 at{};std::memcpy(&at,&args.at(2),sizeof at);const auto from=where(e0);giveV({at.x-from.x,at.y-from.y,at.z-from.z,0});break;}
            case 0xD2DC5E5303200848ull:ret[0]=1;break;                                      // clear line of sight
            case 0x436EF97A8B1AA64Cull:ret[0]=e0==poSus && poCuffed;break;
            case 0x69182E8B867EFC85ull:expect(e0==poSus);++poCuffWrites;poCuffed=true;break;
            case Escort::ragdoll:ret[0]=e0==poMate && poDown;break;
            case custodyTaskStatus:ret[0]=7;break;
            case 0x805BFB3500369134ull:ret[0]=1;break;                                      // visible
            case FleetModel::loaded:case PartnerUnit::modelValid:ret[0]=1;break;
            case Responders::sphereVisible:ret[0]=poSeen;break;
            case Responders::approach:
                if(e0==poMate){++poWalks;poWalkTo=e1;std::memcpy(&poPace,&args.at(6),sizeof poPace);}
                break;
            case k9op::enterVehicle:expect(e0==poMate && e1==poCar);++poEnters;poEnterSeat=static_cast<int>(args.at(5));if(poEnterWorks)poSeats[poEnterSeat+1]=poMate;break;
            case 0x61E3F9C208A4F29Dull:expect(e0==poMate && e1==poCar);++poPuts;poSeats[static_cast<int>(args.at(4))+1]=poMate;break;
            case 0x5B6F41FD2C24319Eull:expect(e0==poMate);++poLeaves;break;
            case k9op::warpOut:expect(e0==poMate);++poWarpOuts;for(Ped& p:poSeats)if(p==poMate)p={};break;
            case k9op::placeAt:expect(e0==poMate);++poPlaces;std::memcpy(&poPlaced,&args.at(2),sizeof poPlaced);poMatePos=poPlaced;break;
            case 0xEEACAC53A52DC2BFull:if(e0==poMate)++poTurns;break;
            case k9op::standStill:if(e0==poMate)++poStands;break;
            case 0xD8B095E444631F88ull:if(e0==poMate)++poWanders;break;
            case TrafficStop::releaseTraffic:if(*reinterpret_cast<const Entity*>(args.at(0))==poMate)++poReleases;break;
            case PartnerUnit::removePed:expect(*reinterpret_cast<const Entity*>(args.at(0))==poMate);++poDeletes;poGone=true;for(Ped& p:poSeats)if(p==poMate)p={};break;
            default:
                if(current==CustodyClips::ready || current==CustodyClips::valid)ret[0]=1;
                break;
        }
        return ret;
    };
    vh::runtime.spawnPed=[](uint64_t model,Vector3 at,float,Ped* made)->BOOL{++poSpawns;poMateModel=model;poMatePos=at;poGone=false;*made=poMate;return TRUE;};
    const auto poFloorAt=partnerUnit.floorAt;
    partnerUnit.floorAt=[](gps::Position,float& z){z=0.f;return poFloor;};
    for(int i=0;i<SiteCount;++i)sites[Site(i)].set=false;
    sites[Locker]={true,{0,0,0}};
    ULONGLONG poNow=100000;
    const auto poTick=[&](ULONGLONG later){poNow+=later;partnerUnit.tick(poMe,true,shift,poNow);};
    const auto poSay=[&](Action a,Ped who={}){Request r{a,0,shift};r.target=who;return act(r,poMe);};
    const auto poLast=[&]{return sceneNotices.empty()?std::wstring{}:sceneNotices.back();};

    // Nobody yet, away from the station or in a car: no partner, and nothing is created.
    expect(!partnerUnit.ped.valid() && poSay(Action::PartnerWait)==L"You have no partner. Get one at the station.");
    poMePos={0,200.f,0,0};expect(poSay(Action::PartnerJoin)==L"Get your partner at the station.");poMePos={};
    poSeats[0]=poMe;expect(poSay(Action::PartnerJoin)==L"Exit the vehicle first.");poSeats[0]={};
    expect(!poSpawns);
    // At the station: the department's own officer steps up behind the player. One at a time.
    expect(poSay(Action::PartnerJoin)==L"Your partner is with you." && poSpawns==1 && poMateModel==agency::current().male);
    expect(partnerUnit.ped==poMate && dutyPartner(poMate) && poMatePos.y<0.f);
    expect(poSay(Action::PartnerJoin)==L"Your partner is already with you." && poSpawns==1);
    // Never somebody to freeze, search or send the dog at. EMS only once they are hurt.
    expect(serviceCrew(poMate) && !eligible(poMe,poMate,7.f) && !k9TargetEligible(poMe,poMate) && !Responders::patientAllowed(poMate,poMe));

    // On foot: close by they stand, further away they walk, far behind they run. Not a new order every tick.
    poMatePos={0,-2.f,0,0};poTick(300);poTick(3000);expect(!poWalks);
    poMatePos={0,-5.f,0,0};poTick(300);expect(poWalks==1 && poWalkTo==poMe && poPace<2.f);
    poTick(300);expect(poWalks==1);poTick(3000);expect(poWalks==2);
    poMatePos={0,-15.f,0,0};poTick(3000);expect(poWalks==3 && poPace>=2.5f);
    // Hopelessly behind: set down behind the player, only while neither spot is in view and on real ground.
    poMatePos={0,-90.f,0,0};poSeen=true;poTick(4000);expect(!poPlaces);
    poSeen=false;poFloor=false;poTick(4000);expect(!poPlaces);poFloor=true;
    poTick(4000);expect(poPlaces==1 && std::abs(poMatePos.y)<15.f && std::abs(poMatePos.y)>4.f);

    // Behind the wheel: they take the front passenger seat, kept for them from the first step.
    poMatePos={2.f,-1.f,0,0};poCarPos={0,0,0};poSeats[0]=poMe;poEnterWorks=false;
    poTick(3000);expect(poEnters==1 && poEnterSeat==0 && partnerSeatKept(poCar,0) && !partnerSeatKept(poCar,1));
    poTick(1000);expect(poEnters==1 && !poPuts);
    // Not in after a while: put in the seat, so nobody waits at the kerb.
    poTick(14000);expect(poPuts==1 && poSeats[1]==poMate);
    const int poWalked=poWalks;poTick(3000);poTick(3000);
    expect(partnerUnit.aboard && poWalks==poWalked && poEnters<=2 && poPuts==1);
    // The player gets out: they wait for the car to stand, then get out too. The door that sticks is not the end.
    poSeats[0]={};poCarSpeed=5.f;poTick(3000);expect(!poLeaves);
    poCarSpeed=0.f;poTick(3000);expect(poLeaves==1);poTick(1000);expect(poLeaves==1);
    poTick(4500);poTick(4500);expect(poLeaves==3 && !poWarpOuts);poTick(4500);expect(poWarpOuts==1 && !poSeats[1].valid());
    poTick(300);expect(!partnerUnit.aboard && partnerSeatKept(poCar,0)); // still theirs: a prisoner goes in the back
    {
        const auto poRear=nearestDoor(poMe,{poCar});
        expect(poRear.seat!=0);
    }
    // The prisoner in front already, or the dog: the next free seat.
    transport=poCar;prisonerSeat=0;suspect=poSus;stage=Custody::Seated;poEnterWorks=true;poSeats[0]=poMe;
    poTick(3000);poTick(300);expect(poEnterSeat==2 && poSeats[3]==poMate && partnerSeatKept(poCar,2) && !partnerSeatKept(poCar,0));
    transport={};prisonerSeat=-2;suspect={};stage=Custody::None;poSeats[3]={};
    // Driving off with them at the door: in at once. Further back: the player is told, once.
    poEnterWorks=false;poTick(3000);const int poPut=poPuts;poCarSpeed=8.f;poTick(300);expect(poPuts==poPut+1);
    for(Ped& p:poSeats)if(p==poMate)p={};
    poMatePos={0,-30.f,0,0};poTick(300);expect(poPuts==poPut+1 && poLast()==L"Your partner is still outside. Stop so they can get in.");
    const auto poTold=sceneNotices.size();poTick(3000);expect(sceneNotices.size()==poTold);
    // A motorcycle has no seat for them.
    poCarSpeed=0.f;poCarModel=k9op::bikes[0];partnerUnit.car={};poTick(3000);const int poTried=poEnters;poTick(12000);
    expect(poEnters==poTried && poLast()==L"No seat for your partner in this vehicle. They catch up when you stop and get out.");
    poCarModel=0x77ull;poSeats[0]={};poEnterWorks=true;

    // A two-seat car has one passenger door: a prisoner still gets it while the partner stands outside.
    poCapacity=1;partnerUnit.car={};poSeats[0]=poMe;poEnterWorks=false;poTick(3000);
    expect(poEnterSeat==0 && !partnerSeatKept(poCar,0));
    poSeats[1]=poMate;poTick(3000);expect(partnerUnit.aboard && partnerSeatKept(poCar,0));
    poSeats[0]=poSeats[1]={};poCapacity=3;poEnterWorks=true;poTick(300);

    // Wait here, then follow again.
    poMatePos={0,-10.f,0,0};
    expect(poSay(Action::PartnerWait)==L"Your partner waits here.");
    int poBefore=poWalks;poTick(3000);poTick(3000);expect(poWalks==poBefore && poStands>=1 && !partnerSeatKept(poCar,0));
    expect(poSay(Action::PartnerFollow)==L"Your partner is following you.");
    poTick(3000);expect(poWalks==poBefore+1);

    // Watch needs somebody in custody. They stand by them, turned to them, and that person does not fight the cuffs.
    expect(poSay(Action::PartnerWatch)==L"Nobody in custody to watch.");
    suspect=poSus;officer=poMe;stage=Custody::Stopped;freezeOwnsTasks=true;poSusPos={6.f,0,0,0};poMatePos={0,-2.f,0,0};
    expect(poSay(Action::PartnerWatch)==L"Your partner is watching the subject.");
    poTick(3000);expect(poWalkTo==poSus && !partnerCovers(poSus));
    poMatePos={4.5f,0,0,0};poTick(3000);expect(poTurns>=1 && partnerCovers(poSus) && !partnerCovers(poDog));
    // Once nobody is held any more they follow again.
    suspect={};stage=Custody::None;poTick(3000);expect(partnerUnit.mode==PartnerUnit::Mode::Follow && !partnerCovers(poSus));

    // Cuff and search, by the same rules as a backup officer. The prisoner stays the player's.
    poMatePos={0,-2.f,0,0};poMePos={};
    expect(poSay(Action::PartnerCuff,poMate)==L"Order someone to freeze first.");
    suspect=poSus;officer=poMe;stage=Custody::Stopped;freezeOwnsTasks=true;poCuffed=false;
    expect(poSay(Action::PartnerCuff,poMate)==L"Your partner is moving in to cuff the subject.");
    poTick(3000);expect(poWalkTo==poSus && !poCuffWrites);
    poMatePos={5.f,0,0,0};poTick(500);poTick(500);expect(!poCuffWrites);poTick(1300);
    expect(poCuffWrites==1 && stage==Custody::Arresting && cuffApplied && partnerCuffs && officer==poMe);
    stage=Custody::Cuffed;poTick(500);expect(!partnerUnit.order);
    expect(poSay(Action::PartnerSearch)==L"Your partner is moving in to search the subject."); // from the radio, with no backup officer around
    poTick(500);poTick(500);poTick(1300);
    expect(!partnerUnit.order && evidenceDesk.before(poSus,evidence::Person) && poLast().rfind(L"Your partner's search found: ",0)==0);
    // They cannot get there: the order ends and says so.
    evidenceDesk.searched.clear();poMatePos={0,-20.f,0,0};
    poSay(Action::PartnerSearch,poMate);poTick(500);expect(partnerUnit.order && partnerUnit.orderUntil>GetTickCount64()+40000);
    partnerUnit.orderUntil=1;poTick(500);
    expect(!partnerUnit.order && poLast()==L"Your partner could not reach the subject.");

    // Walk-up prompts: turned to them and close, one next step at a time, behind the player's own subject.
    {
        const auto beside=[&]{return walkUpTarget(poMe,shift,true);};
        const auto offers=[&](Action a,const char* caption){
            const auto h=beside();
            return h.action==a && h.ped==poMate && h.walkUp && h.native && !strcmp(WorldInteraction::walkUpLabel(h),caption);
        };
        evidenceDesk.open.clear(); // what their search found comes before the K9 and the partner
        partnerUnit.mode=PartnerUnit::Mode::Follow;sites[Locker].set=false;
        poMePos={};poMatePos={0,1.8f,0,0};poSusPos={5.f,0,0,0};poCuffed=false;stage=Custody::Stopped;
        expect(offers(Action::PartnerCuff,"Partner: cuff them"));
        {const auto r=walkUpRequest(beside());expect(r && r->action==Action::PartnerCuff && r->target==poMate);}
        poMatePos={0,-1.8f,0,0};expect(beside().action==Action::Release);   // behind the player's back
        poMatePos={0,3.5f,0,0};expect(beside().action==Action::Release);    // out of reach
        poMatePos={0,1.8f,0,0};poSusPos={1.2f,0,0,0};expect(beside().action==Action::Cuff && beside().ped==poSus);
        poSusPos={5.f,0,0,0};stage=Custody::Cuffed;poCuffed=true;
        expect(offers(Action::PartnerSearch,"Partner: search them"));
        evidenceDesk.remember(poSus,evidence::Person,L"Nothing found.");
        expect(offers(Action::PartnerWatch,"Partner: watch prisoner"));
        const auto watch=beside();
        partnerUnit.mode=PartnerUnit::Mode::Watch;expect(offers(Action::PartnerFollow,"Partner: follow me"));
        suspect={};stage=Custody::None;poCuffed=false;partnerUnit.mode=PartnerUnit::Mode::Follow;
        expect(offers(Action::PartnerWait,"Partner: wait here"));
        {const auto r=walkUpRequest(beside());expect(r && act(*r,poMe)==L"Your partner waits here.");}
        expect(offers(Action::PartnerFollow,"Partner: follow me"));
        aimed=poMate;expect(offers(Action::PartnerFollow,"Partner: follow me"));aimed={};
        const FieldHint nothing{},casualty{Action::RequestEMS,poSus,{},L"Call EMS for this person",shift};
        expect(walkUpWins(watch,nothing) && !walkUpWins(watch,casualty) && walkUpWins(beside(),nothing) && !walkUpWins(beside(),casualty));
        // An order under way, or sitting in the car: nothing to press.
        partnerUnit.order=Action::PartnerSearch;expect(beside().action==Action::Release);partnerUnit.order.reset();
        partnerUnit.mode=PartnerUnit::Mode::Follow;
    }

    // Knocked down for a moment is nothing. Staying down: EMS may treat them, and orders wait.
    poMePos={};poMatePos={0,2.f,0,0};poDown=true;poTick(500);const auto poQuiet=sceneNotices.size();
    poDown=false;poTick(500);expect(!partnerHurt(poMate) && sceneNotices.size()==poQuiet);
    poDown=true;poHealth=20;poTick(500);poTick(2500);
    expect(partnerHurt(poMate) && poLast()==L"Your partner is down. Call EMS." && Responders::patientAllowed(poMate,poMe) && Responders::resettablePatient(poMate));
    expect(serviceCrew(poMate) && !eligible(poMe,poMate,7.f) && poSay(Action::PartnerWait)==L"Your partner is hurt. Call EMS first.");
    {const auto poHint=resolveField(poMe,shift,{},false,Entity(poMate));expect(poHint.action==Action::RequestEMS && poHint.ped==poMate);}
    poBefore=poWalks;poMatePos={0,-20.f,0,0};poTick(3000);expect(poWalks==poBefore);
    poDown=false;poHealth=200;poTick(500);expect(partnerHurt(poMate));poTick(2000);
    expect(!partnerHurt(poMate) && poLast()==L"Your partner is back on their feet.");
    poTick(3000);expect(poWalks>poBefore && !Responders::patientAllowed(poMate,poMe));

    // Sent home on foot they walk off. In the car they get out first.
    poSeats[1]=poMate;poSeats[0]=poMe;poTick(500);expect(poSay(Action::PartnerLeave)==L"Stop and let your partner out first." && partnerUnit.ped==poMate);
    poSeats[0]=poSeats[1]={};poTick(500);
    expect(poSay(Action::PartnerLeave)==L"Your partner went back to the station." && poWanders==1 && poReleases==1 && !poDeletes);
    expect(!partnerUnit.ped.valid() && !dutyPartner(poMate) && !serviceCrew(poMate) && !partnerSeatKept(poCar,0));
    // Off duty or a new shift: released on foot, never left sitting in the player's car.
    sites[Locker]={true,{0,0,0}};
    poSay(Action::PartnerJoin);partnerUnit.tick(poMe,false,shift,poNow+=500);expect(!partnerUnit.ped.valid() && poReleases==2);
    poSay(Action::PartnerJoin);poSeats[1]=poMate;partnerUnit.tick(poMe,true,shift+1,poNow+=500);expect(!partnerUnit.ped.valid() && poDeletes==1);
    // Killed: said once, the body is left to the coroner.
    poSay(Action::PartnerJoin);poDead=true;poTick(500);
    expect(!partnerUnit.ped.valid() && poReleases==3 && poLast()==L"Officer down. Your partner was killed.");poDead=false;
    // Gone without a trace: forgotten without touching the handle.
    poSay(Action::PartnerJoin);poGone=true;poTick(500);expect(!partnerUnit.ped.valid() && poReleases==3 && poDeletes==1);poGone=false;

    // The radio rows say what is missing.
    {
        const auto view=custodyView;
        CustodyView v{shift};v.rider=false;custodyView=v;
        for(auto a:{Action::PartnerFollow,Action::PartnerWait,Action::PartnerWatch,Action::PartnerLeave})expect(rowGuide(a,{}).why==L"You have no partner. Get one at the station.");
        expect(rowGuide(Action::PartnerJoin,gps::Position{0,3.f,0}).why.empty());
        const auto away=rowGuide(Action::PartnerJoin,gps::Position{0,-300.f,0});expect(away.why==L"The locker is 300 m north." && away.go);
        expect(rowGuide(Action::PartnerCuff,{}).why==L"Request patrol backup first.");
        v.rider=true;custodyView=v;
        expect(rowGuide(Action::PartnerJoin,gps::Position{0,3.f,0}).why==L"Your partner is already with you." && rowGuide(Action::PartnerWait,{}).why.empty());
        expect(rowGuide(Action::PartnerWatch,{}).why==L"Nobody in custody to watch." && rowGuide(Action::PartnerCuff,{}).why==L"Order someone to freeze first.");
        expect(rowGuide(Action::PartnerTransport,{}).why==L"Request patrol backup first.");
        v.any=v.loose=true;custodyView=v;expect(rowGuide(Action::PartnerCuff,{}).why.empty() && rowGuide(Action::PartnerWatch,{}).why.empty());
        custodyView={shift+1};expect(rowGuide(Action::PartnerWait,{}).why.empty() && rowGuide(Action::PartnerJoin,gps::Position{0,3.f,0}).why.empty());
        custodyView=view;
    }
    // A department with its own duty point: "Ride with partner" there, once on duty and without one.
    if(ownPoints()){
        sites[Locker].set=false;sites[Duty]={true,{0,0,0}};poMePos={};
        const auto h=walkUpTarget(poMe,shift,true);
        expect(h.action==Action::PartnerJoin && h.placed && !strcmp(WorldInteraction::walkUpLabel(h),"Ride with partner"));
        expect(walkUpRequest(h) && act(*walkUpRequest(h),poMe)==L"Your partner is with you.");
        poMatePos={0,-2.f,0,0};expect(walkUpTarget(poMe,shift,true).action==Action::Release);
        partnerUnit.clear("test");
    }

    partnerUnit.floorAt=poFloorAt;partnerUnit=PartnerUnit{};partnerHandle={};
    for(int i=0;i<SiteCount;++i)sites[Site(i)]=poSites[i];
    suspect=poSuspect;officer=poOfficer;stage=poStage;compliance=poCompliance;waitingPrisoners=poWaiting;otherStops=poStops;sceneNotices=poNotices;
    transport=poTransport;prisonerSeat=poPrisonerSeat;freezeOwnsTasks=poTasks;desired.duty=poDuty;online=poOnline;cuffApplied=poApplied;partnerCuffs=false;
    evidenceDesk.searched=poSearched;evidenceDesk.open=poBags;lastFleetCar=poFleet;aimed=poAimed;
    vh::runtime.spawnPed=poSpawn;vh::runtime.call=poOriginal;
    puts("Partner: joins at the station, follows, rides in front, cuffs, searches, watches and waits, EMS when down.");
}
