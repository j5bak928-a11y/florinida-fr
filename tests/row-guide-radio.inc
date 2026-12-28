// The radio's side of a row that cannot work yet: dimmed, explained, and a route to a station point.
static void exerciseRowGuide(){
    closeRadio();releaseHold();phoneRequested=false;state=State::Available;positionNote.clear();
    patrol::captureActions=true;patrol::capturedAction.reset();
    const auto pick=[](const wchar_t* label){
        const auto& rows=choices(state);
        const auto row=std::find_if(rows.begin(),rows.end(),[&](const Choice& c){return std::wstring_view(c.label)==label;});
        require(row!=rows.end());selected=size_t(row-rows.begin());
    };
    const auto colour=[](const wchar_t* label){
        hud=&captureHud;drawn.clear();drawnColours.clear();paintMenu(testForeground());hud=nullptr;
        for(size_t i=0;i<drawn.size();++i)if(drawn[i]==label)return drawnColours[i];
        return 0u;
    };
    toggle(Page::Radio);menu=Page::Custody;
    patrol::guideForTest=[](patrol::Action a){return a==patrol::Action::Drag?patrol::RowGuide{L"Cuff someone first."}:patrol::RowGuide{};};
    pick(L"Cuff subject");
    require(colour(L"Walking escort") && colour(L"Walking escort")!=colour(L"Search stopped subject"));
    // The backup officer's orders follow the existing rows, so saved shortcuts keep their numbers.
    require(choices(state).size()==10 && std::wstring_view(choices(state)[6].label)==L"Release subject" && std::wstring_view(choices(state)[7].label)==L"Backup officer: cuff");
    pick(L"Walking escort");require(std::wstring_view(detail())==L"Cuff someone first.");
    // The script has the last word: the row is still sent.
    activate();require(patrol::capturedAction && patrol::capturedAction->action==patrol::Action::Drag);
    patrol::capturedAction.reset();positionNote.clear();
    // A station row out of reach: nothing is sent, the route goes on the map.
    patrol::guideForTest=[](patrol::Action){return patrol::RowGuide{L"The armory is 320 m north.",gps::Position{100.f,100.f,5.f}};};
    menu=Page::Armory;selected=0;
    const auto guide=[&]{gps::placed.reset();positionNote.clear();gpsStatus=gps::Result::Idle;activate();require(!patrol::capturedAction);};
    gps::placeResult=gps::Result::Set;guide();
    require(gps::placed && gps::placed->x==100.f && gps::placed->y==100.f && gpsStatus==gps::Result::Idle);
    require(positionNote==L"The armory is 320 m north. Route set on your map.");
    // A slow answer arrives through the usual poll and never counts as a call's route.
    gps::placeResult=gps::Result::Waiting;guide();require(guiding && positionNote==L"The armory is 320 m north.");
    finishGuide(gps::Result::TimedOut);
    require(!guiding && !assignedWaypoint && gpsStatus==gps::Result::Idle && positionNote==L"The armory is 320 m north. The route could not be set. Select the row again.");
    // The player's own waypoint and a call's route are never replaced.
    gps::placeResult=gps::Result::Set;gps::testPin=gps::Point{-900.f,40.f};guide();
    require(!gps::placed && positionNote==L"The armory is 320 m north. Clear your own waypoint for a route.");
    gps::testPin=gps::Point{100.f,100.f};guide();require(!gps::placed && positionNote==L"The armory is 320 m north. Route set on your map.");
    // A route this menu set earlier is its own to replace.
    guidePin=gps::Point{-900.f,40.f};gps::testPin=guidePin;guide();require(gps::placed && positionNote==L"The armory is 320 m north. Route set on your map.");
    gps::testPin.reset();assignedWaypoint=gps::Point{1.f,2.f};guide();
    require(!gps::placed && assignedWaypoint && positionNote==L"The armory is 320 m north. Your call keeps the map route.");
    assignedWaypoint.reset();
    // Driving off with a prisoner: the jail's distance and route once per ride, without a row.
    closeRadio();releaseHold();assignedWaypoint.reset();gps::testPin.reset();guidePin.reset();gps::placeResult=gps::Result::Set;gpsStatus=gps::Result::Idle;
    patrol::guideForTest=[](patrol::Action a){return a==patrol::Action::Book?patrol::RowGuide{L"The jail intake is 1.2 km north.",gps::Position{70.f,80.f,5.f}}:patrol::RowGuide{};};
    const auto ride=[](bool aboard){gps::placed.reset();notice.clear();guideToJail(aboard);return gps::placed.has_value();};
    state=State::Available;ride(false);
    require(ride(true) && gps::placed->x==70.f && notice==L"The jail intake is 1.2 km north. Route set on your map.");
    gpsStatus=gps::Result::Idle;require(!ride(true) && notice.empty());
    require(!ride(false) && ride(true)); // the next ride
    // On a call the call keeps the route: the icon is named, and the route follows once the call is cleared.
    ride(false);gpsStatus=gps::Result::Idle;guidePin.reset();state=State::Scene;
    require(!ride(true) && notice==L"The jail intake is 1.2 km north. Follow the lock icon on your map.");
    require(!ride(true) && notice.empty());
    state=State::Available;require(ride(true) && notice==L"The jail intake is 1.2 km north. Route set on your map.");
    ride(false);guidePin.reset();gpsStatus=gps::Result::Idle;notice.clear();noticeUntil=0;
    gps::placeResult.reset();patrol::guideForTest=nullptr;patrol::captureActions=false;positionNote.clear();
    menu=Page::Radio;selected=0;closeRadio();releaseHold();
    puts("Row guide: dimmed rows, their reason, and a station route that respects the player's waypoint and the call.");
}
