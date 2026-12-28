// A stopped car that found no way off the road stands in a live lane. While it does, drivers coming up behind slow down,
// and patrol backup parks behind the rearmost car with its lights on (responders.inc). Script fiber only.
bool laneCoverWanted=false; // under gate: the radio may send backup by itself (AutoBackup)
struct LaneGuard {
    static constexpr uint64_t headingOf=0x91D0AAF83DCF226Aull,driverAt=0x8F49AC9944BF22DDull;
    static constexpr float slowSpeed=5.f,openSpeed=14.f; // m/s
    static constexpr float behind=75.f,ahead=8.f,lanes=8.f;
    static constexpr size_t most=8;
    struct Slowed { Ped driver; Vehicle car; };
    std::vector<Slowed> slowed;
    Vehicle asked{}; // backup was asked for at this stop
    ULONGLONG next=0;

    static bool holding(){
        return trafficStop.parked && trafficStop.laneStop && !trafficStop.curbHalt && !trafficStop.pursuit &&
            trafficStop.vehicle.valid() && exists(trafficStop.vehicle);
    }
    // One car length and a gap behind the stopped car, or behind the officer's own car when that already covers it.
    static bool spot(Vector3& out){
        if(!holding())return false;
        float w=0,l=0;TrafficStop::bodyHalf(trafficStop.vehicle,w,l);
        float rear=-l;
        if(lastFleetCar.valid() && lastFleetCar!=trafficStop.vehicle && exists(lastFleetCar)){
            const auto own=GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(trafficStop.vehicle,position(lastFleetCar));
            if(std::abs(own.x)<3.f && std::abs(own.z)<3.f && own.y<0.f && own.y>-30.f){
                float ow=0,ol=0;TrafficStop::bodyHalf(lastFleetCar,ow,ol);
                rear=(std::min)(rear,own.y-ol);
            }
        }
        out=GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(trafficStop.vehicle,Vector3{0,rear-8.7f,0,0});
        return gps::validDestination({out.x,out.y,out.z});
    }
    static void pace(Ped driver,float speed){
        if(exists(driver) && !IS_ENTITY_DEAD(driver))vh::invoke<void>(TrafficStop::cruiseSpeed,driver,speed);
    }
    void release(){
        for(const auto& s:slowed)pace(s.driver,openSpeed);
        slowed.clear();
    }
    static bool approaching(Vehicle car,Vehicle block){
        const auto at=GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(block,position(car));
        return at.y>-behind && at.y<ahead && std::abs(at.x)<lanes && std::abs(at.z)<5.f &&
            std::abs(std::remainder(vh::invoke<float>(headingOf,car)-vh::invoke<float>(headingOf,block),6.283185307f))<.6f;
    }
    // covered: a patrol unit is already assigned. unit: a parked backup car, which holds back traffic when no lane stop does.
    void tick(Ped me,bool duty,bool covered,ULONGLONG now,Vehicle unit={}){
        const bool stopped=duty && holding();
        const auto block=stopped?trafficStop.vehicle:duty?unit:Vehicle{};
        if(!stopped)asked={};
        if(!block.valid() || !exists(block)){
            if(!slowed.empty())release();
            return;
        }
        if(now<next)return;
        next=now+600;
        if(stopped && asked!=trafficStop.vehicle){
            asked=trafficStop.vehicle;
            if(!covered){std::lock_guard<std::mutex> lock(gate);laneCoverWanted=true;}
        }
        if(!vh::runtime.exists(TrafficStop::cruiseSpeed) || !vh::runtime.exists(headingOf))return;
        for(size_t i=slowed.size();i-->0;){
            if(exists(slowed[i].car) && vh::invoke<Ped>(driverAt,slowed[i].car,-1)==slowed[i].driver && approaching(slowed[i].car,block))continue;
            pace(slowed[i].driver,openSpeed);
            slowed.erase(slowed.begin()+static_cast<std::ptrdiff_t>(i));
        }
        std::vector<Vehicle> cars;
        if(!readNearbyVehicles(me,cars))return;
        for(const auto car:cars){
            if(slowed.size()>=most)break;
            if(car==block || car==trafficStop.vehicle || car==lastFleetCar || car==transport || GET_ENTITY_SPEED(car)<=slowSpeed || !approaching(car,block))continue;
            const auto driver=vh::invoke<Ped>(driverAt,car,-1);
            // Ordinary traffic only: never a player, a story or service driver, or one of ours.
            if(!exists(driver) || IS_PED_A_PLAYER(driver) || IS_ENTITY_A_MISSION_ENTITY(driver) || IS_ENTITY_A_MISSION_ENTITY(car) ||
               std::any_of(slowed.begin(),slowed.end(),[&](const Slowed& s){return s.driver==driver;}))continue;
            pace(driver,slowSpeed);
            slowed.push_back({driver,car});
        }
    }
} laneGuard;
