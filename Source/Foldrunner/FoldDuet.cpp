#include "FoldRun.h"

// Two hands on a single keyboard. The same score can be played by one
// person, by two friends, or by using two sides of a single gamepad.
namespace FoldSim
{
namespace Choreography
{
// One quarter is 400 ms. A foot clears the rail a quarter after the
// downbeat, so the action itself and its associated sound land on the beat.
constexpr int Quarter=48;
constexpr int Bars=8;
constexpr int Columns=6;
constexpr int Distance[Bars][Columns]={
    {0,4,8,12,16,20}, {0,4,8,12,16,20}, {0,4,8,11,15,20}, {0,3,7,11,16,20},
    {0,4,7,11,15,20}, {0,3,7,10,15,20}, {0,4,7,11,15,20}, {0,3,6,10,14,20}
};
// +1 vaults a red hurdle, -1 goes under a gate, 0 is a rest.
constexpr int L[Bars][Columns]={
    { 1, 0,-1, 0, 1, 1}, { 0, 1,-1, 1,-1, 1}, { 1,-1, 1, 0,-1, 1}, { 1, 0,-1, 1, 1, 1},
    {-1, 1, 1,-1, 1, 1}, { 1,-1, 0, 1,-1, 1}, {-1, 1,-1, 1, 1, 1}, { 1,-1, 1,-1, 1, 1}
};
constexpr int R[Bars][Columns]={
    { 0, 1, 0,-1, 1, 1}, { 1, 0,-1,-1, 1, 1}, {-1, 1, 0, 1,-1, 1}, { 0,-1, 1,-1, 1, 1},
    { 1,-1, 1, 1,-1, 1}, { 1, 0,-1,-1, 1, 1}, {-1, 1, 1,-1,-1, 1}, { 1,-1, 1, 1,-1, 1}
};
constexpr int Spin[Bars]={-1,1,1,-1,-1,-1,1,0};
static float EaseDown(float V){return std::max(0.f,V-Step);}
}

void Course::MakeDuet()
{
    using namespace Choreography;
    StageCount=Bars; Seed=542773u;
    int Side=0;
    float From=0;
    for(int I=0;I<Bars;++I)
    {
        const bool Last=I==Bars-1;
        for(int J=0;J<Columns;++J)
        {
            int Tick=(8+I*24+Distance[I][J]+1)*Quarter;
            Music.push_back({Tick,Side,J==Columns-1?Spin[I]:0,{L[I][J],R[I][J]}});
        }
        const float End=Last?DuoSpeed*81.6f:Music.back().X();
        Stages.push_back({I,Side,From,End,false});
        // During a paired leap the ribbon opens across a real break in the
        // scenery. The two contiguous decks never intersect the wings.
        Road(I==0?-5000.f:From+.48f*DuoSpeed,Last?End+9500.f:End-.18f*DuoSpeed,Side,false);
        Side=Mod4(Side+Spin[I]);
        From=End;
    }
    FinishX=From;
    Marks.push_back({FinishX,Cue::Finish,Side});
    Sort();
}

const DuetBeat* Run::NextBeat() const
{
    if(R.Done || Pair.Index>=int(Map.Music.size()))return nullptr;
    return &Map.Music[Pair.Index];
}
float Run::BeatETA() const
{
    const auto* B=NextBeat();
    return B?float(B->Tick-int(TickNumber))*Step:Beyond;
}
Controls Run::PilotDuet() const
{
    Controls I;
    const auto* B=NextBeat();
    if(B && B->Tick-int(TickNumber)==Choreography::Quarter)
        I.Duet=B->Move;
    return I;
}

void Run::TickDuet(Controls In)
{
    using namespace Choreography;
    const auto* B=NextBeat();
    const int At=int(TickNumber);
    const auto CueAt=[this](Event What,int I,int Value)
    {
        const auto& F=Pair.Fox[I];
        Events.push_back({What,R.X,(I?DuoLane:-DuoLane),F.Z,R.Side,Value,Cue::None});
    };
    ++TickNumber;
    R.Clock=R.Time=float(TickNumber)*Step;
    R.X=float(TickNumber)*(DuoSpeed/120.f); R.Speed=DuoSpeed;
    R.Fold=EaseDown(R.Fold);
    Pair.Pulse=EaseDown(Pair.Pulse);Pair.Fault=EaseDown(Pair.Fault);
    Pair.Launch=EaseDown(Pair.Launch);Pair.Passage=EaseDown(Pair.Passage);
    R.Style=EaseDown(R.Style);
    for(int I=0;I<2;++I)
    {
        auto& F=Pair.Fox[I];
        F.Slide=EaseDown(F.Slide);F.Flash=EaseDown(F.Flash);F.Land=EaseDown(F.Land);
        // The last legal press on one jump and first legal press on
        // the next can be 87 ticks apart. Carry the new press down to
        // the landing without changing the timing used for synchrony.
        const int Lead=B?B->Tick-At:0;
        const bool Lit=B && Lead*Step<=DuoEarly && Lead*Step>=DuoLate;
        if(In.Duet[I]>0 && Lit && B->Move[I]==1 && F.Z>.1f)
        {
            // A very early accidental jump can still be corrected on the
            // beat. Keep a safe arc intact. If the landing leaves time,
            // buffer the second jump. Otherwise briefly catch the wind.
            float Height=F.Z,Velocity=F.VZ;
            int N=0;
            while(N<Lead && Height>0.f)
            {
                Velocity-=2650.f*Step;Height+=Velocity*Step;++N;
            }
            F.Last=At;F.Moved=1;F.Buffered=0;F.Slide=0.f;
            if(Height<=0.f && Lead-N>=10)
                F.Buffered=N+2;
            else if(Height<100.f)
            {
                const float Span=Lead*Step;
                F.VZ=(161.f-F.Z)/Span+1325.f*(Span+Step);
                CueAt(Event::Jump,I,I);
            }
        }
        else if(In.Duet[I]>0 && (F.Z<.1f || (F.VZ<0.f && F.Z<215.f)))
        {
            F.Buffered=29;F.Last=At;F.Moved=1;
        }
        if(In.Duet[I]<0 && (F.Slide<.32f || F.Z>0.f || (Lit && B->Move[I]<0)))
        {
            F.Buffered=0;
            if(F.Z>0.f)F.VZ=-2700.f;
            F.Slide=.764f;F.Last=At;F.Moved=-1;
            CueAt(Event::Duck,I,I);
        }
        if(F.Buffered>0 && F.Z<.1f)
        {
            F.Buffered=0;F.Slide=0.f;F.VZ=1225.f;
            CueAt(Event::Jump,I,I);
        }
        if(F.Buffered>0)--F.Buffered;
        if(F.Z>0.f || F.VZ>0.f)
        {
            F.VZ-=2650.f*Step;F.Z+=F.VZ*Step;
            if(F.Z<=0.f)
            {
                F.Z=F.VZ=0.f;F.Land=.22f;
                CueAt(Event::Land,I,0);
            }
        }
        F.Air+=((F.Z>0.f?1.f:0.f)-F.Air)*(.17f);
        F.Tuck+=((F.Slide>0.f?1.f:0.f)-F.Tuck)*(.24f);
    }
    if(B && int(TickNumber)>=B->Tick)
    {
        int Miss=0,Count=0,Perfects=0;
        for(int I=0;I<2;++I)
        {
            const int Act=B->Move[I];
            if(Act==0)continue;
            ++Count;
            auto& F=Pair.Fox[I];
            const float Dt=(B->Tick-F.Last)*Step;
            const bool Clear=F.Moved==Act && (Act>0?F.Z>=82.f:F.Slide>0 && F.Z<58.f);
            if(!Clear)
            {
                ++Miss;++F.Faults;F.Flash=.55f;
                CueAt(Event::Fray,I,Act);
            }
            else
            {
                const bool Nice=std::abs(Dt-.4f)<=.112f;
                if(Nice){++F.Perfects;++Perfects;}
                ++F.Clears;++R.Birds;
                Award(205,Nice);
                CueAt(Event::Bird,I,(R.Birds%5));
            }
        }
        ++Pair.Index;
        if(Miss>0)
        {
            ++R.Hits;R.Combo=0;Pair.Chain=0;Pair.Fault=.53f;
            Error=Cue::None;
            if(--R.Hearts<=0)
            {
                R.Done=true; R.Won=false;
                Emit(Event::Out);return;
            }
        }
        else
        {
            const bool Together=Count==2 && std::abs(Pair.Fox[0].Last-Pair.Fox[1].Last)<=16;
            if(Together)
            {
                ++Pair.Chain;++Pair.Sync;Pair.High=std::max(Pair.High,Pair.Chain);Pair.Pulse=.64f;
                Award(445,false,Cue::None,false);
                Emit(Event::InTime,Perfects);
                if(Pair.Chain%3==0 && R.Hearts<DuoHearts)
                {
                    ++R.Hearts;++Pair.Repairs;Emit(Event::Mend);
                }
            }
            else if(Count==2)Pair.Chain=0;
        }
        if(B->Turn!=0)
        {
            ++R.Folds; R.Dir=B->Turn;R.Side=Mod4(R.Side+R.Dir);
            R.Fold=TurnDuration; Pair.Passage=.875f;
            if(!Miss){Pair.Launch=.875f;Emit(Event::DoubleLift,R.Dir);}
            Emit(Event::Fold,R.Dir);
        }
    }
    R.StageNo=Map.StageAt(R.X);
    if(R.X>=Map.FinishX)
    {
        R.Done=true; R.Won=true;
        R.Score+=R.Hearts*820+Pair.Sync*280+Pair.High*136;
        Emit(Event::Finish,R.Total());
    }
}
}
