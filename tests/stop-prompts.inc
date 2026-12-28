// Prompts around the stopped car, by where the officer stands. Inside evidence.inc's scene: the stopped car at the
// origin facing +y, its driver in the left seat, nobody aimed at. Simulated only.
{
    const bool spParked=std::exchange(trafficStop.parked,true),spOut=std::exchange(trafficStop.driverOrderedOut,false);
    const auto spGen=std::exchange(trafficStop.generation,shift);const auto spStood=evAt;const bool spDuty=std::exchange(desired.duty,true);
    evidenceDesk.clear();evidenceDesk.forced=99;evSeated=true;stopSeen={};
    const auto spAt=[&](float x,float y){evAt={x,y,0,0};return walkUpTarget(evMe,shift,true);};
    const auto spWindow=[&]{return spAt(-1.2f,.3f);};
    const auto spSays=[](const FieldHint& h,const char* text){const char* got=WorldInteraction::walkUpLabel(h);return got && !strcmp(got,text);};
    const FieldHint spLicence{Action::AskID,evDriver,evCar,L"Request driver's license",shift,true};
    const FieldHint spHurt{Action::RequestEMS,evDriver,{},L"Call EMS for this person",shift};
    // The licence is the first step at the window and keeps its own prompt. Then the breath test.
    expect(spWindow().action==Action::Release);
    stopSeen.licences.push_back(evDriver);
    auto spNow=spWindow();
    expect(spNow.action==Action::BreathTest && spNow.ped==evDriver && spNow.walkUp && spSays(spNow,"Breath test"));
    expect(walkUpWins(spNow,spLicence) && !walkUpWins(spNow,spHurt));
    {const auto r=walkUpRequest(spNow);expect(r && r->action==Action::BreathTest && r->target==evDriver);}
    // Under the limit: the stop can end. The press is pinned to this stop.
    stopSeen.blown=evDriver;stopSeen.bac=3;spNow=spWindow();
    expect(spNow.action==Action::EndTrafficStop && spSays(spNow,"End the stop (hold)") && walkUpWins(spNow,spLicence) && !walkUpWins(spNow,spHurt));
    {const auto r=walkUpRequest(spNow);expect(r && r->fromWheel && r->target==evDriver && r->doorCar==evCar && !wheelStale(*r));
     trafficStop.vehicle=evOwn;expect(r && wheelStale(*r));trafficStop.vehicle=evCar;}
    // Over the limit, or a court ticket refused twice: out of the car instead.
    stopSeen.bac=8;expect(spWindow().action==Action::DriverOut);
    stopSeen.blown={};stopSeen.ticketed=evDriver;stopSeen.refused=true;expect(spWindow().action==Action::DriverOut);
    stopSeen.refused=false;expect(spWindow().action==Action::EndTrafficStop);
    // A printed ticket comes before all of it, also with the driver standing outside.
    stopSeen={};ticketDesk.order.id=7;ticketDesk.order.driver=evDriver;ticketDesk.generation=shift;
    spNow=spWindow();expect(spNow.action==Action::ServeTicket && spSays(spNow,"Hand over the ticket") && walkUpWins(spNow,spLicence) && walkUpRequest(spNow)->action==Action::ServeTicket);
    ticketDesk.asked=1;expect(spWindow().action==Action::Release);ticketDesk.order={};ticketDesk.asked=0;ticketDesk.generation=0;
    // One step back, behind the window: the driver's door.
    spNow=spAt(-1.2f,-1.f);
    expect(spNow.action==Action::DriverOut && spNow.placed && spNow.at.x<0 && spSays(spNow,"Ask driver out") && walkUpWins(spNow,spLicence));
    {const auto r=walkUpRequest(spNow);expect(r && r->action==Action::DriverOut && r->fromWheel && r->target==evDriver && r->doorCar==evCar);}
    // The far side searches the cabin and the back the trunk, each until it was done.
    spNow=spAt(1.3f,.3f);
    expect(spNow.action==Action::SearchVehicle && spNow.car==evCar && spNow.placed && spNow.at.x>0 && spSays(spNow,"Search the car (hold)") && !walkUpWins(spNow,spHurt));
    {const auto r=walkUpRequest(spNow);expect(r && r->fromWheel && r->doorCar==evCar && !wheelStale(*r));}
    // A passenger who has not shown ID yet comes first.
    {const Ped spGuest{986,1};const FieldHint spAsk{Action::AskID,spGuest,evCar,L"Request passenger ID",shift};
     expect(!walkUpWins(spNow,spAsk));stopSeen.licences.push_back(spGuest);expect(walkUpWins(spNow,spAsk));stopSeen.licences.clear();}
    // Told no once: the prompt says what the next press means.
    evidenceDesk.searchCar(evMe,evCar);expect(evidenceDesk.searched.empty() && spSays(spAt(1.3f,.3f),"Search without consent (hold)"));
    evidenceDesk.consents.clear();evidenceDesk.forced=0;evidenceDesk.searchCar(evMe,evCar);evidenceDesk.open.clear();found();
    expect(spAt(1.3f,.3f).action==Action::Release);
    spNow=spAt(0,-3.f);expect(spNow.action==Action::SearchVehicle && spNow.at.y<-2.f && spSays(spNow,"Search the trunk (hold)"));
    evidenceDesk.searchCar(evMe,evCar);evidenceDesk.open.clear();found();expect(spAt(0,-3.f).action==Action::Release);
    // The driver is out: their side of the car searches too, then ends the stop.
    evSeated=false;trafficStop.driverOrderedOut=true;expect(spWindow().action==Action::EndTrafficStop);
    evidenceDesk.searched.clear();expect(spWindow().action==Action::SearchVehicle);
    // Not a parked stop, a pursuit, too far, or someone else in focus: nothing.
    trafficStop.parked=false;expect(spWindow().action==Action::Release);trafficStop.parked=true;
    trafficStop.pursuit=true;expect(spWindow().action==Action::Release);trafficStop.pursuit=false;
    expect(spAt(-8.f,.3f).action==Action::Release);
    trafficStop.parked=spParked;trafficStop.driverOrderedOut=spOut;trafficStop.generation=spGen;evAt=spStood;desired.duty=spDuty;
    evidenceDesk.clear();evidenceDesk.forced=99;evSeated=false;stopSeen={};
    puts("Stop prompts: licence, breath test, ticket, driver out, cabin, trunk and end of stop by position.");
}
