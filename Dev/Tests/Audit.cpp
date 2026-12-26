// Include from Mechanics.cpp, or define FOLD_AUDIT_STANDALONE and link with
// FoldCourse.cpp and FoldRun.cpp. All scenarios drive real 120 Hz input.
#include "FoldRun.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace FoldRewindAudit
{
using namespace FoldSim;

static void Check(bool Good,const char* Message)
{
    if(!Good) throw std::runtime_error(Message);
}

enum class Mistake { Walk, Tap, Glide, MissGap };

static void Fall(Mode Type,Mistake How)
{
    Run S; S.Start(Type,20261225u);
    const Cue Expected=How==Mistake::MissGap ? Cue::Gap : Cue::Turn;
    const bool TryJump=How==Mistake::Tap || How==Mistake::Glide;
    Mark Target{};
    bool Pressed=false,Jumped=false,Glided=false,Hit=false;
    // Run the main path up to its first matching prompt. At a turn, try
    // crossing with the normal gap input instead of folding to another road.
    for(int Tick=0;Tick<12000 && !S.R.Done && !S.R.Hits;++Tick)
    {
        Controls Input=S.Pilot(false,false);
        if(Target.Kind==Cue::None)
        {
            const Mark* M=S.Map.Next(S.R.X,S.R.Side);
            if(M && M->Kind==Expected) Target=*M;
        }
        if(Target.Kind!=Cue::None)
        {
            Input={};
            if(TryJump && !Pressed && S.Approach(Target.X)<.34f) Pressed=Input.Jump=true;
            Input.Holding=Pressed && How==Mistake::Glide;
        }
        S.Tick(Input);
        Glided|=S.R.Glide;
        for(const auto& E:S.Events)
        {
            Jumped|=Pressed && E.What==Event::Jump;
            if(E.What==Event::Hit)
            {
                Hit=true;
                Check(E.Why==Expected,"impact reported the wrong cause");
            }
        }
    }
    Check(Target.Kind==Expected && Hit && S.R.Hits==1 && S.Rewind>0.f,"target fall did not trigger rewind");
    Check(!S.Map.Has(Target.Side,S.FromX),"impact was not over open water");
    if(Expected==Cue::Gap)
        Check(std::abs(S.FromX-Target.X)<Target.Width*.5f,"missed the ordinary gap fixture");
    else
        Check(S.FromX>Target.X,"fell before the intended turn");
    if(TryJump) Check(Jumped,"jump input did not launch the runner");
    if(How==Mistake::Glide)
        Check(Glided && S.FromX>Target.X+1250.f,"glide did not exceed the former 12.5 m cutoff");
    for(int T=0;T<180 && S.Rewind>0.f;++T) S.Tick({});
    // The recovery toast reads Run::Error when Event::Save fires.
    const bool Woke=std::any_of(S.Events.begin(),S.Events.end(),[](const Signal& E){return E.What==Event::Save;});
    Check(Woke && S.Rewind<=0.f && S.Error==Expected,"wrong recovery lesson after rewind");
}

static void PeakCombo()
{
    Run S; S.Start(Mode::Voyage,1);
    int Peak=0;
    float SealX=-1.f;
    // The gold path without flight earns the seal shortly before a hazard.
    // Break the second streak too, so a later combo cannot hide a lost seal.
    for(int T=0;T<30000 && !S.R.Done;++T)
    {
        const int Before=S.R.Hits;
        if(S.R.Combo>=150 && SealX<0.f) SealX=S.R.X;
        const bool Miss=(Before==0 && SealX>=0.f) || (Before==1 && S.R.Combo>=112);
        S.Tick(Miss ? Controls{} : S.Pilot(true,false));
        Peak=std::max(Peak,S.R.Combo);
        if(S.R.Hits!=Before)
        {
            Check(S.Rewind>0.f && S.R.Combo==0,"rewind did not break the active combo");
            if(!Before)
                Check(SealX>0.f && S.ToX<SealX && SealX<S.FromX,"rewind did not cross the 150th combo");
            Check(S.R.MaxCombo==Peak,"rewind erased the earned combo record");
        }
    }
    Check(S.R.Won && S.R.Hits==2 && Peak>=150 && S.R.MaxCombo==Peak,"incorrect longest combo at finish");
}

static void GateCredit(bool Gold)
{
    Run S; S.Start(Mode::Endless,20261201u);
    const int Initial=S.R.Hearts;
    float First=-1.f,Next=-1.f;
    // Alternative roads can contain two marks at the same distance.
    for(const Mark& M:S.Map.Marks) if(M.Kind==Cue::Checkpoint)
    {
        if(First<0.f) First=M.X;
        else if(M.X>First) {Next=M.X;break;}
    }
    Check(First>0.f && Next>First,"missing two distinct checkpoints");
    bool Passed=false,Spent=false,Replayed=false;
    for(int T=0;T<12000 && !S.R.Done && S.R.X<Next+80.f;++T)
    {
        S.Tick(Passed && !Spent ? Controls{} : S.Pilot(Gold,false));
        // Stop steering on the actual gate tick. Waiting even a few frames
        // lets the pilot line up with the safe lane on the main path.
        if(!Passed && std::any_of(S.Events.begin(),S.Events.end(),
            [](const Signal& E){return E.What==Event::Checkpoint;}))
        {
            Check(!S.R.Hits && std::abs(S.R.X-First)<50.f && S.R.Hearts==Initial+1,"first gate failed to grant one rewind");
            Passed=true;
        }
        if(!Spent && S.R.Hits)
        {
            Check(Passed && S.Rewind>0.f && S.ToX<First && First<S.FromX,"rewind did not cross the first gate");
            Check(S.R.Hearts==Initial,"crash failed to spend one rewind");
            Spent=true;
        }
        if(Spent && S.R.X>First+80.f && S.R.X<Next-80.f)
        {
            Check(S.R.Hearts==Initial,"the same checkpoint refunded the spent rewind");
            Replayed=true;
        }
    }
    Check(Replayed && S.R.Hits==1 && S.R.X>=Next+80.f,"did not reach a fresh checkpoint");
    Check(S.R.Hearts==Initial+1,"a fresh gate no longer grants a rewind");
}
}

void AuditRewind()
{
    using namespace FoldRewindAudit;
    int Cases=0;
    std::string Errors;
    auto Test=[&](const std::string& Name,auto Scenario)
    {
        ++Cases;
        try {Scenario();}
        catch(const std::runtime_error& E) {Errors+="\n  "+Name+" / "+E.what();}
    };
    for(auto M:{Mode::Voyage,Mode::Tempest,Mode::Endless,Mode::Daily})
    {
        const char* Name=M==Mode::Voyage?"Voyage":M==Mode::Tempest?"Tempest":M==Mode::Endless?"Endless":"Daily";
        for(auto How:{Mistake::Walk,Mistake::Tap,Mistake::Glide,Mistake::MissGap})
        {
            const char* Input=How==Mistake::Walk?"walk":How==Mistake::Tap?"tap":How==Mistake::Glide?"glide":"ordinary gap";
            Test(std::string(Name)+" / "+Input,[=]{Fall(M,How);});
        }
    }
    Test("150 combo",PeakCombo);
    Test("endless / main",[]{GateCredit(false);});
    Test("endless / gold",[]{GateCredit(true);});
    if(!Errors.empty()) throw std::runtime_error("rewind audit failed"+Errors);
    std::printf("REWIND %d cases: turn and gap lessons, combo seal, checkpoint credit PASS\n",Cases);
}

#ifdef FOLD_AUDIT_STANDALONE
int main()
{
    try {AuditRewind();return 0;}
    catch(const std::runtime_error& E) {std::fprintf(stderr,"%s\n",E.what());return 1;}
}
#endif
