// A car held in a live lane: traffic behind slows, backup gets a place behind the rearmost car. Inside evidence.inc's
// scene, the stopped car at the origin facing +y. Simulated only.
{
    static const Vehicle lgCars[]{{1001,1},{1002,1},{1003,1},{1004,1}};static const Ped lgDrivers[]{{1011,1},{1012,1},{1013,1},{1014,1}};
    static Vector3 lgAt[]{{0,-40.f,0,0},{3.5f,20.f,0,0},{0,-30.f,0,0},{-3.f,-25.f,0,0}};static float lgHeading[]{0,0,3.14f,0};
    static std::vector<std::pair<Ped,float>> lgOrders;static uint64_t lgList[5+8]{0,0,4,0,0};static Vector3 lgOwn{0,-9.f,0,0};
    static const auto lgNext=vh::runtime.call;
    std::memcpy(lgList+5,lgCars,sizeof lgCars);lgOrders.clear();
    vh::runtime.call=[]()->uint64_t*{
        const auto id=args.empty()?0:args[0];
        const auto put=[](Vector3 v){std::fill(std::begin(ret),std::end(ret),0);std::memcpy(ret,&v,sizeof v);return ret;};
        const bool lgCar=id>=1001 && id<=1004;
        std::fill(std::begin(ret),std::end(ret),0);
        switch(current){
            case 0x05DEF27D30079634ull:*reinterpret_cast<uintptr_t*>(args.at(2))=reinterpret_cast<uintptr_t>(lgList);return ret;
            case 0xA03313B33C26950Bull:ret[0]=1;return ret;
            case 0x6C660BB25792A0F9ull:if(lgCar)return put(lgAt[id-1001]);if(id==evOwn.a)return put(lgOwn);break;
            case 0x8F49AC9944BF22DDull:if(lgCar && int(args.at(2))==-1){std::memcpy(ret,&lgDrivers[id-1001],sizeof(Ped));return ret;}break;
            case 0x5ACC207E04945AEFull:if(lgCar){const float v=12.f;std::memcpy(ret,&v,sizeof v);return ret;}break;
            case TrafficStop::cruiseSpeed:{Ped p{};float v=0;std::memcpy(&p,&args.at(0),sizeof p);std::memcpy(&v,&args.at(2),sizeof v);lgOrders.push_back({p,v});return ret;}
            default:break;
        }
        if(current==LaneGuard::headingOf && lgCar){std::memcpy(ret,&lgHeading[id-1001],sizeof(float));return ret;}
        return lgNext();
    };
    const auto lgStop=std::make_tuple(trafficStop.parked,trafficStop.laneStop,trafficStop.curbHalt);
    trafficStop.parked=trafficStop.laneStop=true;trafficStop.curbHalt=false;evAt={-1.2f,.3f,0,0};
    LaneGuard lg;ULONGLONG lgNow=5000;while(takeLaneCover()){}
    const auto lgTick=[&](bool covered=false){lgOrders.clear();lg.tick(evMe,true,covered,lgNow+=700);};
    // Only the drivers coming up from behind the same way, once each. Oncoming and already past ones drive on.
    lgTick();
    expect(lgOrders.size()==2 && lgOrders[0].first==lgDrivers[0] && lgOrders[1].first==lgDrivers[3] && lgOrders[0].second<=7.f && lgOrders[0].second>=3.f);
    lgTick();expect(lgOrders.empty());
    // Past the scene: normal speed again.
    lgAt[0]={3.f,15.f,0,0};lgTick();
    expect(lgOrders.size()==1 && lgOrders[0].first==lgDrivers[0] && lgOrders[0].second>=12.f);
    // Backup is asked for once per lane stop, and not when a unit already has it.
    expect(takeLaneCover() && !takeLaneCover());lgTick();expect(!takeLaneCover());
    // Its place: behind the patrol car when that is parked behind the stopped one, otherwise behind the stopped car.
    Vector3 lgSpot{};
    expect(LaneGuard::spot(lgSpot) && std::abs(lgSpot.x)<.1f && lgSpot.y<-18.f && lgSpot.y>-26.f);
    lgOwn={0,-60.f,0,0};expect(LaneGuard::spot(lgSpot) && lgSpot.y<-9.f && lgSpot.y>-15.f);
    lgOwn={9.f,-9.f,0,0};expect(LaneGuard::spot(lgSpot) && lgSpot.y>-15.f); // beside the road
    // The stop ends or the driver takes off: everyone slowed is let go, and nothing more is touched.
    trafficStop.parked=false;lgTick();
    expect(lgOrders.size()==1 && lgOrders[0].first==lgDrivers[3] && lgOrders[0].second>=12.f && !LaneGuard::spot(lgSpot));
    lgTick();expect(lgOrders.empty());
    // At the kerb nothing changes for traffic. Off duty neither.
    trafficStop.parked=trafficStop.curbHalt=true;lgTick();expect(lgOrders.empty() && !LaneGuard::spot(lgSpot) && !takeLaneCover());
    trafficStop.curbHalt=false;lgTick(true);expect(lgOrders.size()==1 && !takeLaneCover()); // a unit is there already
    lgOrders.clear();lg.tick(evMe,false,false,lgNow+=700);expect(lgOrders.size()==1 && lgOrders[0].second>=12.f);
    // No lane stop, but a backup car stands in the road: the same for whoever comes up behind it, without asking for more units.
    trafficStop.parked=false;lgOrders.clear();lg.tick(evMe,true,true,lgNow+=700,lgCars[1]);
    expect(lgOrders.size()==1 && lgOrders[0].first==lgDrivers[3] && lgOrders[0].second<=7.f && !takeLaneCover());
    lgTick();expect(lgOrders.size()==1 && lgOrders[0].second>=12.f);
    std::tie(trafficStop.parked,trafficStop.laneStop,trafficStop.curbHalt)=lgStop;vh::runtime.call=lgNext;
    puts("Lane stops: traffic behind slows and is let go, backup asked once and parked behind the rearmost car.");
}
