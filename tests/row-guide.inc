// Why a radio row cannot work yet and where to go for it, inside walk-up.inc's scene. Simulated only.
{
    const auto rgView=custodyView;std::array<Location,SiteCount> rgSites{};
    for(int i=0;i<SiteCount;++i)rgSites[i]=sites[i];
    desired.duty=true;online=true;
    const auto rgAt=[&](CustodyView v){v.generation=shift;custodyView=v;};
    const auto why=[](Action a,std::optional<gps::Position> here={}){return rowGuide(a,here).why;};
    // Nobody under an order: each row says what comes first. Cuff and Freeze find their own person.
    rgAt({});
    expect(why(Action::Search)==L"Order someone to freeze first, then search them.");
    for(auto a:{Action::Drag,Action::Seat,Action::Pickup,Action::Book})expect(why(a)==L"Cuff someone first.");
    expect(why(Action::Release)==L"Nobody is under your orders.");
    for(auto a:{Action::Cuff,Action::Freeze,Action::RequestEMS,Action::RequestGround})expect(why(a).empty());
    // Frozen: searched or released, not transported. Cuffed: everything.
    rgAt({0,true,false});expect(why(Action::Search).empty() && why(Action::Release).empty() && !why(Action::Seat).empty());
    rgAt({0,true,true});
    for(auto a:{Action::Search,Action::Drag,Action::Seat,Action::Pickup,Action::Release,Action::Book})expect(why(a).empty());
    // Orders for a backup officer need the officer first, then the person.
    for(auto a:{Action::PartnerCuff,Action::PartnerSearch,Action::PartnerTransport})expect(why(a)==L"Request patrol backup first.");
    CustodyView rgPartner{0,true,false,true,true};
    rgAt(rgPartner);expect(why(Action::PartnerCuff).empty() && why(Action::PartnerSearch).empty() && why(Action::PartnerTransport)==L"Cuff someone first.");
    rgPartner.held=true;rgPartner.loose=false;
    rgAt(rgPartner);expect(why(Action::PartnerCuff)==L"Order someone to freeze first." && why(Action::PartnerTransport).empty());
    custodyView={shift+1};expect(why(Action::Drag).empty());
    rgAt({});desired.duty=false;expect(why(Action::Drag).empty());desired.duty=true;
    // Station rows: distance, direction and the place itself once out of reach.
    for(auto s:{MotorPool,Armory,Locker,Workshop,Jail})sites[s].set=false;
    sites[Armory]={true,{100.f,100.f,5.f}};
    auto far_=rowGuide(Action::Issue,gps::Position{100.f,-220.f,5.f});
    expect(far_.why==L"The armory is 320 m north." && far_.go && far_.go->x==100.f && far_.go->y==100.f);
    expect(rowGuide(Action::Issue,gps::Position{1600.f,-1400.f,5.f}).why==L"The armory is 2.1 km northwest.");
    expect(why(Action::Issue,gps::Position{104.f,100.f,5.f}).empty() && why(Action::Issue).empty()); // in reach; place unknown
    expect(!rowGuide(Action::Spawn,gps::Position{0,0,0}).go); // unset in the INI: act() names the file
    // A cuffed prisoner away from the jail is sent there, not into a form that cannot be filed.
    sites[Jail]={true,{0,500.f,3.f}};rgAt({0,true,true});
    far_=rowGuide(Action::Book,gps::Position{0,0,3.f});
    expect(far_.why==L"The jail intake is 500 m north." && far_.go && far_.go->y==500.f);
    expect(why(Action::Book,gps::Position{0,495.f,3.f}).empty());
    for(int i=0;i<SiteCount;++i)sites[Site(i)]=rgSites[i];
    custodyView=rgView;
    puts("Row guide: missing steps named, station rows give distance, direction and a destination.");
}
