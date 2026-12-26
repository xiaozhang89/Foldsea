// Foldsea. Portable player-perspective tests; Feel.ps1 supplies tiny pieces
// of the real HUD, input and game loop at compile time. Never invoke Pilot.
// A frame reads the last rendered picture and submits at most one set of
// physical button states. Physics frequency and scaled time belong to the game.
#include "FoldRun.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

using namespace FoldSim;
using std::string;
using uint32=std::uint32_t;
using int32=std::int32_t;
using C=uint32;
using FString=string;
using Buttons=std::uint64_t;

enum class K { A,D,Left,Right,W,Up,S,Down,Enter,SpaceBar,LeftShift,RightShift,LeftControl,Q,E,F,
    LeftMouseButton,RightMouseButton,Gamepad_DPad_Left,Gamepad_DPad_Right,Gamepad_DPad_Up,Gamepad_DPad_Down,
    Gamepad_FaceButton_Bottom,Gamepad_FaceButton_Right,Gamepad_FaceButton_Left,Gamepad_FaceButton_Top,
    Gamepad_LeftShoulder,Gamepad_RightShoulder, None };
constexpr Buttons Button(K key) {return key==K::None ? 0 : Buttons(1)<<unsigned(key);}

struct Device
{
    Run Sim;
    int Hz=60, Frames=0, LastStick=0, HeldSteer=0;
    bool Pad=false;
    static constexpr bool Demo=false, Cinematic=false;
    static constexpr int Proof=0;
    struct {bool Tips=true;} User;
    float Age=0, Work=0, Repeat=0;
    Controls Pending;
    Buttons Held=0;
    std::vector<Signal> Signals;
    Device(Mode m,unsigned seed,int hz,bool pad,bool slow) : Hz(hz),Pad(pad)
    {
        Sim.Start(m,seed);
        Sim.Gentle=m==Mode::Voyage && slow;
        Signals.reserve(24);
    }
    void React(const Signal& e){Signals.push_back(e);}
    void Frame(Buttons raw);
};

struct Hint
{
    bool Visible=false, Good=false, Done=false, Choice=false, Twice=false;
    Cue Kind=Cue::None;
    float X=-1, Eta=0, Early=0, Late=0;
    int Side=-1;
    string Code;
    bool Active() const{return Visible && !Done && Good;}
    bool Same(const Hint& b) const{return X==b.X && Side==b.Side && Kind==b.Kind;}
};

// Stubs intentionally do not implement any visibility, timing or key logic.
namespace FMath
{
template<class T> T Max(T a,T b) {return std::max(a,b);}
template<class T> T Min(T a,T b) {return std::min(a,b);}
template<class T> T Abs(T a) {return std::abs(a);}
template<class T> T Clamp(T x,T a,T b){return std::clamp(x,a,b);}
}
struct Sheet
{
    const Device& L;
    Hint Result{};
    bool ShowFlight=false;
    static constexpr float W=1600,H=900,PI=3.14159265f;
    static constexpr C Crimson=1,Black=2,Gold=3,White=4,Jade=5,Ivory=6,Steel=7,Brush=8,Tall=9,Dark=10,Paper=11;
    static C Paint(uint32 h){return h;}
    static C A(C c,float){return c;}
    static float Sat(float x){return Unit(x);}
    static float Sin(float x){return std::sin(x);}
    static string Number(int x){return std::to_string(x);}
    static const char* Keys(bool pad,const char* keyboard,const char* gamepad){return pad?gamepad:keyboard;}
    template<class... T> static void Gradient(T&&...) {}
    template<class... T> static void Slash(T&&...) {}
    template<class... T> static void Rect(T&&...) {}
    template<class... T> static void Label(T&&...) {}
    template<class... T> static void Center(T&&...) {}
    template<class... T> static void Gem(T&&...) {}
    template<class... T> static void Arrow(T&&...) {}
    template<class... T> void Key(const string& key,T&&...) { if(key=="F" || key=="Y")ShowFlight=true; }
    template<class... T> static void Arc(T&&...) {}
    template<class... T> static void Seal(T&&...) {}
    template<class... T> static void End(T&&...) {}
    void Capture(const Mark& m,float eta,float early,float late,bool good,bool done,
                 const string& code,const string& name,const string& alt)
    {
        Result={true,good,done,alt.find("x2")!=string::npos,name.find("x2")!=string::npos,
                m.Kind,m.X,eta,early,late,m.Side,code};
    }
    void Hints();
    void PowerKey();
};
#define TEXT(x) x
#include "FeelLive.inl"
#undef TEXT

static Hint Observe(const Device& d)
{
    Sheet sheet{d};
    sheet.Hints();
    return sheet.Result;
}
static bool ShowFlight(const Device& d)
{
    Sheet sheet{d};
    sheet.PowerKey();
    return sheet.ShowFlight;
}

static const char* ModeName(Mode m)
{
    constexpr const char* data[]={"Voyage","Tempest","Endless","Daily","Dragon"};
    return data[int(m)];
}
static const char* KindName(Cue c)
{
    constexpr const char* data[]={"none","jump","duck","dash","lane","gap","turn","spring","boost","checkpoint","finish","flower","pearl"};
    return data[int(c)];
}

enum class Timing { Middle, First, Last, React, Jitter, HoldJump, ReadEarly, Idle };
enum class Path { Main, Rare, Random, Auto };
struct Plan
{
    Timing When=Timing::Middle;
    Path Route=Path::Random;
    bool Pad=false, HoldLane=false, Glide=false, Fly=false, Slow=true;
    Cue Skip=Cue::None;
    int IdleHits=0;
    bool MatchFrames=false;
    bool RetryFlight=false;
};
struct Random
{
    uint32 State;
    uint32 Next(){State=State*1664525u+1013904223u;return State^(State>>16);}
    float Sample(){return float(Next()%65536)/65536.f;}
};

struct Stroke
{
    int Start=0, Length=0, Second=0;
    K Key=K::None;
    Buttons At(int frame) const
    {
        const int delta=frame-Start;
        const bool first=delta>=0 && delta<Length;
        const bool second=Second && delta>=Second && delta<Second+Length;
        return first||second ? Button(Key) : 0;
    }
};

static K PressKey(const Hint& h,bool pad,bool alt,bool automatic)
{
    if(pad)
    {
        if(h.Code=="A")return K::Gamepad_FaceButton_Bottom;
        if(h.Code=="B")return K::Gamepad_FaceButton_Right;
        if(h.Code=="X")return K::Gamepad_FaceButton_Left;
        if(h.Code=="Y")return K::Gamepad_FaceButton_Top;
        if(h.Code=="LEFT")return K::Gamepad_DPad_Left;
        if(h.Code=="RIGHT")return K::Gamepad_DPad_Right;
        if(h.Code=="LB" || h.Code=="RB")
            return automatic ? K::Gamepad_DPad_Up :
                (h.Code=="LB")!=alt ? K::Gamepad_LeftShoulder : K::Gamepad_RightShoulder;
    }
    else
    {
        if(h.Code=="SPACE")return K::SpaceBar;
        if(h.Code=="S")return K::S;
        if(h.Code=="SHIFT")return K::LeftShift;
        if(h.Code=="F")return K::F;
        if(h.Code=="A")return K::A;
        if(h.Code=="D")return K::D;
        if(h.Code=="Q" || h.Code=="E")
            return automatic ? K::W : (h.Code=="Q")!=alt ? K::Q : K::E;
    }
    throw std::runtime_error("Unmapped active HUD key: "+h.Code);
}

static int Frames(float seconds,int hz)
{
    return std::max(1,int(std::ceil(seconds*hz-1.e-5f)));
}

static Stroke InputFor(const Hint& h,const Device& d,const Plan& plan,bool alt)
{
    const auto key=PressKey(h,d.Pad,alt,plan.Route==Path::Auto);
    const bool glide=(h.Kind==Cue::Jump || h.Kind==Cue::Gap) && plan.Glide;
    const float duration=glide?.64f : (h.Twice && plan.HoldLane) ? .36f : .076f;
    const int second=h.Twice && !plan.HoldLane ? Frames(.16f,d.Hz) : 0;
    return {d.Frames,Frames(duration,d.Hz),second,key};
}

struct Human
{
    Plan Policy;
    Random Rng;
    Hint Looking{}, Pressed{};
    Stroke Active;
    int Due=-1;
    bool Served=false, Skipped=false;
    int Inputs=0, Lit=0, Doubles=0;
    Runner AtPress{};
    int PressFrame=0;
    int FlightAt=-1;
    float Threshold=0;
    explicit Human(Plan plan,uint32 seed):Policy(plan),Rng{seed^31794623u}{}

    bool TimeToPress(const Device& d,const Hint& h)
    {
        if(!h.Visible || h.Done)return false;
        switch(Policy.When)
        {
            case Timing::Middle:case Timing::HoldJump:
                return h.Good && h.Eta<=(h.Early+h.Late)*.5f;
            case Timing::Jitter:
                return h.Good && h.Eta<=(h.Early+h.Late)*.5f+Threshold;
            case Timing::First:return h.Good;
            case Timing::Last:
            {
                // Diagnostic only. An uncommitted one-frame lookahead finds
                // the literal last highlighted picture, including slow motion.
                if(!h.Good || h.Eta>h.Late+.07f)return false;
                Device next=d;
                next.Frame(0);
                const Hint b=Observe(next);
                return !b.Active() || !b.Same(h);
            }
            case Timing::React:case Timing::ReadEarly:
                if(Due<0 && (h.Good || Policy.When==Timing::ReadEarly))
                    Due=d.Frames+Frames(.19f+.055f*(2*Rng.Sample()-1),d.Hz);
                return Due>=0 && d.Frames>=Due;
            default: return false;
        }
    }

    Buttons Read(const Device& d,const Hint& h)
    {
        if(Policy.When==Timing::Idle || d.Sim.R.Hits<Policy.IdleHits)return 0;
        if(d.Sim.Rewind>0)
        {
            Active={};Looking={};Served=false;Due=-1;Pressed={};
            return 0;
        }
        if(h.Visible && !h.Same(Looking))
        {
            Looking=h;Due=-1;Served=false;
            Threshold=.081f*(Rng.Sample()*2.f-1.f);
        }
        if(!Served && TimeToPress(d,h))
        {
            Served=true;
            if(!Skipped && Policy.Skip==h.Kind)
            {
                Skipped=true;
                Pressed={};
            }
            else
            {
                const bool alt=h.Choice && (Policy.Route==Path::Rare ||
                    (Policy.Route==Path::Random && Rng.Sample()<.5f));
                Active=InputFor(h,d,Policy,alt);
                AtPress=d.Sim.R;PressFrame=d.Frames;
                Pressed=h;++Inputs;
                if(h.Active())++Lit;
                if(h.Twice)++Doubles;
            }
        }
        Buttons out=Active.At(d.Frames);
        if(Policy.Fly && ShowFlight(d))
        {
            if(FlightAt<0 || (Policy.RetryFlight && d.Frames-FlightAt>=Frames(.64f,d.Hz)))
                FlightAt=d.Frames;
            if(d.Frames-FlightAt<Frames(.076f,d.Hz))
                out|=Button(d.Pad?K::Gamepad_FaceButton_Top:K::F);
        }
        else FlightAt=-1;
        return out;
    }
};

struct Report
{
    int Trips=0, Wins=0, Clean=0, Hits=0, Stalls=0, Saves=0, Rare=0, Flights=0;
    int Inputs=0, Lit=0, Doubles=0, Skips=0, FailedFolds=0, FlightMisses=0;
    std::array<int,13> Causes{};
    double Metres=0;
    void Append(const Report& r)
    {
        Trips+=r.Trips; Wins+=r.Wins; Clean+=r.Clean; Hits+=r.Hits; Stalls+=r.Stalls;
        Saves+=r.Saves; Rare+=r.Rare; Flights+=r.Flights;
        Inputs+=r.Inputs; Lit+=r.Lit; Doubles+=r.Doubles; Skips+=r.Skips;
        FailedFolds+=r.FailedFolds;FlightMisses+=r.FlightMisses;
        Metres+=r.Metres;
        for(size_t i=0;i<Causes.size();++i)Causes[i]+=r.Causes[i];
    }
    void Print(const char* name,int hz) const
    {
        std::printf("%-18s %3dHz %4d/%-4d won  clean=%4d  hits=%4d [J%3d S%3d X%3d D%3d G%3d T%3d]"
                    "  lit=%d/%d  x2=%d  rare=%d  rides=%d  F-lost=%d  rejected=%d  stalls=%d  %.1f km\n",
            name,hz,Wins,Trips,Clean,Hits,Causes[1],Causes[2],Causes[3],Causes[4],
            Causes[5],Causes[6],Lit,Inputs,Doubles,Rare,Flights,FlightMisses,FailedFolds,Stalls,Metres/1000.);
    }
    bool Passed() const{return Clean==Trips && Stalls==0 && FailedFolds==0 && FlightMisses==0;}
};

struct Trace
{
    const char* Name;
    int Remaining;
};

static Report Traverse(Mode m,unsigned seed,int hz,Plan plan,Trace& trace,float endless=600000.f)
{
    Device d(m,seed,hz,plan.Pad,plan.Slow);
    Human human(plan,seed+(plan.MatchFrames?0u:unsigned(hz)*1117u));
    const auto& r=d.Sim.R;
    float peak=0;
    int lastProgress=0;
    Report out{};
    int accepted=-1;
    int flyRequest=-1;
    float requestX=0,requestFold=0;
    while(!r.Done && !(m==Mode::Endless && r.X>=endless))
    {
        const Hint h=Observe(d);
        const Buttons raw=human.Read(d,h);
        if((raw & ~d.Held) & (Button(K::F)|Button(K::Gamepad_FaceButton_Top)))
        {
            flyRequest=d.Frames; requestX=r.X; requestFold=r.Fold;
        }
        if(human.PressFrame==d.Frames)accepted=-1;
        d.Frame(raw);
        for(const auto& e:d.Signals)
        {
            const auto c=human.Pressed.Kind;
            if((e.What==Event::Jump && (c==Cue::Jump || c==Cue::Gap)) ||
               (e.What==Event::Lane && c==Cue::Dodge) ||
               (e.What==Event::Fold && c==Cue::Turn) ||
               (e.What==Event::Dash && c==Cue::Dash) ||
               ((e.What==Event::Duck || e.What==Event::Slam) && c==Cue::Duck))
                accepted=d.Frames-1-human.PressFrame;
            if(e.What==Event::Hit)
            {
                ++out.Hits;++out.Causes[int(e.Why)];
                if(trace.Remaining>0)
                {
                    --trace.Remaining;
                    const Hint& p=human.Pressed;
                    std::printf("  %s %s seed=%u %dHz %s %s hit=%s x=%.1fm y=%.0f z=%.0f prior=%s %s%s ETA=%.4f [%.4f..%.4f] rewind %.1fm\n",
                        trace.Name,ModeName(m),seed,hz,plan.Pad?"pad":"key",plan.HoldLane?"held":"taps",
                        KindName(e.Why),e.X*.01f,e.Y,e.Z,KindName(p.Kind),p.Code.c_str(),p.Twice?" x2":"",
                        p.Eta,p.Late,p.Early,(e.X-r.X)*.01f);
                    const auto& q=human.AtPress;
                    if(p.Visible)
                        std::printf("    cue=%.2fm pressed=%.2fm z=%.1f vz=%.0f speed=%.1f boost=%.3f cool=%.3f ground=%d guard=%.3f acceptedAfter=%dframes impactAfter=%.3fs\n",
                            p.X*.01f,q.X*.01f,q.Z,q.VZ,q.Speed,q.Boost,q.Cool,int(q.Ground),q.Guard,
                            accepted,float(d.Frames-human.PressFrame)/hz);
                }
            }
            if(e.What==Event::Save)++out.Saves;
            if(e.What==Event::Switch)++out.Rare;
            // The primary ability binds to Mirror until the eighth lock opens.
            if(e.What==Event::Mirror && m==Mode::Dragon)flyRequest=-1;
            if(e.What==Event::Scorch && m==Mode::Dragon)++out.Hits;
            if(e.What==Event::Flight){++out.Flights;flyRequest=-1;}
            if(e.What==Event::Hit)flyRequest=-1;
            if(e.What==Event::FailTurn)++out.FailedFolds;
        }
        if(flyRequest>=0 && d.Frames-flyRequest>=Frames(.565f,hz))
        {
            // A hidden button does not prove activation. A queued summon must
            // become an actual Flight event before this deadline.
            if(!r.Done)
            {
                if(trace.Remaining>0)
                {
                    --trace.Remaining;
                    std::printf("  %s %s seed=%u %dHz F/Y ignored x=%.1fm fold=%.3fs no Flight after %.3fs\n",
                        trace.Name,ModeName(m),seed,hz,requestX*.01f,requestFold,float(d.Frames-flyRequest)/hz);
                }
                ++out.FlightMisses;
            }
            flyRequest=-1;
        }
        if(!(std::isfinite(r.X)&&std::isfinite(r.Z)&&std::abs(r.Y)<600.f&&r.X>=0.f&&
            r.Side>=0&&r.Side<4&&std::abs(r.Lane)<=1&&r.Hearts>=0))
            throw std::runtime_error("Out-of-bounds runner state");
        if(r.X>peak){peak=r.X;lastProgress=d.Frames;}
        if(d.Frames-lastProgress>12*hz || d.Frames>hz*(600+int(endless/1250.f)))
        {
            ++out.Stalls;
            if(trace.Remaining>0)
            {
                --trace.Remaining;
                std::printf("  STALL %s %s seed=%u %dHz x=%.2f peak=%.2f hits=%d\n",
                    trace.Name,ModeName(m),seed,hz,r.X*.01f,peak*.01f,out.Hits);
            }
            break;
        }
    }
    out.Trips=1;
    out.Wins=r.Won || (m==Mode::Endless && r.X>=endless);
    out.Clean=out.Wins && !out.Hits && (m!=Mode::Dragon || (r.Touched==8 && r.Returned==8));
    out.Inputs=human.Inputs;out.Lit=human.Lit;out.Doubles=human.Doubles;
    out.Skips=human.Skipped;out.Metres=r.X*.01;
    return out;
}

static unsigned UserSeed(unsigned seed,int index,Mode mode)
{
    return mode==Mode::Daily && index==0 && seed==451931u ? 20261226u : seed+unsigned(index)*23339u;
}

struct Batch
{
    const char* Name;
    Timing When;
    Path Route;
    bool HoldLane, Fly;
    bool Diagnostic=false;
};

int main(int argc,char** argv)
try
{
    const int cases=argc>1?std::atoi(argv[1]):12;
    const unsigned seed=argc>2?unsigned(std::strtoul(argv[2],nullptr,10)):451931u;
    const bool verbose=argc>3 && std::atoi(argv[3]);
    constexpr Batch batches[]={
        {"center-main",Timing::Middle,Path::Main,false,false},
        {"center-rare",Timing::Middle,Path::Rare,true,false},
        {"first-lit",Timing::First,Path::Random,false,false},
        {"last-lit-taps",Timing::Last,Path::Random,false,false},
        {"last-lit-held",Timing::Last,Path::Random,true,false},
        {"center+-81ms",Timing::Jitter,Path::Random,false,false},
        {"react-135..245",Timing::React,Path::Random,true,false},
        {"auto+flight",Timing::React,Path::Auto,true,true},
        {"hold-jump-640ms",Timing::HoldJump,Path::Random,true,false},
        {"on-appearance",Timing::ReadEarly,Path::Random,true,false,true},
    };
    std::puts("Hints = live Sheet::Hints, controls = live FFoldPlay input latch and fixed step.");
    std::puts("Results: J jump, S slide, X dash, D lane, G gap, T turn. Endless success = 6000 m.");
    bool failed=false;
    for(const auto& b:batches)
    {
        Trace trace{b.Name,verbose?12:b.Diagnostic?0:2};
        for(int hz : {30,60,120})
        {
            Report all;
            for(Mode m:{Mode::Voyage,Mode::Tempest,Mode::Daily,Mode::Endless,Mode::Dragon})
            {
                const int n=(m==Mode::Daily||m==Mode::Endless)?cases:1;
                for(int i=0;i<n;++i)
                {
                    Plan p;
                    p.When=b.When;p.Route=b.Route;p.HoldLane=b.HoldLane;p.Fly=b.Fly;
                    p.Glide=b.When==Timing::HoldJump;
                    p.Pad=((int(m)+i+int(b.When)+hz/30)&1)!=0;
                    all.Append(Traverse(m,UserSeed(seed,i,m),hz,p,trace));
                }
            }
            all.Print(b.Name,hz);
            if((!b.Diagnostic && !all.Passed()) || all.Stalls)failed=true;
        }
    }
    Trace rescue{"miss-once",verbose?6:0};
    Trace noinput{"idle-recovery",0};
    Trace catchup{"resume-at-hit-11",0};
    Trace endurance{"endless-25km",verbose?12:3};
    for(int hz:{30,60,120})
    {
        Report single,idle,wake,longrun;
        for(bool slow : {true,false})
        {
            for(Cue kind : {Cue::Jump,Cue::Duck,Cue::Dash,Cue::Dodge,Cue::Gap,Cue::Turn})
            {
                Plan p;p.Skip=kind;p.Route=Path::Main;p.Slow=slow;
                auto a=Traverse(Mode::Voyage,seed,hz,p,rescue);
                single.Append(a);
                if(a.Skips!=1 || a.Hits!=1 || a.Saves!=1 || !a.Wins || a.Causes[int(kind)]!=1)
                {
                    std::printf("  recovery defect skip=%s slow=%d hz=%d saves=%d hits=%d won=%d\n",
                                KindName(kind),int(slow),hz,a.Saves,a.Hits,a.Wins);
                    failed=true;
                }
            }
            Plan p;p.When=Timing::Idle;p.Slow=slow;
            auto a=Traverse(Mode::Voyage,seed,hz,p,noinput);
            idle.Append(a);
            if(!a.Wins || a.Hits<2 || a.Saves!=a.Hits)failed=true;

            // Is a repeated miss escapable if a human takes control during
            // the rewind? This is different from an idle player's progress.
            p={}; p.Slow=slow;p.IdleHits=11;p.When=Timing::React;p.HoldLane=true;
            auto b=Traverse(Mode::Voyage,seed,hz,p,catchup);
            wake.Append(b);
            if(!b.Wins || b.Hits!=11 || b.Saves!=b.Hits)failed=true;
        }
        for(bool fly:{false,true})
        {
            Plan p;p.Fly=fly;p.MatchFrames=true;p.HoldLane=fly;p.Pad=fly;p.RetryFlight=true;
            p.When=Timing::React;
            longrun.Append(Traverse(Mode::Endless,seed,hz,p,endurance,2500000.f));
        }
        if(!longrun.Passed())failed=true;
        single.Print("miss-once",hz);
        idle.Print("idle-recovery",hz);
        wake.Print("resume-at-hit-11",hz);
        longrun.Print("endless-25km",hz);
    }
    std::puts(failed?"FAIL: one or more actionable HUD, route or recovery checks failed.":
                     "PASS: directed input and recovery checks passed.");
    return failed?1:0;
}
catch (const std::exception& e)
{
    std::fprintf(stderr,"Harness error: %s\n",e.what());return 2;
}
