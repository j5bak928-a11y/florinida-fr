// Included in custody.cpp after traffic-stop.inc. Whole pull-overs, driven: a simple car follows the orders the
// stop gives (lane, a point, park, brake) until it is announced. Checks where it ends up, never which spot, score
// or order got it there, so a better choice does not fail it.
{
    const auto pdPad=padPosition;const auto pdOfficer=officerPosition;const float pdSpeed=trafficSpeed;
    const bool pdLights=signalLights,pdField=fieldDriving,pdCurb=hasCurb,pdDuty=desired.duty;
    const auto pdNearby=nearbyList;
    signalLights=fieldDriving=false;hasCurb=true;noRoad=false;officerPosition={};desired.duty=true;testHeading=0;
    while(takeUnitEvent()){}
    struct Road {
        const char* name;
        float edge;                    // the drivable road ends here, right of the lane centre at x 0
        float kerb;                    // a 15 cm step up; 1e9 for none
        float fall;                    // the ground past the edge drops this much per metre
        Vector3 parked;                // the second vehicle, standing still; 1e6 for none
        bool mustPark;
        float wallTo;                  // a wall along the road edge up to this y; -1e9 for none
        bool inLane=false;             // nowhere to leave the road: it stops in its lane
        float crossing=1e9f;           // a cross street here; 1e9 for none
    };
    static Road road;
    enum class Order { Lane,Point,Park };
    static Order order;static Vector3 goal;
    const auto pdCall=vh::runtime.call;
    vh::runtime.call=[]()->uint64_t*{
        static Vector3 ray[2]{};
        const auto arg=[](size_t i){Vector3 v{};memcpy(&v,&args.at(i),sizeof(v));return v;};
        const auto blank=[]{std::fill(std::begin(ret),std::end(ret),0);};
        switch(current){
            case 0x34DBCCABDC3002B3ull:{ // one straight road, heading north
                const Vector3 node{0,arg(0).y,0,0};const float north=std::abs(arg(0).y-road.crossing)<8.f?1.5708f:0.f;
                memcpy(reinterpret_cast<void*>(args.at(2)),&node,sizeof(node));
                memcpy(reinterpret_cast<void*>(args.at(3)),&north,sizeof(north));
                blank();ret[0]=1;return ret;
            }
            case 0x03AC94F6EDA40B54ull:{const auto p=arg(0);blank();ret[0]=p.x<road.edge;return ret;}
            case TrafficStop::roadSide:{
                const Vector3 side{road.edge-.2f,arg(0).y,0,0};
                memcpy(reinterpret_cast<void*>(args.at(3)),&side,sizeof(side));blank();ret[0]=1;return ret;
            }
            case 0x5CE1AA79C886F927ull:ray[0]=arg(0);ray[1]=arg(2);blank();ret[0]=74;return ret;
            case 0xAEF704E212175383ull:{
                if(args.at(0)!=74)break;
                Vector3 at{},up{0,0,1,0};uint64_t hit=0;
                if(ray[1].z<ray[0].z && std::hypot(ray[1].x-ray[0].x,ray[1].y-ray[0].y)<.01f){
                    at={ray[0].x,ray[0].y,(ray[0].x>=road.kerb?.15f:0.f)-road.fall*(std::max)(0.f,ray[0].x-road.edge),0};
                    hit=at.z<=ray[0].z && at.z>=ray[1].z;
                }else if((ray[0].x-road.edge)*(ray[1].x-road.edge)<0.f){
                    const float t=(road.edge-ray[0].x)/(ray[1].x-ray[0].x),y=ray[0].y+t*(ray[1].y-ray[0].y);
                    if(y<road.wallTo){at={road.edge,y,ray[0].z+t*(ray[1].z-ray[0].z),0};up={-1,0,0,0};hit=1;}
                }
                *reinterpret_cast<uint64_t*>(args.at(1))=hit;
                memcpy(reinterpret_cast<void*>(args.at(2)),&at,sizeof(at));memcpy(reinterpret_cast<void*>(args.at(3)),&up,sizeof(up));
                blank();ret[0]=2;return ret;
            }
            case 0x6C660BB25792A0F9ull:
                if(args.at(0)==queuedCar.a){blank();memcpy(ret,&road.parked,sizeof(road.parked));return ret;}
                break;
            case TrafficStop::park:order=Order::Park;goal=arg(4);break;
            case TrafficStop::driveTo:order=Order::Point;goal=arg(4);break;
            case 0x62CC82FFB7FEBD6Aull:order=Order::Lane;break; // drive to a point further along the lane, below too
            default:break;
        }
        return ::call();
    };
    struct Drive { bool parked=false;Vector3 rest{};double seconds=0;float fastestSide=0;bool hazards=false;std::wstring said; };
    const auto spoken=[]{std::wstring last;for(auto line=result();!line.empty();line=result())last=line;return last;};
    const auto drive=[&](float speed){
        spoken();
        Drive result;
        order=Order::Lane;goal={};padPosition={0,15.f,0,0};trafficSpeed=speed;parkingBrake=false;fleetSamples.clear();
        TrafficStop stop;
        stop.start(player,4,[]{return false;});
        const auto begun=stop.lastProgress;auto clock=begun;
        for(int tick=0;tick<1200 && !result.parked;++tick){ // two minutes
            clock+=100;
            const float dt=.1f,dx=goal.x-padPosition.x,dy=goal.y-padPosition.y,left=std::hypot(dx,dy);
            const bool toPoint=order!=Order::Lane;
            float wanted=stop.haltIssued || parkingBrake?0.f:toPoint?(std::min)((std::max)(stop.cruise,3.f),std::sqrt(5.f*left)):stop.cruise;
            if(toPoint && left<.15f)wanted=0.f;
            trafficSpeed=wanted<trafficSpeed?(std::max)(wanted,trafficSpeed-5.f*dt):(std::min)(wanted,trafficSpeed+2.5f*dt);
            if(toPoint && left>.01f){
                const float step=(std::min)(trafficSpeed*dt,left);
                padPosition.x+=dx/left*step;padPosition.y+=dy/left*step;
            }else padPosition.y+=trafficSpeed*dt;
            officerPosition={0,padPosition.y-10.f,0,0};
            stop.update(player,true,4,clock);
            result.parked=stop.parked;
        }
        result.rest=padPosition;result.seconds=double(clock-begun)/1000;
        result.hazards=std::any_of(fleetSamples.begin(),fleetSamples.end(),[](const std::string& s){return s.find("parked hazards requested")!=std::string::npos;});
        result.said=spoken();
        if(result.parked)expect(takeUnitEvent()==UnitEvent::TrafficStop && !takeUnitEvent());
        stop.end();while(takeUnitEvent()){}
        return result;
    };
    const Vector3 none{1e6f,1e6f,0,0};
    const Road roads[]{
        {"flat verge",3.f,1e9f,0,none,true,-1e9f},
        {"paved shoulder with a kerb",3.f,6.5f,0,none,true,-1e9f},
        {"kerb at the lane edge",3.f,3.2f,0,none,true,-1e9f},
        // Each stands where one of the speeds would otherwise stop.
        {"car parked at 42 m",3.f,1e9f,0,{5.5f,42.f,0,0},true,-1e9f},
        {"car parked at 76 m",3.f,1e9f,0,{5.5f,76.f,0,0},true,-1e9f},
        {"car parked at 135 m",3.f,1e9f,0,{5.5f,135.f,0,0},true,-1e9f},
        {"wall that ends at 90 m",3.f,1e9f,0,none,true,90.f},
        {"steep bank beside the road",3.f,1e9f,.6f,none,true,-1e9f,true},
    };
    for(const auto& r:roads)for(const float speed:{8.f,15.f,25.f}){
        road=r;
        nearbyList={0,0,2,0,0,car.a,car.b,queuedCar.a,queuedCar.b}; // as the game lists them
        const auto d=drive(speed);
        const float body=.95f,length=2.3f;
        printf("Pull-over drive / %s / %.0f m/s / %s at %.1f m right, %.0f m on, after %.0f s\n",r.name,speed,d.parked?"parked":"still moving",d.rest.x,d.rest.y-15.f,d.seconds);
        if(r.mustPark)expect(d.parked);
        if(!d.parked)continue;
        if(r.inLane){
            // Upright in its own lane with the hazards on, and the player is told so.
            const auto stoppedInLane=[&](const Drive& s){
                expect(std::abs(s.rest.x)<.5f && s.seconds<=60 && s.hazards);
                expect(s.said.find(L"stopped in the lane")!=std::wstring::npos);
            };
            stoppedInLane(d);
            // Never in or just before a junction: a cross street where it just stopped moves the stop on.
            road.crossing=d.rest.y;
            const auto past=drive(speed);
            printf("Pull-over drive / %s, cross street at %.0f m / %.0f m/s / %s %.0f m on\n",r.name,d.rest.y-15.f,speed,past.parked?"parked":"still moving",past.rest.y-15.f);
            expect(past.parked);
            if(past.parked){stoppedInLane(past);expect(past.rest.y>road.crossing+12.f || past.rest.y<road.crossing-30.f);}
            continue;
        }
        // Out of the lane, clear of the wall and of the parked car. Never on a bank.
        expect(d.rest.x-body>=r.edge-1.9f && d.rest.x<=r.edge+11.f);
        expect(d.rest.y>r.wallTo || d.rest.x+body<r.edge);
        expect(std::abs(d.rest.x-r.parked.x)>2*body || std::abs(d.rest.y-r.parked.y)>2*length);
        expect(r.fall<.2f || d.rest.x+body<r.edge+.3f);
    }
    vh::runtime.call=pdCall;
    padPosition=pdPad;officerPosition=pdOfficer;trafficSpeed=pdSpeed;signalLights=pdLights;fieldDriving=pdField;hasCurb=pdCurb;desired.duty=pdDuty;
    nearbyList=pdNearby;parkingBrake=false;fleetSamples.clear();
    while(!result().empty()){}
    puts("Pull-over: whole stops driven on eight kinds of road.");
}
