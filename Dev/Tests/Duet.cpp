// Include from Mechanics.cpp, or define FOLD_DUET_STANDALONE and link
// FoldCourse.cpp, FoldRun.cpp and FoldDuet.cpp. No engine or clock needed.
#include "FoldRun.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

namespace FoldDuetAudit
{
using namespace FoldSim;
using Hands=std::array<int,2>;

static void Check(bool Ok,const char* Text,int Index=-1)
{
    if(!Ok) throw std::runtime_error(std::string("duet: ")+Text+
        (Index<0?std::string{}:" at beat "+std::to_string(Index+1)));
}

static int Events(const Run& S,Event What)
{
    return int(std::count_if(S.Events.begin(),S.Events.end(),[What](const Signal& E){return E.What==What;}));
}

static void Chart(const Run& S)
{
    const auto& M=S.Map.Music;
    Check(M.size()==48 && S.R.Hearts==5 && DuoHearts==5,"starting state");
    Hands Calls{},Jumps{};
    int Side=0,Turns=0,Patterns[9]{},Shortest=99999,Longest=0;
    for(int J=0;J<int(M.size());++J)
    {
        const auto& B=M[J];
        Check(B.Side==Side && B.Tick>0 && B.Tick%4==0,"road or frame alignment",J);
        Check(B.Move!=Hands{},"empty obstacle",J);
        if(J)
        {
            int Space=B.Tick-M[J-1].Tick;
            Shortest=std::min(Shortest,Space);Longest=std::max(Longest,Space);
            Check(Space>=144,"less than 1.2 s between inputs",J);
        }
        for(int I=0;I<2;++I)
        {
            Check(std::abs(B.Move[I])<=1,"invalid hand command",J);
            Calls[I]+=B.Move[I]!=0;Jumps[I]+=B.Move[I]>0;
        }
        ++Patterns[4+3*B.Move[0]+B.Move[1]];
        if(!B.Turn) continue;
        ++Turns;
        Check(B.Move==Hands{1,1} && std::abs(B.Turn)==1,"fold requires both jumps",J);
        Check(S.Map.Has(Side,B.X()-.25f*DuoSpeed),"missing approach",J);
        for(int Lane=0;Lane<4;++Lane)
            Check(!S.Map.Has(Lane,B.X()) && !S.Map.Has(Lane,B.X()+.25f*DuoSpeed),"no open water",J);
        Side=Mod4(Side+B.Turn);
        Check(S.Map.Has(Side,B.X()+.55f*DuoSpeed),"missing landing deck",J);
    }
    for(int I=0;I<9;++I) if(I!=4) Check(Patterns[I]>0,"missing solo, mirrored or opposed pattern");
    Check(std::abs(Calls[0]-Calls[1])<=1 && std::abs(Jumps[0]-Jumps[1])<=3,"uneven hand workload");
    Check(Shortest<Longest && Turns==7 && S.Map.FinishX>M.back().X(),"rhythm, folds or finish");
    std::printf("DUET beats=%zu actions=%d+%d jumps=%d+%d solo=%d matched=%d opposed=%d folds=%d spacing=%d..%d ticks\n",
        M.size(),Calls[0],Calls[1],Jumps[0],Jumps[1],Patterns[1]+Patterns[3]+Patterns[5]+Patterns[7],
        Patterns[0]+Patterns[8],Patterns[2]+Patterns[6],Turns,Shortest,Longest);
}

// The first four solos isolate W, Up, S and Down. Probe every lead from a
// press exactly on the obstacle (too late) to 110 ticks before it. The
// physics allow a little more leeway than the highlighted guidance window.
static void Boundaries(Run Base)
{
    for(int J=0;J<4;++J)
    {
        const auto& B=Base.Map.Music[J];
        const int I=J%2,Act=J<2?1:-1;
        Check(B.Move[I]==Act && B.Move[1-I]==0,"opening solo changed",J);
        while(!Base.R.Done && int(Base.TickNumber)<B.Tick-110) Base.Tick(Base.Pilot());
        const auto Other=Base.Pair.Fox[1-I];
        for(int Lead=0;Lead<=110;++Lead)
        {
            Run S=Base;
            while(!S.R.Done && int(S.TickNumber)<B.Tick)
            {
                Controls Input;
                if(int(S.TickNumber)==B.Tick-Lead) Input.Duet[I]=Act;
                S.Tick(Input);
            }
            const auto& F=S.Pair.Fox[I];
            const auto& Rest=S.Pair.Fox[1-I];
            const bool Safe=Act>0?Lead>=9 && Lead<=101:Lead>=1 && Lead<=92;
            const bool Perfect=Lead>=35 && Lead<=61;
            Check((S.R.Hits==0)==Safe && F.Clears-Base.Pair.Fox[I].Clears==int(Safe),"physical clearance boundary",J);
            Check(F.Perfects-Base.Pair.Fox[I].Perfects==int(Perfect),"perfect timing boundary",J);
            Check(Rest.Last==Other.Last && Rest.Clears==Other.Clears && Rest.Faults==Other.Faults,"input crossed hands",J);
            if(Lead*Step>=DuoLate && Lead*Step<=DuoEarly) Check(Safe,"prompt outside physical clearance",J);
        }
    }
}

// Exhaust both green windows of each fast jump pair. An early second
// press may arrive before landing. Its original tick must determine sync.
static int JumpPairs(const Run& Base)
{
    const int Low=int(std::ceil(DuoLate/Step)),High=int(std::floor(DuoEarly/Step));
    const auto& Music=Base.Map.Music;
    int Cases=0,Pairs=0,Misses=0;
    Check(Low<=20 && High>=77,"guidance window unexpectedly narrowed");
    for(int J=1;J<int(Music.size());++J) for(int I=0;I<2;++I)
    {
        const auto& A=Music[J-1];const auto& B=Music[J];
        if(B.Tick-A.Tick>144 || A.Move[I]!=1 || B.Move[I]!=1) continue;
        ++Pairs;
        Run Before=Base;
        while(!Before.R.Done && int(Before.TickNumber)<A.Tick-High) Before.Tick(Before.Pilot());
        for(int Lead=Low;Lead<=High;++Lead)
        {
            Run Half=Before;
            while(!Half.R.Done && int(Half.TickNumber)<A.Tick)
            {
                Controls In=Half.Pilot();
                In.Duet[I]=int(Half.TickNumber)==A.Tick-Lead?1:0;
                Half.Tick(In);
            }
            Check(!Half.R.Hits,"first press outside usable window",J-1);
            for(int Next=Low;Next<=High;++Next)
            {
                Run S=Half;
                while(!S.R.Done && int(S.TickNumber)<B.Tick)
                {
                    Controls In;
                    if(int(S.TickNumber)==B.Tick-Next) In.Duet=B.Move;
                    S.Tick(In);
                }
                ++Cases;
                if(S.R.Hits || S.Pair.Fox[I].Last!=B.Tick-Next || S.Pair.Sync!=Half.Pair.Sync+1)
                {
                    if(!Misses) std::printf("DUET lost jump beat=%d hand=%d leads=%d,%d\n",J+1,I+1,Lead,Next);
                    ++Misses;
                }
            }
        }
    }
    Check(Pairs>=2,"fast jump coverage missing");
    if(Misses) throw std::runtime_error("duet: failed "+std::to_string(Misses)+"/"+std::to_string(Cases)+" legal jump pairs");
    return Cases;
}

// When the player reacts to the preview instead of the illuminated key,
// a second, correctly timed press should still clear the same hurdle or gate.
// Judge the result only; a buffered jump and a midair save are both valid.
static int CorrectionWindows(const Run& Base)
{
    int Cases=0,Misses=0;
    for(int J=0;J<4;++J)
    {
        const int I=J%2;
        const auto& B=Base.Map.Music[J];
        Run Before=Base;
        while(!Before.R.Done && int(Before.TickNumber)<B.Tick-145) Before.Tick(Before.Pilot());
        Check(B.Move[I]!=0 && !Before.R.Hits && Before.Pair.Index==J,"missing opening solo",J);
        for(int First=78;First<=145;++First) for(int Retry=20;Retry<=77;++Retry)
        {
            Run S=Before;
            while(!S.R.Done && int(S.TickNumber)<B.Tick)
            {
                const int Lead=B.Tick-int(S.TickNumber);
                Controls In;
                if(Lead==First || Lead==Retry) In.Duet[I]=B.Move[I];
                S.Tick(In);
            }
            ++Cases;
            if(S.R.Hits || S.Pair.Index!=J+1 || S.Pair.Fox[I].Clears!=Before.Pair.Fox[I].Clears+1)
            {
                if(!Misses) std::printf("DUET lost correction beat=%d hand=%d leads=%d,%d\n",J+1,I+1,First,Retry);
                ++Misses;
            }
        }
    }
    if(Misses) throw std::runtime_error("duet: failed "+std::to_string(Misses)+"/"+std::to_string(Cases)+" early corrections");
    return Cases;
}

struct Press
{
    Hands Move{},Lead{48,48};
};
using Script=std::vector<Press>;

// Sample the two players independently on render frames. A real key edge is
// delivered on the first frame at or after its due tick, then cleared before
// the next 120 Hz step. Check against captured press times, not anim poses.
static Run Play(Run S,const Script& Keys,int Hz)
{
    const int Substeps=120/Hz;
    Hands Pressed{-999,-999},Faults{},Clears{},Perfects{};
    int Hearts=5,Hits=0,Sync=0,Chain=0,High=0,Repairs=0,Folds=0;
    bool Crossing=false,Lifted=false;
    for(int Frame=0;Frame<Hz*100 && !S.R.Done;++Frame)
    {
        Controls In;
        const int At=int(S.TickNumber);
        if(const auto* B=S.NextBeat())
        {
            const auto& Key=Keys[S.Pair.Index];
            for(int I=0;I<2;++I)
            {
                const int Due=B->Tick-Key.Lead[I];
                if(Key.Move[I] && At>=Due && At<Due+Substeps)
                {
                    In.Duet[I]=Key.Move[I];Pressed[I]=At;
                }
            }
        }
        for(int T=0;T<Substeps && !S.R.Done;++T)
        {
            const int J=S.Pair.Index;
            const auto* B=S.NextBeat();
            const bool Resolve=B && int(S.TickNumber)+1==B->Tick;
            if(B && T==0)
                Check(std::abs(S.BeatETA()-float(B->Tick-int(S.TickNumber))/120.f)<.00001f,"HUD countdown drift",J);
            S.Tick(In);In.ClearEdges();
            Check(In.Duet==Hands{},"key repeated across substeps",J);
            Check(S.Pair.Index==J+int(Resolve),"beat skipped or double judged",J);
            if(Crossing)
            {
                if(S.Map.Has(S.R.Side,S.R.X)) Crossing=false;
                else Check(S.Pair.Passage>0.f && (S.Pair.Launch>0.f)==Lifted,"lost support over water",J-1);
            }
            if(!Resolve)
            {
                Check(S.R.Hearts==Hearts && S.R.Hits==Hits,"health changed between beats",J);
                continue;
            }
            Check(std::abs(S.R.X-B->X())<.1f,"judgment detached from obstacle",J);
            int Miss=0,Parts=0;
            for(int I=0;I<2;++I)
            {
                if(!B->Move[I])continue;
                ++Parts;
                const int Lead=B->Tick-Pressed[I];
                if(Keys[J].Move[I]!=B->Move[I]){++Miss;++Faults[I];}
                else
                {
                    ++Clears[I];Perfects[I]+=Lead>=35 && Lead<=61;
                    Check(S.Pair.Fox[I].Last==Pressed[I],"lost or retimed press",J);
                }
            }
            const bool Together=!Miss && Parts==2 && std::abs(Pressed[0]-Pressed[1])<=16;
            if(Miss){++Hits;--Hearts;Chain=0;}
            else if(Together){++Sync;++Chain;High=std::max(High,Chain);}
            else if(Parts==2) Chain=0;
            const bool Mend=Together && Chain%3==0 && Hearts<5;
            if(Mend){++Hearts;++Repairs;}
            Check(S.R.Hearts==Hearts && S.R.Hits==Hits && S.Rewind==0.f,"wrong shared damage or healing",J);
            Check(S.Pair.Sync==Sync && S.Pair.Chain==Chain && S.Pair.High==High,"synchrony or streak boundary",J);
            Check(S.Pair.Repairs==Repairs && Events(S,Event::Mend)==int(Mend),"third synchrony or health cap",J);
            Check(Events(S,Event::InTime)==int(Together) && Events(S,Event::Fray)==Miss,"incorrect partner feedback",J);
            for(int I=0;I<2;++I)
            {
                const auto& F=S.Pair.Fox[I];
                Check(F.Faults==Faults[I] && F.Clears==Clears[I] && F.Perfects==Perfects[I],"individual judgment",J);
            }
            if(Hearts==0)
            {
                Check(S.R.Done && !S.R.Won && Events(S,Event::Out)==1,"missing shared defeat",J);
                break;
            }
            if(B->Turn)
            {
                ++Folds;Crossing=true;Lifted=!Miss;
                Check(S.R.Side==Mod4(B->Side+B->Turn) && S.Pair.Passage>=.48f,"lost bridge after turn",J);
                Check((S.Pair.Launch>0.f)==!Miss && Events(S,Event::DoubleLift)==int(!Miss),"joint lift on a miss",J);
            }
            Check(S.R.Folds==Folds,"wrong number of turns",J);
        }
    }
    Check(!Crossing && S.R.Done && S.R.Won==(Hearts>0) && !S.NextBeat(),"run stalled or wrong outcome");
    if(S.R.Won)
    {
        Check(S.Pair.Index==int(Keys.size()) && S.R.Folds==7 && S.R.X>=S.Map.FinishX &&
              Events(S,Event::Finish)==1,"premature or silent finish");
        Check(S.R.Birds==Clears[0]+Clears[1] && S.R.Perfects==Perfects[0]+Perfects[1],"wrong totals");
    }
    return S;
}

static int Sessions(const Run& Base)
{
    Script Exact;
    for(const auto& B:Base.Map.Music) Exact.push_back({B.Move});
    Run Demo=Base;
    for(int T=0;T<12000 && !Demo.R.Done;++T) Demo.Tick(Demo.Pilot(true,true));
    Check(Demo.R.Won && !Demo.R.Hits && Demo.R.Folds==7,"demo cannot complete the chart");
    int Cases=0;
    for(int Hz:{30,60,120})
    {
        Run Perfect=Play(Base,Exact,Hz);++Cases;
        Check(Perfect.R.Total()==Demo.R.Total() && Perfect.TickNumber==Demo.TickNumber,"frame-dependent scoring or finish");
        Check(Perfect.R.Won && !Perfect.R.Hits && Perfect.R.Perfects==Perfect.R.Birds &&
              Perfect.Pair.Sync==36 && !Perfect.Pair.Repairs,"ideal run or heart cap");
        for(int Hand:{0,1})
        {
            Script Silent=Exact;
            for(auto& K:Silent)K.Move[Hand]=0;
            Run Lost=Play(Base,Silent,Hz);++Cases;
            Check(!Lost.R.Won && Lost.R.Hits==5 && Lost.Pair.Fox[1-Hand].Faults==0,"one hand carried the run");
        }
        for(int Phase:{0,1})
        {
            Script Edges=Exact;
            // Alternate first and last safe frames in both directions.
            for(int J=0;J<int(Edges.size());++J)
                Edges[J].Lead=(J+Phase)%2 ? Hands{20,77} : Hands{77,20};
            Run Edge=Play(Base,Edges,Hz);++Cases;
            Check(Edge.R.Won && !Edge.R.Hits && !Edge.Pair.Sync,"opposite edges of the safe window");
        }
        for(unsigned Seed=1;Seed<=24;++Seed)
        {
            // Independent 100 ms scatter plus a persistent hand bias of up
            // to 67 ms. The two players need not aim for the same frame.
            Script Human=Exact;
            unsigned State=Seed;
            auto Pick=[&](int N){State=1664525u*State+1013904223u;return int((State>>8)%unsigned(N));};
            Hands Bias{Pick(17)-8,Pick(17)-8};
            for(auto& K:Human) for(int I=0;I<2;++I) K.Lead[I]=48+Bias[I]+Pick(25)-12;
            Run R=Play(Base,Human,Hz);++Cases;
            Check(R.R.Won && !R.R.Hits,"valid human timing failed");
        }
    }
    for(int Offset:{-17,-16,16,17})
    {
        Script Apart=Exact;
        for(auto& K:Apart)K.Lead[1]+=Offset;
        Run R=Play(Base,Apart,120);++Cases;
        Check(R.R.Won && R.Pair.Sync==(std::abs(Offset)<=16?36:0),"16-tick sync cutoff");
    }
    // Miss each fold with either or both hands. Exercise wrong keys and
    // no input separately, including the final turn and the next repair.
    for(int J=0;J<int(Exact.size());++J) if(Base.Map.Music[J].Turn)
        for(int Mask:{1,2,3}) for(int Wrong:{0,-1})
        {
            Script Error=Exact;
            for(int I=0;I<2;++I) if(Mask&(1<<I)) Error[J].Move[I]=Wrong;
            Run R=Play(Base,Error,60);++Cases;
            Check(R.R.Won && R.R.Hits==1 && R.Pair.Repairs==1 && R.R.Hearts==5,"recoverable fold error",J);
        }
    // Taking four opening faults leaves one heart. Twelve later paired
    // successes can refill the whole reserve, but never exceed five.
    Script Recover=Exact;
    for(int J=0;J<4;++J)Recover[J].Move={};
    Run Comeback=Play(Base,Recover,30);++Cases;
    Check(Comeback.R.Won && Comeback.R.Hits==4 && Comeback.Pair.Repairs==4 && Comeback.R.Hearts==5,
          "comeback from last heart");
    for(int J=0;J<int(Exact.size());++J) if(Exact[J].Move[0]*Exact[J].Move[1]==-1)
    {
        Script Swapped=Exact;
        std::swap(Swapped[J].Move[0],Swapped[J].Move[1]);
        Run R=Play(Base,Swapped,120);++Cases;
        Check(R.R.Won && R.R.Hits==1 && R.Pair.Fox[0].Faults==1 && R.Pair.Fox[1].Faults==1,
              "swapped hands on opposite moves",J);
    }
    Script Idle=Exact;
    for(auto& K:Idle)K.Move={};
    Run Out=Play(Base,Idle,60);++Cases;
    Check(!Out.R.Won && Out.Pair.Index==5 && Out.R.Hits==5,"two misses cost two hearts");
    return Cases;
}
}

void AuditDuet()
{
    using namespace FoldDuetAudit;
    Run S;S.Start(Mode::Duet,42u);
    Chart(S);
    Boundaries(S);
    const int Pairs=JumpPairs(S);
    const int Corrections=CorrectionWindows(S);
    const int Plays=Sessions(S);
    std::printf("DUET PASS solo_windows=444 jump_pairs=%d corrected=%d sessions=%d rates=30/60/120\n",Pairs,Corrections,Plays);
}

#ifdef FOLD_DUET_STANDALONE
int main()
{
    try {AuditDuet();return 0;}
    catch(const std::runtime_error& E){std::fprintf(stderr,"%s\n",E.what());return 1;}
}
#endif
