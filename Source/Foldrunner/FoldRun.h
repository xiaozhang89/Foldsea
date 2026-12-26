#pragma once
#include "FoldTypes.h"
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>

// This layer is independent of rendering, audio, and the OS. A recording is
// replayed against the same 120 Hz rules as real input and the headless tests.
namespace FoldSim
{
constexpr float Step = 1.f / 120.f;
constexpr float LaneWidth = 490.f;
constexpr float TurnDuration = .415f;
constexpr float DashDuration = .325f;
constexpr float ChargeDuration = 4.25f;
constexpr float ShieldTime = 1.3f;
constexpr float Beyond = 1.e9f;
constexpr int Mod4(int S) { return (S+4)&3; }
inline float Unit(float A) { return std::clamp(A,0.f,1.f); }
inline float Curve(float A) { A=Unit(A);return A*A*(3-2*A); }
enum class Mode { Voyage, Tempest, Endless, Daily, Dragon, Duet };
constexpr int DragonSeals=8;
constexpr int DragonShots=12;
constexpr float MirrorWindow=.64f;
constexpr float PhoenixTime=.78f;
enum class Cue { None, Jump, Duck, Dash, Dodge, Gap, Turn, Spring, Boost, Checkpoint, Finish, Flower, Pearl };
enum class Event { Jump, Land, Duck, Slam, Dash, Fold, FailTurn, Boost, Spring, Bird, Halo, Break, Beat,
    Perfect, Near, Hit, Save, Wake, Full, Flight, Return, Checkpoint, Finish, Out, Lane, Switch, Sky, Blossom, Flame, Mirror, Phoenix, Scorch, Unbound, LockBreak, Fizzle, InTime, Fray, Mend, DoubleLift };
struct Controls
{
    int Steer=0, Turn=0;
    std::array<int,2> Duet{}; // +1 jump, -1 slide. Both hands are independent.
    bool AutoTurn=false, Jump=false, Holding=false, Duck=false, Low=false, Dash=false, Fly=false;
    void ClearEdges(){ bool H=Holding,L=Low; *this={}; Holding=H; Low=L; }
};
struct Piece
{
    float X=0, End=0;
    int Side=0, Seed=0;
    bool StartGap=false, EndGap=false, Rare=false;
};
struct Mark
{
    float X=0;
    Cue Kind=Cue::None;
    int Side=0, Lane=0, Dir=0;
    bool Choice=false, Rare=false;
    float Width=0;
    bool Resolved=false;
    unsigned PassedAt=0;
};
struct Item
{
    float X=0, Y=0, Z=0;
    int Side=0;
    EFoldProp Kind=EFoldProp::Shard;
    bool Taken=false, Rare=false;
    unsigned TakenAt=0;
};
struct Signal
{
    Event What{};
    float X=0,Y=0,Z=0;
    int Side=0, Value=0;
    Cue Why=Cue::None;
};
struct Stage
{
    int Index=0, Side=0;
    float Start=0, End=0;
    bool Twin=false;
};
// One beat may call for one or both couriers. Time is fixed in simulation
// ticks. There is no lane steering in this mode, only two pairs of keys.
constexpr float DuoLane=326.f;
constexpr float DuoSpeed=2420.f;
constexpr int DuoHearts=5;
constexpr float DuoEarly=.643f;
constexpr float DuoLate=.165f;
struct DuetBeat
{
    int Tick=0, Side=0, Turn=0;
    std::array<int,2> Move{};
    float X() const {return float(Tick)*(DuoSpeed/120.f);}
};
struct Partner
{
    float Z=0.f,VZ=0.f,Slide=0.f,Tuck=0.f,Air=0.f,Land=0.f,Flash=0.f;
    int Moved=0, Last=-999, Clears=0, Faults=0, Perfects=0, Buffered=0;
};
struct DuetState
{
    std::array<Partner,2> Fox{};
    int Index=0, Sync=0, Chain=0, High=0, Repairs=0;
    float Pulse=0.f, Fault=0.f, Launch=0.f, Passage=0.f;
};
struct Course
{
    Mode Type=Mode::Voyage;
    unsigned Seed=0;
    std::vector<Piece> Roads;
    std::vector<Item> Items;
    std::vector<Mark> Marks;
    std::vector<Stage> Stages;
    std::vector<DuetBeat> Music;
    void MakeDuet();
    float FinishX=Beyond;
    int StageCount=0;
    void Generate(Mode M,unsigned Key);
    void Ensure(float At);
    float Nominal(float X) const;
    float Palette(float X) const;
    int StageAt(float X) const;
    int RouteAt(float X,int Prefer) const;
    bool Has(int Side,float X) const;
    Cue FallCause(int Side,float X) const;
    bool Available(int Side,float X,float Forecast) const;
    const Mark* Next(float X,int Side,bool Action=true) const;
    const Mark* NextTurn(float X,int Side) const;
    void BuildStage();
    void Road(float A,float B,int Side,bool Rare);
    void Sort();
};
struct Runner
{
    float X=0, Y=0, Z=0, VelY=0, VZ=0, Speed=0, Time=0;
    float Fold=0, Lock=0, Slide=0, Dash=0, Cool=0, Boost=0, Flight=0, Guard=0, Coyote=0;
    float Energy=0, Land=0, AirClock=0, AirTime=0, GlideTime=0, Lean=0, Blink=0;
    float Buffer=0, Soft=0, LastAct=-100, LastShift=-100, LastTurn=-100;
    float Magnet=0, Pose=0, Tuck=0, Style=0, Clock=0, Missed=0;
    int Side=0, Lane=0, Dir=0, Hearts=3, Combo=0, MaxCombo=0, Birds=0, Halos=0;
    int Perfects=0, Folds=0, Hits=0, Flights=0, Score=0, LastGate=-1, StageNo=0;
    std::array<float,3> GateX{};
    std::array<int,3> GateLane{};
    int GateIndex=0, SkyWins=0, CloudRings=0;
    float Petal=0, Bloom=0, BloomX=0, BloomY=0;
    int BloomSide=0, Blooms=0, GoldRoutes=0, Triads=0;
    // The impact and counter live in Runner so a rewind restores the attack
    // exactly, including the travel of the phoenix between player and dragon.
    float Mirror=0.f, MirrorCool=0.f, Riposte=0.f, RiposteY=0.f, RiposteZ=0.f;
    float LockFlash=0.f, Eclipse=0.f, WarningX=-1.f, Released=0.f, LastVolley=-10.f;
    int Returned=0, Touched=0, Precise=0;
    bool Pure=false;
    bool Ground=true, Glide=false, Diving=false, Done=false, Won=false, Rare=false;
    bool Summon=false, Alighting=false;
    Cue LastCue=Cue::None;
    float Orientation() const { return float(Side) - Dir*(1.f-Curve(1.f-Fold/TurnDuration)); }
    float FoldBeat() const { float T=Unit(Fold/TurnDuration);return 4.f*T*(1.f-T); }
    int Multiplier() const { return std::min(8,1+Combo/8); }
    int Total() const { return Score+int(X/25.f); }
};
struct Snapshot
{
    Runner R;
    unsigned Tick=0;
};
struct Run
{
    Course Map;
    Runner R;
    DuetState Pair;
    std::vector<Signal> Events;
    std::vector<Snapshot> History;
    unsigned TickNumber=0;
    bool Gentle=false;
    float Rewind=0, FromX=0, ToX=0, CrashY=0, CrashZ=0, CrashOrientation=0;
    int Revivals=0, CreditedGate=-1, CreditedMirrors=0;
    Cue Error=Cue::None;
    void Start(Mode Type,unsigned Seed);
    void Tick(Controls In,float Dt=Step);
    Controls Pilot(bool Risky=false,bool Ride=true) const;
    int Direction() const;
    bool CanFold(int Dir) const;
    bool Rotate(int Dir);
    float Approach(float Target) const;
    bool Protected(const Mark& A,float Eta) const;
    bool Duel() const { return Map.Type==Mode::Dragon && R.Returned<DragonSeals; }
    float PearlETA() const;
    void DuelTick(Controls& In,float Dt);
    void Deflect();
    void DragonFinish();
    void TickDuet(Controls In);
    Controls PilotDuet() const;
    const DuetBeat* NextBeat() const;
    float BeatETA() const;
    float GuideScale() const;
    void Resolve(Mark& A);
    void Hit(Cue Cause);
    void Charge(float Energy);
    void Award(int Value,bool Perfect=false,Cue Cause=Cue::None,bool TickCombo=true);
    void Emit(Event What,int Value=0,Cue Why=Cue::None);
    void SaveFrame();
    void Restore();
    float DisplayX() const;
    float DisplayRoll() const;
};
}