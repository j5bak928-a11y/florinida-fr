// Walk-up prompts beside our own people, inside radial-targets.inc's prisoner scene: officer on foot, one cuffed
// prisoner 1.5 m away, nobody aimed at. Simulated only.
{
    const auto wuShift=shift;
    const auto wuAt=[&](Ped focus={}){aimed=focus;return walkUpTarget(player,shift,true);};
    const auto wuNone=[&](Ped focus={}){return wuAt(focus).action==Action::Release;};
    const auto wuEvidenceOpen=std::exchange(evidenceDesk.open,{}); // what an earlier search left on this person
    const auto wuFleet=lastFleetCar;
    aimed={};
    // Cuffed beside the officer: Search once, sent like the wheel's Search, which needs no aim.
    const auto wuSearched=std::exchange(evidenceDesk.searched,{});
    const auto wuSearch=wuAt();
    expect(wuSearch.action==Action::Search && wuSearch.ped==civilian && wuSearch.walkUp && wuSearch.native && !strcmp(WorldInteraction::walkUpLabel(wuSearch),"Search (hold)"));
    {
        const auto wuAsk=walkUpRequest(wuSearch);
        expect(wuAsk && wuAsk->action==Action::Search && wuAsk->target==civilian && wuAsk->aimed && wuAsk->fromWheel && !wuAsk->fromField);
        expect(act(*wuAsk,player).rfind(L"Search found: ",0)==0);
        evidenceDesk.open.clear();
    }
    // Then Escort, sent the same way.
    auto wuEscort=wuAt();
    expect(wuEscort.action==Action::Drag && wuEscort.ped==civilian && wuEscort.walkUp && wuEscort.native && !wuEscort.placed && wuEscort.generation==wuShift);
    auto wuSent=walkUpRequest(wuEscort);
    expect(wuSent && wuSent->action==Action::Drag && wuSent->target==civilian && wuSent->aimed && wuSent->fromWheel && !wuSent->fromWorld && !wuSent->fromField);
    // Aiming (LT) brings the full list instead. Out of reach, in a car or off duty there is no prompt.
    expect(wuNone(civilian) && wuNone(whOther));aimed={};
    followerPosition.x=2.6f;expect(wuNone());followerPosition.x=1.5f;
    officerCar=whCar;expect(wuNone());officerCar={};
    expect(walkUpTarget(player,shift,false).action==Action::Release);
    // At the jail intake the same prisoner is booked, through the radio's charge form.
    sites[Jail]={true,{0,0,0}};
    const auto wuBook=wuAt();
    expect(wuBook.action==Action::Book && wuBook.ped==civilian && !walkUpRequest(wuBook));
    // Looking at the car or at the prisoner is no reason to hide it. Another person in focus is.
    aimed={};
    {
        const auto wuBookAt=[&](Entity focus){aimed=Ped{focus.a,focus.b};return walkUpTarget(player,shift,true);};
        notAPed=whCar.a;expect(wuBookAt(whCar).action==Action::Book);notAPed=0;
        expect(wuBookAt(civilian).action==Action::Book && wuBookAt(whOther).action!=Action::Book);
        aimed={};
    }
    sites[Jail].set=false;
    // A frozen person: Cuff, only for the exact person under the order.
    stage=Custody::Stopped;freezeOwnsTasks=true;cuffs=false;
    const auto wuCuff=wuAt();
    expect(wuCuff.action==Action::Cuff && wuCuff.ped==civilian);
    wuSent=walkUpRequest(wuCuff);
    expect(wuSent && wuSent->target==civilian && wuSent->aimed && wuSent->fromFocus && !wuSent->fromWheel);
    officer=whOther;expect(wuNone());officer=player;
    followerPosition.x=2.6f;expect(wuNone());followerPosition.x=1.5f;
    stage=Custody::Arresting;expect(wuNone());
    stage=Custody::Fled;expect(wuNone());
    stage=Custody::None;expect(wuNone()); // never frozen: a stranger still needs aim
    // Escorting: Seat at a free door, nothing otherwise, so "Stop escort" stays where it was.
    cuffs=true;stage=Custody::Cuffed;
    expect(custody(Action::Drag,player,civilian,true,{},{},0,true)==L"Walking escort requested." && stage==Custody::Dragging);
    expect(wuNone());
    {
        const auto wuStood=officerPosition;const auto wuSeats=std::exchange(passengers,3);const auto wuPad=std::exchange(padPosition,Vector3{});
        lastFleetCar=car;officerPosition={-1,-1,0,0};
        const auto wuSeat=wuAt();
        expect(wuSeat.action==Action::Seat && wuSeat.ped==civilian && wuSeat.car==car && wuSeat.key==1);
        wuSent=walkUpRequest(wuSeat);
        expect(wuSent && wuSent->target==civilian && wuSent->doorCar==car && wuSent->key==1 && wuSent->aimed && !wuSent->fromWheel);
        // At the intake the car door no longer matters: Book.
        sites[Jail]={true,{0,0,0}};expect(wuAt().action==Action::Book);sites[Jail].set=false;
        expect(wuNone(civilian));aimed={}; // aiming brings "Stop escort" back at the door
        officerPosition=wuStood;passengers=wuSeats;padPosition=wuPad;lastFleetCar=wuFleet;
    }
    playerEscort.stop();stage=Custody::Cuffed;cuffs=true;
    // Which prompt shows: a casualty before Cuff and Escort, never before Seat or Book; the driver's licence before places.
    FieldHint wuPlace{Action::StationPoint,{},{},L"Walk-up",wuShift,true};wuPlace.walkUp=wuPlace.placed=true;
    FieldHint wuSeatHint=wuEscort;wuSeatHint.action=Action::Seat;
    const FieldHint wuNothing{},wuCasualty{Action::RequestEMS,whOther,{},L"Call EMS for this person",wuShift};
    const FieldHint wuLicense{Action::AskID,whOther,whCar,L"Request driver's license",wuShift,true};
    const FieldHint wuID{Action::AskID,whOther,{},L"Ask this person for ID",wuShift},wuTow{Action::MarkTowVehicle,{},whCar,L"Mark vehicle for tow",wuShift,true};
    expect(!walkUpWins(wuNothing,wuID) && walkUpWins(wuEscort,wuNothing) && walkUpWins(wuEscort,wuID) && walkUpWins(wuPlace,wuTow) && walkUpWins(wuPlace,wuID));
    expect(!walkUpWins(wuSearch,wuCasualty) && walkUpWins(wuSearch,wuNothing) && walkUpWins(wuSearch,wuTow));
    expect(!walkUpWins(wuEscort,wuCasualty) && !walkUpWins(wuCuff,wuCasualty) && walkUpWins(wuSeatHint,wuCasualty) && walkUpWins(wuBook,wuCasualty));
    expect(!walkUpWins(wuPlace,wuLicense) && !walkUpWins(wuPlace,wuCasualty) && walkUpWins(wuCuff,wuLicense));
    // The radio takes a page press once, within a second, in the same shift.
    const auto wuHand=[&](const FieldHint& h,ULONGLONG when){std::lock_guard<std::mutex> lock(gate);walkUpPress=h;walkUpPressAt=when;};
    wuHand(wuBook,GetTickCount64());expect(takeWalkUp().ped==civilian && takeWalkUp().action==Action::Release);
    wuHand(wuBook,GetTickCount64()-1500);expect(takeWalkUp().action==Action::Release);
    auto wuOld=wuBook;wuOld.generation=wuShift+1;wuHand(wuOld,GetTickCount64());expect(takeWalkUp().action==Action::Release);
#include "walk-up-more.inc"
    suspect=civilian;officer=player;stage=Custody::Cuffed;cuffs=true;freezeOwnsTasks=false;aimed={};officerPosition={};followerPosition={1.5f,0,0,0};
    playerEscort={};cuffedHold={};evidenceDesk.open=wuEvidenceOpen;evidenceDesk.searched=wuSearched;
    puts("Walk-up prompts: Cuff, Escort, Seat and Book without aim, one at a time; aim, reach, order and shift respected.");
}
