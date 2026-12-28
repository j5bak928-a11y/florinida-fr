// The first shift: a card that names the next thing to try and the button for it. A step ends when the player has done it.
// Radio thread only. It reads what the radio already knows, gives no orders and writes one line, [Tutorial] Done.
namespace tutorial {
enum Step : unsigned { OpenRadio, GoOnDuty, Wheel, PullOver, Window, EndStop, Finished };
constexpr ULONGLONG tickMs=1100,finishedMs=12000; // how long a done step keeps its tick, and the last card
struct Seen { bool radio=false,duty=false,wheel=false,stop=false,licence=false; };
static bool running=false;
static Step step=OpenRadio;
static ULONGLONG tickedAt=0,finishedAt=0;

static void save(bool done) {saveDispatchSetting(L"Tutorial",L"Done",done?1u:0u,"tutorial done");}
static void start() {running=true;step=OpenRadio;tickedAt=finishedAt=0;save(false);}
static void stop() {running=false;save(true);}
static const wchar_t* rowLabel() {return running?L"Skip the tutorial":L"Start the tutorial";}
static void toggle() {
    positionNote=running?L"Tutorial off. This row starts it again.":L"Follow the card at the top left.";
    if(running) stop();
    else start();
}
static bool hasWheel() {return actionWheel::draw && !look::bound(Radial).empty();}

static bool visible() {
    const bool clear=!opened || (menu!=Page::MDT && menu!=Page::Dialogue && menu!=Page::Tools && menu!=Page::Coordinates && menu!=Page::Dial);
    return running && !storyMode && officerAt && !phoneRequested && clear && !actionWheel::active() && state<State::Offer;
}
static bool met(const Seen& now) {
    switch(step) {
        case OpenRadio: return now.radio;
        case GoOnDuty: return now.duty;
        case Wheel: return now.wheel;
        case PullOver: return now.stop;
        case Window: return now.licence || !now.stop; // the driver may be gone
        case EndStop: return !now.stop;
        default: return false;
    }
}
static void update(ULONGLONG now,const Seen& seen) {
    if(!running) return;
    if(step==Finished) {
        if(!finishedAt) finishedAt=now;
        else if(now-finishedAt>=finishedMs) running=false;
        return;
    }
    if(!tickedAt) {if(met(seen)) tickedAt=now;return;}
    if(now-tickedAt<tickMs) return;
    tickedAt=0;
    step=Step(step+1);
    if(step==Wheel && !hasWheel()) step=PullOver;
    if(step==Finished) {finishedAt=now;save(true);}
}
static Seen sees() {
    return {opened && menu!=Page::Tools,state!=State::Off,actionWheel::active(),patrol::trafficStopActive(),
        terminal::heldLicense.has_value()};
}
struct Card { const wchar_t* title; const wchar_t* body; look::Bind bind; };
static Card card() {
    switch(step) {
        case OpenRadio: return {L"Open your radio",L"Everything you can do is in there.",look::bound(Toggle)};
        case GoOnDuty: return {L"Go on duty",signIn<=SignIn::Departments?L"Choose your agency and department.":
            signIn==SignIn::Callsigns?L"Choose your callsign.":agency::current().desk?L"Go to the duty point at your station and use its prompt.":
            L"Choose Go on duty, then your callsign.",look::chooseBind()};
        case Wheel: return {L"Hold to open the action wheel",L"It shows what fits the moment. Point at an action and let go.",look::bound(Radial)};
        case PullOver: {
            const auto direct=look::bound(QuickStop),wheel=look::bound(Radial);
            if(hasWheel() && (direct.empty() || (padInUse && !direct.chord)))
                return {L"Pull over a car",L"Drive up behind one. Hold for the wheel and choose Pull Over.",wheel};
            return {L"Pull over a car",L"Drive up behind one in your patrol car, then press this.",direct};
        }
        case Window: return {L"Walk to the driver's window",L"The game shows its own prompt there. It asks for ID and names the next step as you go.",{}};
        case EndStop: return {L"End the stop",L"The same prompt ends it, and so does the wheel.",hasWheel()?look::bound(Radial):look::Bind{}};
        default: return {L"You are on your own now",L"The same prompts work for suspects, prisoners, your trunk and your K9.",{}};
    }
}
static void paint(float sx) {
    if(!visible()) return;
    const auto now=card();
    constexpr float w=470;
    const auto lines=wrapHud(now.body,w-44,16,2);
    const float h=92.f+20.f*lines.size();
    const look::Canvas at{26*sx,34/1080.f,sx,1/1080.f};
    at.round(3,4,w,h,10,fieldCards::cardShadow);
    at.round(0,0,w,h,10,fieldCards::cardNavy);
    at.rect(0,12,3,h-24,look::gold);
    at.text(L"FIRST SHIFT",20,13,12,look::gold,1);
    for(unsigned i=0;i<Finished;++i) at.round(w-20-14.f*float(Finished-i)+4,16,10,5,2,i<unsigned(step) || (i==unsigned(step) && tickedAt)?look::gold:look::line);
    float right=w-20;
    if(tickedAt) {if(at.icon(FlorinidaMenuCheck,right-16,49,30)) right-=44;}
    else if(!now.bind.empty()) {
        const float wide=now.bind.buttons()?look::buttonsWidth(now.bind.chord,30):look::keyWidth(now.bind.name(),30);
        at.bind(now.bind,right-wide,33,30);
        right-=wide+12;
    }
    at.text(fitLabel(now.title,(right-20)*1.2f,20),20,36,20,look::ink,1);
    float y=66;
    for(const auto& line:lines) {at.text(line,20,y,16,look::muted);y+=20;}
    at.text(state==State::Off?L"To skip: last row of the duty page.":L"To skip: last row of Dispatch settings.",20,h-21,11.5f,0x8592a8ff);
}
}
