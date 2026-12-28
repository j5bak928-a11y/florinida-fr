// More prompts beside our own people, inside walk-up.inc's scene and helpers: a loose suspect, a seated prisoner and
// the K9. Simulated only.
{
    const auto wmSays=[](const FieldHint& h,const char* text){const char* got=WorldInteraction::walkUpLabel(h);return got && !strcmp(got,text);};
    const auto wmPeds=incidentPeds;const auto wmReleased=releasedFromStop;const auto wmOut=trafficStop.orderedOut;
    // Freeze without aim: only a suspect of ours, in front of the officer and near. A stranger still needs aim.
    stage=Custody::None;suspect={};officer={};cuffs=false;officerPosition={};followerPosition={0,3.f,0,0};
    expect(wuNone());
    incidentPeds[0]=civilian;releasedFromStop[0]=false;
    auto wmNow=wuAt();
    expect(wmNow.action==Action::Freeze && wmNow.ped==civilian && wmNow.walkUp && wmSays(wmNow,"Freeze") && walkUpWins(wmNow,wuID) && !walkUpWins(wmNow,wuCasualty));
    expect(wuNone(civilian) && wuNone(whOther));aimed={}; // aiming keeps the full list
    followerPosition={0,-3.f,0,0};expect(wuNone());followerPosition={0,4.5f,0,0};expect(wuNone());followerPosition={0,3.f,0,0};
    hasSight=false;expect(wuNone());hasSight=true;
    releasedFromStop[0]=true;expect(wuNone());releasedFromStop[0]=false; // let go: not wanted again
    {
        const auto r=walkUpRequest(wmNow);
        expect(r && r->action==Action::Freeze && r->target==civilian && r->aimed && r->fromWheel);
        followerPosition={0,-3.f,0,0};expect(act(*r,player)==L"Target changed or out of reach." && stage==Custody::None);followerPosition={0,3.f,0,0};
        expect(act(*r,player)==L"Freeze order issued." && stage==Custody::Stopped && suspect==civilian);
        expect(wuNone()); // already under the order
        custody(Action::Release,player);
    }
    incidentPeds=wmPeds;releasedFromStop=wmReleased;suspect={};officer={};stage=Custody::None;aimed={};
    trafficStop.orderedOut.push_back(civilian);expect(wuAt().action==Action::Freeze);trafficStop.orderedOut=wmOut;expect(wuNone());
    stage=Custody::Fled;suspect=civilian;officer=player;expect(wuAt().action==Action::Freeze); // broke free earlier

    // A seated prisoner: out again from their own door, still cuffed and in custody.
    stage=Custody::Cuffed;cuffs=true;followerPosition={1.5f,0,0,0};
    {
        const auto wmSeats=std::exchange(passengers,3);const auto wmPad=std::exchange(padPosition,Vector3{});const auto wmFleet=std::exchange(lastFleetCar,car);
        stage=Custody::Seated;transport=car;prisonerSeat=2;occupied=2;seated=civilian;followerPosition={.5f,-.8f,0,0};
        officerPosition={1.4f,-.9f,0,0};seatedAt=GetTickCount64();expect(wuNone());seatedAt=0;wmNow=wuAt(); // just seated: a second press must not undo it
        expect(wmNow.action==Action::Unseat && wmNow.ped==civilian && wmNow.car==car && wmSays(wmNow,"Take prisoner out") && !walkUpWins(wmNow,wuCasualty) && walkUpWins(wmNow,wuTow));
        officerPosition={-1.4f,-.9f,0,0};expect(wuNone());   // the other side
        officerPosition={1.4f,.8f,0,0};expect(wuNone());     // the front door stays the game's own
        officerPosition={1.4f,-.9f,0,0};
        const auto r=walkUpRequest(wmNow);const auto wmExits=passengerExits;
        expect(r && r->action==Action::Unseat && r->target==civilian && r->doorCar==car);
        officerPosition={-1.4f,-.9f,0,0};expect(act(*r,player)==L"Stand at the prisoner's door." && stage==Custody::Seated && passengerExits==wmExits);officerPosition={1.4f,-.9f,0,0};
        expect(act(*r,player)==L"Prisoner getting out. Stay with them." && stage==Custody::Cuffed && passengerExits==wmExits+1 && suspect==civilian && cuffs);
        expect(!transport.valid() && prisonerSeat==-2 && cuffedHold.check && cuffedHold.leavingSeat);
        // A prisoner set aside in the car while another one is dealt with is taken out the same way.
        WaitingPrisoner wmKept{};wmKept.person=civilian;wmKept.owner=player;wmKept.car=car;wmKept.seat=2;
        suspect={};officer={};stage=Custody::None;cuffedHold={};waitingPrisoners.push_back(wmKept);
        wmNow=wuAt();expect(wmNow.action==Action::Unseat && wmNow.ped==civilian);
        expect(act(*walkUpRequest(wmNow),player)==L"Prisoner getting out. Stay with them." && stage==Custody::Cuffed && suspect==civilian && waitingPrisoners.empty());
        occupied=-2;seated={};transport={};prisonerSeat=-2;cuffedHold={};passengers=wmSeats;padPosition=wmPad;lastFleetCar=wmFleet;
    }
    // The K9, last of all: stay and follow beside it, in and out at the rear half of the patrol car.
    {
        const auto wmDog=k9.dog;const auto wmHandler=k9.handler;const auto wmSerial=k9.serial;const auto wmMode=k9.mode;const bool wmFoot=k9.dogOnFoot;
        const auto wmPad=padPosition;const auto wmFleet=lastFleetCar;const auto wmRide=k9.ride.phase;const auto wmUnit=k9.ride.unit;const auto wmBags=evidenceDesk.bags;
        const Ped wmHound{91,1}; // at the origin
        stage=Custody::None;suspect={};officer={};cuffs=false;followerPosition={0,30.f,0,0};lastFleetCar={};
        k9.dog=wmHound;k9.handler=player;k9.serial=12;k9.mode=K9Unit::Mode::Follow;k9.dogOnFoot=true;const auto wmHandle=std::exchange(k9Handle,wmHound);
        officerPosition={0,-1.5f,0,0};wmNow=wuAt();
        expect(wmNow.action==Action::K9Stay && wmNow.ped==wmHound && wmSays(wmNow,"K9: stay") && walkUpWins(wmNow,wuID) && !walkUpWins(wmNow,wuLicense) && !walkUpWins(wmNow,wuCasualty) && !walkUpWins(wmNow,wuTow));
        {const auto r=walkUpRequest(wmNow);expect(r && r->fromK9 && r->k9Dog==wmHound && r->key==12);}
        expect(wuAt(wmHound).action==Action::K9Stay);aimed={};
        officerPosition={0,1.5f,0,0};expect(wuNone());officerPosition={0,-3.f,0,0};expect(wuNone()); // behind the officer, or too far
        officerPosition={0,-1.5f,0,0};k9.mode=K9Unit::Mode::Stay;expect(wuAt().action==Action::K9Recall && wmSays(wuAt(),"K9: follow"));
        k9.leaving=L"";expect(wuNone());k9.leaving=nullptr;k9.mode=K9Unit::Mode::Follow;
        // At the car's rear door: load. At the front door nothing, so F still gets in.
        lastFleetCar=car;padPosition={};evidenceDesk.bags=EvidenceDesk::fullBags;
        officerPosition={1.4f,-1.2f,0,0};wmNow=wuAt();expect(wmNow.action==Action::K9Enter && wmNow.placed && wmSays(wmNow,"Load K9"));
        officerPosition={0,-3.2f,0,0};expect(wuAt().action==Action::K9Enter);
        officerPosition={-1.4f,.4f,0,0};expect(wuNone());
        k9.dogOnFoot=false;k9.ride.phase=K9Ride::Phase::Aboard;k9.ride.unit=car;
        officerPosition={1.4f,-1.2f,0,0};wmNow=wuAt();expect(wmNow.action==Action::K9Exit && wmSays(wmNow,"Let K9 out"));
        {const auto r=walkUpRequest(wmNow);expect(r && r->action==Action::K9Exit && r->fromK9);}
        k9.dog={};expect(wuNone());
        k9Handle=wmHandle;k9.dog=wmDog;k9.handler=wmHandler;k9.serial=wmSerial;k9.mode=wmMode;k9.dogOnFoot=wmFoot;k9.ride.phase=wmRide;k9.ride.unit=wmUnit;
        padPosition=wmPad;lastFleetCar=wmFleet;evidenceDesk.bags=wmBags;officerPosition={};
    }
    puts("Walk-up prompts: Freeze for our own suspects, prisoner out of the car and K9 orders without aim.");
}
