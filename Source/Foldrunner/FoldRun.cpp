#include "FoldRun.h"
namespace FoldSim
{
namespace
{
float Down(float F,float Dt) { return std::max(0.f,F-Dt); }
constexpr float ReverseDuration=.82f;

}
void Run::Start(Mode Type,unsigned Seed)
{
    *this=Run{};
    Map.Generate(Type,Seed);
    R.Speed=Map.Nominal(0);
    R.Hearts=Type==Mode::Voyage ? 3 : Type==Mode::Tempest ? 1 : (Type==Mode::Endless || Type==Mode::Dragon) ? 2 : 1;
    if(Type==Mode::Duet)R.Hearts=DuoHearts;
    Gentle=Type==Mode::Voyage;
    Events.reserve(18);
    History.reserve(65);
    SaveFrame();
}
void Run::Emit(Event What,int Value,Cue Why)
{
    Events.push_back({What,R.X,R.Y,R.Z,R.Side,Value,Why});
}
void Run::Charge(float Energy)
{
    if(Map.Type==Mode::Duet || Duel() || R.Flight>0 || R.Energy>=100.f) return;
    R.Energy=std::min(100.f,R.Energy+Energy);
    if(R.Energy>=100.f) Emit(Event::Full);
}
void Run::Award(int Value,bool Perfect,Cue Cause,bool TickCombo)
{
    if(TickCombo)
    {
        ++R.Combo;
        R.MaxCombo=std::max(R.MaxCombo,R.Combo);
    }
    if(Perfect)
    {
        ++R.Perfects; Value+=145;
        R.Style=1.f;
        Charge(4.f);
    }
    const int Gained=Value*R.Multiplier()*(R.Rare?2:1);
    R.Score+=Gained;
    if(Cause!=Cue::None) Emit(Perfect?Event::Perfect:Event::Beat,Gained,Cause);
}
int Run::Direction() const
{
    const Mark* T=Map.NextTurn(R.X,R.Side);
    if(!T || T->X-R.X>8500.f) return 0;
    return T->Dir;
}
bool Run::CanFold(int Dir) const
{
    if(!Dir || R.Fold>0 || R.Lock>0 || R.Done) return false;
    const Mark* T=Map.NextTurn(R.X,R.Side);
    if(!T || (!T->Choice && T->Dir!=Dir) || T->X-R.X>8050.f) return false;
    return Map.Available(Mod4(R.Side+Dir),R.X,R.Speed*TurnDuration);
}
bool Run::Rotate(int Dir)
{
    if(!CanFold(Dir)) return false;
    const Mark* T=Map.NextTurn(R.X,R.Side);
    const float D=T?(T->X-R.X)/R.Speed:1.f;
    const bool Rare=T && T->Choice && T->Dir!=Dir;
    R.Fold=TurnDuration;
    R.Lock=TurnDuration+.21f;
    R.Dir=Dir; R.Side=Mod4(R.Side+Dir);
    R.LastTurn=R.Time;
    R.Missed=0.f;
    if(R.Flight<=0) R.Lane=0;
    R.Slide=0;R.Diving=false;
    R.VZ=0; R.Ground=false;R.Glide=false; R.Coyote=0;
    ++R.Folds; R.Rare=Rare;
    R.Magnet=1.1f;
    Emit(Event::Fold,Dir);
    R.Petal=0;
    if(Rare){++R.GoldRoutes;Emit(Event::Switch);}
    if(R.Flight<=0.f)
    {
        Award(300,D<.48f,Cue::Turn);
        Charge(7.f);
    }
    return true;
}
void Run::SaveFrame()
{
    if(History.size()>=60) History.erase(History.begin(),History.begin()+12);
    History.push_back({R,TickNumber});
}
void Run::Restore()
{
    const int Hearts=R.Hearts, Hits=R.Hits, BestStreak=R.MaxCombo;
    const float RealTime=R.Clock;
    Snapshot Old=History.front();
    for(auto I=History.rbegin();I!=History.rend();++I)
    {
        if(R.Time-I->R.Time>1.28f && I->R.Ground && I->R.Fold<=0.f && I->R.Flight<=0.f)
        { Old=*I;break; }
    }
    // A spring may make the last grounded snapshot more than two seconds
    // old. Protection must reach the actual impact even with the boost gone.
    const float ReplayTime=(R.X-Old.R.X)/Map.Nominal(Old.R.X);
    R=Old.R;
    R.Hearts=Hearts; R.Hits=Hits; R.Clock=RealTime; R.MaxCombo=BestStreak;
    R.Combo=0;R.Guard=std::max(1.64f,ReplayTime+.29f);R.Blink=0;R.Magnet=0;
    R.Energy=std::max(0.f,R.Energy-18.f);
    R.Score=std::max(0,R.Score-230);
    R.Boost=R.Dash=R.Slide=R.Cool=0;R.Summon=false;R.Alighting=false;R.Petal=R.Bloom=0.f;
    // Which pickups had really been collected matters near the edge of a
    // magnet or a fold. Tick identities survive sorting the endless course.
    for(auto& I:Map.Items) if(I.TakenAt>Old.Tick) I.Taken=false;
    for(auto& M:Map.Marks) if(M.PassedAt>Old.Tick) M.Resolved=false;
    History.clear();SaveFrame();
}
void Run::Hit(Cue Cause)
{
    if(Rewind>0 || R.Done || R.Flight>0 || R.Guard>0 || R.Fold>0) return;
    ++R.Hits;Error=Cause;
    Emit(Event::Hit,0,Cause);
    if(R.Hearts<=0 && Map.Type!=Mode::Voyage)
    {
        R.Done=true; R.Won=false;Emit(Event::Out);return;
    }
    if(Map.Type!=Mode::Voyage) --R.Hearts;
    else R.Hearts=std::max(0,R.Hearts-1);
    ++Revivals;
    FromX=R.X; CrashY=R.Y; CrashZ=R.Z; CrashOrientation=R.Orientation();
    Rewind=ReverseDuration;
    Restore();
    ToX=R.X;
}
float Run::DisplayX() const
{
    return Rewind>0.f? ToX+(FromX-ToX)*Curve(Rewind/(ReverseDuration*.79f)) : R.X;
}
float Run::DisplayRoll() const
{
    if(Rewind<=0.f) return R.Orientation();
    const float D=std::remainder(CrashOrientation-R.Orientation(),4.f);
    return R.Orientation()+D*Curve(Rewind/(ReverseDuration*.79f));
}
float Run::Approach(float At) const
{
    // Predict time to the obstacle after a dash or a pad wears off. The live
    // speed alone makes the jump indicator light too early during deceleration.
    const float Distance=At-R.X;
    const float Initial=Distance/std::max(1.f,R.Speed);
    if(Initial<0.f || Initial>3.2f || R.Flight>0.f)return Initial;
    const float Cruise=Map.Nominal((R.X+At)*.5f)+std::min(200.f,2.f*R.Combo);
    if(R.Dash<=0.f && R.Boost<=0.f && std::abs(R.Speed-Cruise)<75.f)return Initial;
    float Speed=R.Speed, Covered=0.f, Time=0.f;
    // Four 120 Hz steps grouped into one analytical exponential ease.
    for(int I=0;I<85;++I)
    {
        bool Dash=R.Dash>Time+.0125f;
        float Want=Cruise+(Dash?1430.f:0.f)+(R.Boost>Time+.0125f?470.f:0.f);
        const float Drift=Speed-Want;
        float Advance=Want/30.f+Drift*(Dash?.01999f:.02875f);
        if(Covered+Advance>=Distance)return Time+(Distance-Covered)/(Advance*30.f);
        Covered+=Advance;
        Time+=1.f/30.f;
        Speed=Want+Drift*(Dash?.42697f:.78630f);
    }
    return Time+(Distance-Covered)/Cruise;
}
bool Run::Protected(const Mark& A,float Eta) const
{
    // Only withhold instructions when the event is clearly inside the shield.
    // Turns remain choices: a protected courier can still seek the gold path.
    return R.Guard>0.f && Eta+.026f<R.Guard && A.Kind!=Cue::Turn && A.Kind!=Cue::Pearl && A.Kind!=Cue::Finish;
}
float Run::GuideScale() const
{
    if(!Gentle || Rewind>0.f || R.Flight>0.f || R.Guard>0.f || R.Fold>0.f) return 1.f;
    const Mark* A=Map.Next(R.X,R.Side);
    if(!A) return 1.f;
    float T=Approach(A->X);
    if(A->Kind==Cue::Dodge && A->Lane==R.Lane) return 1.f;
    if(A->Kind==Cue::Turn && T<.82f && T>-.08f) return .54f;
    if((R.X<48300.f || R.Hits>2) && T<.74f && T>.035f && R.Ground && R.Slide<=0 && R.Dash<=0) return .56f;
    return 1.f;
}
float Run::PearlETA() const
{
    if(!Duel() || R.Done || Rewind>0.f)return Beyond;
    const Mark* M=Map.Next(R.X,R.Side);
    if(!M || M->Kind!=Cue::Pearl)return Beyond;
    return Approach(M->X);
}
void Run::DuelTick(Controls& In,float Dt)
{
    R.LockFlash=Down(R.LockFlash,Dt);
    R.Eclipse=Down(R.Eclipse,Dt);
    R.MirrorCool=Down(R.MirrorCool,Dt);
    R.Mirror=Down(R.Mirror,Dt);
    if(R.Riposte>0.f)
    {
        R.Riposte=Down(R.Riposte,Dt);
        if(R.Riposte<=0.f)
        {
            R.LockFlash=.48f;
            Emit(Event::LockBreak,R.Returned);
            if(!Duel())
            {
                R.Energy=100.f;
                Emit(Event::Unbound);
            }
        }
    }
    if(!Duel())
    {
        if(R.Riposte<=0.f) R.Released+=Dt;
        else if(In.Fly){ R.Summon=true;In.Fly=false; }
        return;
    }
    const Mark* M=Map.Next(R.X,R.Side);
    const bool Shot=M && M->Kind==Cue::Pearl;
    const float Eta=Shot?Approach(M->X):Beyond;
    if(Shot && Eta<=1.58f && R.WarningX!=M->X)
    {
        R.WarningX=M->X;
        Emit(Event::Flame,R.Touched+1);
    }
    if(!In.Fly) return;
    In.Fly=false;
    if(R.Mirror>0.f || R.MirrorCool>0.f)return;
    // A small edge allowance covers a press just before the next lit frame.
    if(Shot && Eta<=MirrorWindow+.04f && Eta>=-.02f)
    {
        R.Mirror=.94f;
        R.Pure=Eta<=.217f;
        Emit(Event::Mirror,R.Pure?1:0);
    }
    else
    {
        R.MirrorCool=.47f;
        Emit(Event::Fizzle);
    }
}
void Run::Deflect()
{
    if(!Duel())return;
    ++R.Touched;R.LastVolley=R.Time;
    if(R.Mirror<=0.f)
    {
        R.Combo=0;R.Eclipse=.45f;R.MirrorCool=0.f;
        Emit(Event::Scorch,DragonShots-R.Touched,Cue::Pearl);
        return;
    }
    R.Mirror=0.f; R.Riposte=PhoenixTime;
    R.RiposteY=R.Y; R.RiposteZ=R.Z;
    ++R.Returned;
    if(R.Pure && (++R.Precise)%3==0 && R.Precise>CreditedMirrors)
    {
        CreditedMirrors=R.Precise;
        R.Hearts=std::min(3,R.Hearts+1);
    }
    if(R.Returned==DragonSeals)
    {
        // The free dragon never fires again. Tag the remaining shots with
        // this tick so that a rewind across the last parry can revive them.
        for(auto& M:Map.Marks) if(M.Kind==Cue::Pearl && M.X>R.X && !M.Resolved)
        {
            M.Resolved=true; M.PassedAt=TickNumber;
        }
    }
    Award(515,R.Pure);
    R.Magnet=.9f;
    Emit(Event::Phoenix,R.Pure?1:0,Cue::Pearl);
}
void Run::DragonFinish()
{
    if(Duel())
    {
        R.Done=true; R.Won=false;
        Error=Cue::Pearl;
        Emit(Event::Out);return;
    }
    R.Score+=12000+R.Precise*840+(DragonShots-R.Touched)*720;
}
void Run::Resolve(Mark& A)
{
    A.Resolved=true;A.PassedAt=TickNumber;
    bool Safe=false,Perfect=false;
    const float Since=R.Time-R.LastAct;
    switch(A.Kind)
    {
        case Cue::Pearl: Deflect();return;
        case Cue::Jump:
            Safe=R.Z>=87.f; Perfect=R.LastCue==Cue::Jump && std::abs(Since-.435f)<.098f;break;
        case Cue::Duck:
            Safe=R.Slide>0.f || R.Z>=321.f;
            Perfect=R.Slide>0.f && R.LastCue==Cue::Duck && Since<.21f;break;
        case Cue::Dash:
            Safe=R.Dash>0.f || R.Z>=357.f;Perfect=R.Dash>0.f && Since<.135f;
            if(Safe || R.Flight>0 || R.Guard>0) Emit(Event::Break);
            break;
        case Cue::Dodge:
            Safe=std::abs(R.Y-A.Lane*LaneWidth)<249.f;
            Perfect=R.Time-R.LastShift<.26f && Safe;
            if(Safe && std::abs(R.Y-A.Lane*LaneWidth)>132.f) Emit(Event::Near);
            break;
        case Cue::Gap:
            if(R.Guard>0.f)R.Guard=std::max(R.Guard,A.Width*.5f/Map.Nominal(R.X)+.045f);
            Safe=R.Z>0.f || R.Flight>0.f || R.Guard>0 || R.Bloom>.36f;
            Perfect=R.LastCue==Cue::Jump && std::abs(Since-.43f)<.105f;
            if(!Safe) { A.Resolved=false;return; }
            break;
        case Cue::Boost:
            if(R.Z<135.f)
            {
                R.Boost=1.48f; R.Magnet=1.1f;
                Emit(Event::Boost); Charge(4.f);Award(100);
            }
            return;
        case Cue::Spring:
            if(R.Z<155.f && R.Flight<=0.f)
            {
                R.Ground=false;R.VZ=1750.f;R.Slide=0;R.LastAct=R.Time;
                R.Diving=false;R.AirClock=0;R.GlideTime=0;
                R.LastCue=Cue::Spring; R.Magnet=.98f;
                Emit(Event::Spring); Award(125);Charge(3.f);
            }
            return;
        case Cue::Checkpoint:
            if(R.LastGate<int(A.X))
            {
                R.LastGate=int(A.X);
                if(Map.Type==Mode::Endless && int(A.X)>CreditedGate)
                {
                    // Replaying a gate restores its points, never a second life.
                    CreditedGate=int(A.X);
                    R.Hearts=std::min(3,R.Hearts+1);
                }
                Emit(Event::Checkpoint,R.Folds); Award(180);
            }
            return;
        case Cue::Turn:
            A.Resolved=false;return;
        case Cue::Finish:
            return;
        default: return;
    }
    if(R.Flight>0 || R.Guard>0 || R.Fold>0)
    {
        if(R.Flight>0) Award(55,false,Cue::None,false);
        return;
    }
    if(!Safe) {Hit(A.Kind);return;}
    Charge(3.5f);
    Award(135,Perfect,A.Kind);
}
void Run::Tick(Controls In,float Dt)
{
    Events.clear();
    if(R.Done) return;
    if(Map.Type==Mode::Duet){TickDuet(In);return;}
    R.Clock+=Dt;
    if(Rewind>0.f)
    {
        Rewind=Down(Rewind,Dt);
        if(Rewind<=0.f) Emit(Event::Save);
        return;
    }
    ++TickNumber;
    Map.Ensure(R.X);
    R.Time+=Dt;
    R.Fold=Down(R.Fold,Dt); R.Lock=Down(R.Lock,Dt);
    R.Petal=Down(R.Petal,Dt); R.Bloom=Down(R.Bloom,Dt);
    R.Dash=Down(R.Dash,Dt); R.Cool=Down(R.Cool,Dt);
    R.Slide=Down(R.Slide,Dt); R.Boost=Down(R.Boost,Dt);
    R.Guard=Down(R.Guard,Dt); R.Land=Down(R.Land,Dt*4.8f);
    R.Blink=Down(R.Blink,Dt); R.Magnet=Down(R.Magnet,Dt);
    R.Style=Down(R.Style,Dt*1.65f);R.Soft=Down(R.Soft,Dt);
    R.Buffer=In.Jump?.205f:Down(R.Buffer,Dt);
    if(Map.Type==Mode::Dragon)DuelTick(In,Dt);
    if(In.Fly && R.Energy>=100 && R.Flight<=0)R.Summon=true;
    if(R.Summon && R.Energy>=100 && R.Flight<=0 && R.Fold<=0)
    {
        R.Summon=R.Alighting=false;R.Petal=0.f;
        R.Flight=ChargeDuration; R.Energy=0.f; R.Slide=0;R.Dash=0;R.VZ=0;
        R.Ground=false;R.Glide=false;R.Diving=false;R.Buffer=0;
        ++R.Flights;
        R.SkyWins=R.GateIndex=0;
        const float Pace=Map.Nominal(R.X)+std::min(200.f,float(R.Combo)*2.f)+1150.f;
        int Target=R.Lane;
        int SideSign=((R.Flights+R.Side)&1)?1:-1;
        for(int N=0;N<3;++N)
        {
            if(Target==0){Target=SideSign;SideSign=-SideSign;}
            else Target=0;
            R.GateLane[N]=Target;
            R.GateX[N]=R.X+Pace*(1.16f+N*1.095f);
        }
        Emit(Event::Flight);
    }
    if(R.Flight>0)
    {
        R.Flight=Down(R.Flight,Dt);
        if(R.Flight<=0)
        {
            R.Guard=std::max(R.Guard,1.16f);R.Magnet=.62f;R.Alighting=true;
            R.VZ=-190.f;R.Buffer=0;Emit(Event::Return);
        }
    }
    if(R.Alighting)
    {
        R.Guard=std::max(R.Guard,.53f);
        if(R.Ground)R.Alighting=false;
    }
    if(In.Steer)
    {
        int Choice=std::clamp(R.Lane+In.Steer,-1,1);
        if(Choice!=R.Lane)
        {
            R.Lane=Choice;R.LastShift=R.Time;Emit(Event::Lane,In.Steer);
        }
    }
    int Request=In.AutoTurn?Direction():In.Turn;
    if(R.Flight>0 || R.Guard>0)
    {
        const Mark* T=Map.NextTurn(R.X,R.Side);
        if(T && T->X-R.X<R.Speed*.32f && !Request)Request=T->Dir;
    }
    if(Request && !Rotate(Request) && R.Lock<=0.f && (In.Turn || In.AutoTurn))
        Emit(Event::FailTurn,Direction());
    if(R.Flight<=0 && R.Fold<=0)
    {
        // Gold rings can be folded down into temporary paper lotus steps.
        // Start the bridge immediately, before the dive moves below the water.
        const bool BloomNow=In.Duck && R.Petal>.0f;
        if(BloomNow)
        {
            R.Bloom=1.f;R.Petal=0.f;R.BloomX=R.X;R.BloomY=R.Y;R.BloomSide=R.Side;
            ++R.Blooms;R.Cool=0;R.Dash=0;
            R.Boost=std::max(R.Boost,.84f);R.Magnet=1.04f;
            Charge(10.f); Award(440,true,Cue::Flower);Emit(Event::Blossom);
        }
        if(!BloomNow && In.Dash && R.Cool<=0.f)
        {
            R.Dash=DashDuration; R.Cool=.84f; R.Slide=0; R.Diving=false;
            R.LastAct=R.Time; R.LastCue=Cue::Dash;R.Magnet=.62f;
            Emit(Event::Dash);
        }
        if((In.Duck || (In.Low && R.Ground && R.Slide<=.08f)) && R.Dash<=0)
        {
            if(!R.Ground && !R.Diving)
            {
                R.VZ=-2330.f;R.Diving=true; R.Glide=false;Emit(Event::Slam);
            }
            if(R.Slide<=0 && R.Ground)Emit(Event::Duck);
            if(In.Duck) {R.LastAct=R.Time;R.LastCue=Cue::Duck;}
            R.Slide=In.Duck?.75f:.135f;
            R.Buffer=0;
        }
        if(R.Buffer>0 && (R.Ground || R.Coyote>0) && !R.Diving)
        {
            R.Ground=false; R.VZ=1165.f; R.Coyote=0;
            R.Slide=0;R.AirClock=R.GlideTime=0;
            R.LastAct=R.Time; R.LastCue=Cue::Jump;R.Buffer=0;
            Emit(Event::Jump);
        }
    }
    const float PrevX=R.X;
    const float Target=Map.Nominal(R.X)+std::min(200.f,float(R.Combo)*2.f)
        + (R.Dash>0.f ? 1430.f : 0.f)+(R.Boost>0.f?470.f:0.f)+(R.Flight>0.f?1150.f:0.f);
    R.Speed+=(Target-R.Speed)*Unit(Dt*(R.Dash>0?23.f:7.f));
    R.X+=R.Speed*Dt;
    const float ErrorY=R.Lane*LaneWidth-R.Y;
    R.VelY+=(ErrorY*605.f-R.VelY*44.f)*Dt;
    R.Y+=R.VelY*Dt;
    R.Lean+=(std::clamp(R.VelY/3500.f,-1.f,1.f)-R.Lean)*Unit(Dt*15);
    R.Tuck+=((R.Slide>0?1.f:0.f)-R.Tuck)*Unit(Dt*30.f);
    R.Glide=false;
    if(R.Flight>0)
    {
        float T=ChargeDuration-R.Flight;
        R.Z+=(516.f+24.f*std::sin(T*5.f)-R.Z)*Unit(Dt*8.f);
        R.Ground=false;R.VZ=0;
    }
    else if(R.Fold>0)
    {
        R.Z=R.Z*std::max(0.f,1.f-9.f*Dt);
        R.Ground=false; R.VZ=0;
    }
    else
    {
        const bool Bridge=Map.Has(R.Side,R.X) || R.Guard>0 || R.Bloom>.36f;
        if(R.Ground && !Bridge) {R.Ground=false;R.Coyote=.16f;R.VZ=0;}
        if(!R.Ground)
        {
            R.Coyote=Down(R.Coyote,Dt);R.AirClock+=Dt;
            if(In.Holding && R.Buffer<=0.f && R.VZ<=0 && R.Z>10.f && !R.Diving && R.GlideTime<.77f)
            {
                R.Glide=true;R.GlideTime+=Dt;
                R.VZ=std::max(R.VZ-580.f*Dt,-295.f);
            }
            else if(R.Dash<=0.f || R.VZ>0.f) R.VZ-=2540.f*Dt;
            else R.VZ=std::max(R.VZ,-70.f);
            R.Z+=R.VZ*Dt;
            if(R.Z<=0 && Bridge && R.VZ<=0)
            {
                if(R.VZ<-400 || R.Diving)
                {
                    R.Land=1;Emit(Event::Land,R.Diving?1:0);
                }
                if(R.Diving) R.Slide=.62f;
                R.Ground=true; R.VZ=0; R.Z=0; R.Coyote=0; R.Glide=false; R.Diving=false;
            }
            if(R.Z<-103.f && !Bridge)
            {
                Hit(Map.FallCause(R.Side,R.X));
                if(Rewind>0.f || R.Done)return;
            }
        }
    }
    R.AirTime+=((!R.Ground?1.f:0.f)-R.AirTime)*Unit(Dt*18.f);
    R.Pose+=(((R.Glide || R.Flight>0.f)?1.f:0.f)-R.Pose)*Unit(Dt*12.f);
    auto It=std::lower_bound(Map.Marks.begin(),Map.Marks.end(),PrevX-120.f,[](const Mark& M,float At){return M.X<At;});
    for(;It!=Map.Marks.end() && It->X<=R.X+12.f;++It)
    {
        if(It->Resolved || It->Side!=R.Side || It->X<PrevX-85.f) continue;
        Resolve(*It);
        if(Rewind>0.f || R.Done) return;
    }
    auto Drop=std::lower_bound(Map.Items.begin(),Map.Items.end(),PrevX-135.f,[](const Item& I,float At){return I.X<At;});
    for(;Drop!=Map.Items.end() && Drop->X<=R.X+65.f;++Drop)
    {
        if(Drop->Taken || Drop->Side!=R.Side)continue;
        const bool Halo=Drop->Kind==EFoldProp::Ring;
        const float Reach=R.Flight>0?1350.f:R.Magnet>0?595.f:Halo?215.f:176.f;
        if(std::abs(Drop->Y-R.Y)>Reach || std::abs(Drop->Z-(R.Z+92.f))>Reach)continue;
        Drop->Taken=true;Drop->TakenAt=TickNumber;
        if(Halo)
        {
            if(R.Flight<=0.f && R.Fold<=0.f && !R.Ground && R.Z>75.f)R.Petal=.72f;
            ++R.Halos;Charge(9.f);Award(210);Emit(Event::Halo);
        }
        else {++R.Birds;Charge(1.8f);Award(22);Emit(Event::Bird,R.Birds%5);}
        Events.back().Y=Drop->Y;Events.back().Z=Drop->Z;
    }
    if(R.Flight>0.f && R.GateIndex<3 && R.GateX[R.GateIndex]<=R.X)
    {
        if(std::abs(R.Y-LaneWidth*R.GateLane[R.GateIndex])<211.f)
        {
            ++R.SkyWins;++R.CloudRings;
            Award(R.SkyWins==3?525:250);
            if(R.SkyWins==3) {R.Energy=20.f;++R.Triads;}
            Emit(Event::Sky,R.SkyWins);
        }
        ++R.GateIndex;
    }
    R.StageNo=Map.StageAt(R.X);
    if(R.X>=Map.FinishX)
    {
        if(Map.Type==Mode::Dragon){DragonFinish();if(R.Done)return;}
        R.Done=true;R.Won=true;
        R.Score+=std::max(0,4000-R.Hits*400)+R.Hearts*750;
        Emit(Event::Finish,R.Total());
    }
    if(TickNumber%6==0)SaveFrame();
}

Controls Run::Pilot(bool Risky,bool Ride) const
{
    Controls I;
    if(R.Done || Rewind>0.f) return I;
    if(Map.Type==Mode::Duet)return PilotDuet();
    const Mark* A=Map.Next(R.X,R.Side);
    if(R.Flight>0.f && A && A->Kind==Cue::Turn && A->X-R.X<R.Speed*.65f)
        I.Turn=(Risky && A->Choice)?-A->Dir:A->Dir;
    if(R.Flight>0.f && R.GateIndex<3 && R.Lane!=R.GateLane[R.GateIndex] && R.Time-R.LastShift>.16f)
        I.Steer=R.Lane<R.GateLane[R.GateIndex]?1:-1;
    if(R.Fold>0.f || R.Flight>0.f) return I;
    if(Ride && R.Energy>=100.f && R.X>39000.f && R.Ground && (Map.FinishX-R.X)>12800.f) I.Fly=true;
    if(Risky && R.Petal>0.f && R.Petal<.57f && !R.Diving && R.Z>15.f)
    {
        I.Duck=true;return I;
    }
    if(!A) return I;
    const float Eta=Approach(A->X);
    if(Protected(*A,Eta))return I;
    if(A->Kind==Cue::Pearl && Duel() && R.Mirror<=0.f && Eta<.157f)I.Fly=true;
    if(A->Kind==Cue::Turn)
    {
        if(Eta<.45f && Eta>-.16f) I.Turn=(Risky && A->Choice)?-A->Dir:A->Dir;
        return I;
    }
    if(Eta<1.15f && R.Lane!=A->Lane && R.Time-R.LastShift>.137f) I.Steer=R.Lane<A->Lane?1:-1;
    if((A->Kind==Cue::Gap || A->Kind==Cue::Jump) && Eta<.43f && R.Ground) I.Jump=true;
    if(A->Kind==Cue::Duck && Eta<.19f && R.Slide<=0.f) I.Duck=true;
    if(A->Kind==Cue::Dash && Eta<.126f && R.Cool<=0.f) I.Dash=true;
    return I;
}
}