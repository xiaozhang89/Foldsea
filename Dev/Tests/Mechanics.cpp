// These tests use the same course builder and 120 Hz integration as the packaged game.
#include "FoldRun.h"
#include <stdexcept>
#include <cstdio>
#include <algorithm>
#include <string>
using namespace FoldSim;

static void Require(bool OK,const char* What)
{
    if(!OK)throw std::runtime_error(What);
}
static const char* Label(Event E)
{
    switch(E)
    {
        case Event::Boost:return "boost";
        case Event::Fold:return "fold";
        case Event::Flight:return "ride";
        case Event::Return:return "dismount";
        case Event::Blossom:return "bloom";
        case Event::Jump:return "jump";
        case Event::Duck:return "slide";
        case Event::Dash:return "dash";
        case Event::Break:return "shatter";
        case Event::Checkpoint:return "checkpoint";
        case Event::Switch:return "goldpath";
        case Event::Sky:return "skyring";
        case Event::Finish:return "finish";
        case Event::Spring:return "spring";
        case Event::Hit:return "hit";
        case Event::Halo:return "halo";
        case Event::Flame:return "roar";
        case Event::Mirror:return "mirror";
        case Event::Phoenix:return "phoenix";
        case Event::LockBreak:return "lock";
        case Event::Unbound:return "free";
        case Event::Scorch:return "miss";
        default:return nullptr;
    }
}

static void Basics(const Run& S)
{
    const auto& R=S.R;
    Require(std::isfinite(R.X) && std::isfinite(R.Y) && std::isfinite(R.Z),"nonfinite pose");
    Require(R.Side>=0 && R.Side<4 && std::abs(R.Lane)<=1,"invalid road or lane");
    Require(R.Combo<=R.MaxCombo && R.Birds>=0 && R.Score>=0 && R.Hearts>=0 && R.Hearts<=3,"invalid count");
    Require(R.Flight>=0 && R.Flight<=ChargeDuration && R.Energy>=0 && R.Energy<=100,"energy out of range");
    Require(R.SkyWins<=R.GateIndex && R.GateIndex<=3 && R.Triads<=R.Flights,"gate index error");
    Require(R.Petal>=0 && R.Petal<=.72f && R.Bloom>=0 && R.Bloom<=1,"flower times");
    Require(S.History.size()<=60 && S.Map.Items.size()<2200 && S.Map.Roads.size()<720,"retired terrain retained");
}
static void RunFilm()
{
    Run S;S.Start(Mode::Voyage,1);
    std::vector<Controls> Script;
    std::FILE* Log=nullptr;
    if(fopen_s(&Log,"timeline.csv","w") || !Log)throw std::runtime_error("cannot open timeline");
    std::fprintf(Log,"frame,film_seconds,seconds,metres,event,value,score,side\n");
    int Rose=0,StepsAboveWater=0;
    for(int T=0;!S.R.Done && T<30000;++T)
    {
        auto I=S.Pilot(true,true);
        Script.push_back(I); S.Tick(I);Basics(S);
        if(S.R.Ground && !S.Map.Has(S.R.Side,S.R.X) && S.R.Bloom>.36f && S.R.Guard<=0.f)
            ++StepsAboveWater;
        for(const auto& E:S.Events)
        {
            if(E.What==Event::Blossom)
            {
                ++Rose;
                Require(S.R.Petal==0.f && S.R.Bloom>.9f && S.R.Magnet>0.f && S.R.Boost>0.f && S.R.Cool<=0.f,"incomplete flower response");
            }
            if(const char* Name=Label(E.What))
                std::fprintf(Log,"%d,%.5f,%.5f,%.2f,%s,%d,%d,%d\n",150+T/2,(150+T/2)/60.,S.R.Clock,S.R.X*.01f,Name,E.Value,S.R.Total(),S.R.Side);
        }
    }
    std::fclose(Log);
    const auto& A=S.R;
    Require(A.Won && !A.Hits && A.Folds==11,"voyage failed");
    Require(Rose>=3 && Rose==A.Blooms && StepsAboveWater>0,"bloom never supported the player above a gap");
    Require(A.Triads==A.Flights && A.Flights>1 && A.CloudRings==A.Triads*3,"aerial gates not reachable");
    Require(A.GoldRoutes>=3 && A.MaxCombo>=150,"voyage achievements unreachable");
    Run B;B.Start(Mode::Voyage,998);
    for(const auto& I:Script)B.Tick(I);
    Require(A.X==B.R.X && A.Y==B.R.Y && A.Clock==B.R.Clock && A.Total()==B.R.Total() &&
        B.R.GoldRoutes==A.GoldRoutes && B.R.Blooms==A.Blooms,"control replay diverged");
    std::printf("VOYAGE time=%.3f s score=%d folds=%d gold_branches=%d trios=%d blooms=%d bridge_ticks=%d replayed=%zu\n",
        A.Clock,A.Total(),A.Folds,A.GoldRoutes,A.Triads,A.Blooms,StepsAboveWater,Script.size());
}

static void Resources()
{
    Run S;S.Start(Mode::Voyage,1);
    bool Asked=false,Queued=false,Consumed=false;
    for(int I=0;I<3000 && !Consumed;++I)
    {
        Controls Q=S.Pilot(false,false);
        if(S.R.Fold>.32f && !Asked)
        {
            S.R.Energy=100.f;Q.Fly=true;Asked=true;
        }
        S.Tick(Q);
        Queued|=S.R.Summon && S.R.Fold>0.f;
        Consumed|=S.R.Flight>0.f && !S.R.Summon && S.R.Energy<1.f;
    }
    Require(Asked && Queued && Consumed,"single flight press lost during fold");
    Run B;B.Start(Mode::Tempest,33);
    for(int T=0;!B.R.Done && T<30000;++T)B.Tick({});
    Require(B.R.Done && !B.R.Won && B.R.Hits==2 && B.Revivals==1,"one-rewind challenge policy");
    Run D;D.Start(Mode::Daily,20261226);
    Run E;E.Start(Mode::Daily,20261226);
    Run F;F.Start(Mode::Daily,20261227);
    Require(D.Map.FinishX==E.Map.FinishX && D.Map.Marks.size()==E.Map.Marks.size(),"unstable daily seed");
    int Changes=int(D.Map.Marks.size()!=F.Map.Marks.size());
    for(size_t I=0;I<D.Map.Marks.size();++I)
    {
        auto& A=D.Map.Marks[I];auto& M=E.Map.Marks[I];
        Require(A.X==M.X && A.Lane==M.Lane && A.Side==M.Side && A.Kind==M.Kind,"daily course drift");
        if(I<F.Map.Marks.size() && A.Kind!=F.Map.Marks[I].Kind)++Changes;
    }
    Require(Changes>0,"daily challenges did not change");
    std::printf("QUEUE one press while folding PASS, TEMPEST lives PASS, DAILY reproducible and distinct PASS\n");
}
static void Recovery()
{
    Run S;S.Start(Mode::Voyage,1);
    int Revivals=0, Changes=0;
    for(int T=0;!S.R.Done && T<90000;++T)
    {
        int Before=S.R.Hits;
        S.Tick(S.R.Hits<16?Controls{}:S.Pilot(true,true));
        Basics(S);
        if(S.R.Hits!=Before)
        {
            ++Revivals;
            Require(S.Rewind>0 && S.R.Guard>=1.6f && S.R.Combo==0,"unsafe recovery state");
        }
        if(T%17==0 || S.Rewind>0)
        {
            int Birds=0,Rings=0;
            for(const auto& I:S.Map.Items)if(I.Taken)
            {
                if(I.Kind==EFoldProp::Ring)++Rings;else ++Birds;
            }
            Require(S.R.Birds==Birds && S.R.Halos==Rings,"duplicate or unassigned collectible after rewind");
            ++Changes;
        }
    }
    Require(S.R.Won && Revivals==16,"repeated mistake did not recover");
    std::printf("ROLLBACK hits=%d audited_pickup_states=%d finish=PASS\n",Revivals,Changes);
}
static void Endless()
{
    size_t PeakRoads=0,PeakItems=0;
    int Contacts=0;
    for(unsigned Seed: {1735576u,6240003u,12588211u,13171686u})
    {
        Run S;S.Start(Mode::Endless,Seed);
        for(int I=0;I<410000 && S.R.X<10000000.f && !S.R.Done;++I)
        {
            S.Tick(S.Pilot((Seed&1)==0,true));Basics(S);
            PeakRoads=std::max(PeakRoads,S.Map.Roads.size());PeakItems=std::max(PeakItems,S.Map.Items.size());
        }
        std::printf("ENDLESS seed=%u distance=%.2f km hits=%d rolls=%d rides=%d\n",Seed,S.R.X*.00001,S.R.Hits,S.R.Folds,S.R.Flights);
        Require(S.R.X>=10000000.f && !S.R.Done,"endless simulation stalled");
        Contacts+=S.R.Hits;
    }
    std::printf("ENDLESS peak_live_roads=%zu peak_live_pickups=%zu contacts=%d\n",PeakRoads,PeakItems,Contacts);
    Require(Contacts==0,"endless impact on a directed route");
}
static void Dragons()
{
    int Passed=0,Failed=0,Flown=0;
    for(int Mask=4095;Mask>=0;--Mask)
    {
        Run S;S.Start(Mode::Dragon,5);
        const bool Clean=(Mask==4095);
        std::FILE* Log=nullptr;
        if(Clean) {
            fopen_s(&Log,"dragon.csv","w");
            if(Log)std::fprintf(Log,"frame,film_seconds,seconds,metres,event,value,score,side\n");
        }
        int Launches=0,Flames=0,Hits=0,Frees=0,Miss=0, N=0;
        for(int T=0;T<20000 && !S.R.Done;++T)
        {
            Controls I=S.Pilot((Mask&1)!=0,true);
            const int Shot=S.R.Touched;
            if(S.Duel()) {
                I.Fly=false;
                const float Threshold=Clean?.157f:((Mask>>1)%3==0?.615f:(Mask>>1)%3==1?.305f:.052f);
                if(S.PearlETA()<=Threshold && !S.R.Mirror && (Mask&(1<<Shot))) I.Fly=true;
            }
            S.Tick(I);
            for(const auto& E:S.Events)
            {
                if(E.What==Event::Flame)++Flames;
                if(E.What==Event::Phoenix)++Launches;
                if(E.What==Event::Scorch)++Miss;
                if(E.What==Event::LockBreak)++Hits;
                if(E.What==Event::Unbound)++Frees;
                if(E.What==Event::Flight)Require(Frees==1,"flight before release");
                if(Log && Label(E.What))
                    std::fprintf(Log,"%d,%.5f,%.5f,%.2f,%s,%d,%d,%d\n",150+T/2,(150+T/2)/60.,S.R.Clock,S.R.X*.01,
                                 Label(E.What),E.Value,S.R.Total(),S.R.Side);
            }
            if(T%45==0)Basics(S);
        }
        if(Log)std::fclose(Log);
        int Expected=0;
        while(N<DragonShots && Expected<DragonSeals) {if(Mask & (1<<N))++Expected; ++N;}
        if(S.R.Hits || !S.R.Done || Expected!=S.R.Returned || Hits!=Expected || Flames!=N || Miss!=N-Expected ||
            Frees!=int(Expected==DragonSeals) || Launches!=Expected || S.R.Won!=(Expected==DragonSeals)){
            std::printf("mask=%d hits=%d done=%d win=%d shots=%d/%d expected=%d returned=%d lock=%d misses=%d freed=%d\n",
                Mask,S.R.Hits,int(S.R.Done),int(S.R.Won),Flames,N,Expected,S.R.Returned,Hits,Miss,Frees);
            Require(false,"attack schedule or duel outcome");
        }
        if(Clean) {
            Require(S.R.Precise==DragonSeals && S.R.Flights>0 && S.R.Hearts==3,"reward for perfect counter");
            std::printf("DRAGON time=%.3fs distance=%.2fm score=%d folds=%d counters=%d precise=%d rides=%d birds=%d\n",
                     S.R.Clock,S.R.X*.01,S.R.Total(),S.R.Folds,S.R.Returned,S.R.Precise,S.R.Flights,S.R.Birds);
        }
        if(S.R.Won)++Passed;else ++Failed;
        if(S.R.Flights)++Flown;
    }
    Require(Passed==794 && Failed==3302,"outcome totals");
    std::printf("DRAGON input masks=4096 won=%d lost=%d took_flight=%d all outcomes correct\n",Passed,Failed,Flown);
}
#include "Audit.cpp"
#include "Duet.cpp"
int main()
{
    try {RunFilm(); Resources(); Recovery(); Endless(); AuditRewind(); AuditDuet(); Dragons();std::puts("MECHANICS PASS");return 0;}
    catch(const std::exception& E){std::printf("MECHANICS FAIL %s\n",E.what());return 1;}
}
