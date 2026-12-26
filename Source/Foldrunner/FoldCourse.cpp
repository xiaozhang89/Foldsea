#include "FoldRun.h"

namespace FoldSim
{
namespace
{
struct Dice
{
    unsigned A;
    unsigned Roll(){ A=A*1664525u+1013904223u;return A^(A>>16); }
    int Int(int N){return int(Roll()%unsigned(N));}
};
using C = Cue;
struct Rhythm
{
    C Act[6]; int N;
};
// The first voyage deliberately introduces one new verb before asking for a
// combination. Later passages overlap, creating two simultaneous readings.
constexpr Rhythm Story[] =
{
    {{C::Jump,C::Duck,C::Dash},3},
    {{C::Dodge,C::Dodge,C::Jump,C::Gap},4},
    {{C::Spring,C::Dodge,C::Duck,C::Dash},4},
    {{C::Gap,C::Dash,C::Jump,C::Dodge,C::Boost},5},
    {{C::Dodge,C::Jump,C::Duck,C::Gap},4},
    {{C::Boost,C::Duck,C::Dash,C::Jump,C::Dodge},5},
    {{C::Spring,C::Dodge,C::Gap,C::Dash},4},
    {{C::Dodge,C::Dodge,C::Dash,C::Duck,C::Gap},5},
    {{C::Boost,C::Jump,C::Dodge,C::Duck,C::Dash},5},
    {{C::Jump,C::Dash,C::Duck,C::Gap},4},
    {{C::Dodge,C::Boost,C::Dash,C::Spring,C::Jump},5},
    {{C::Boost,C::Jump,C::Duck,C::Dash,C::Gap,C::Spring},6}
};
// Each stanza alternates ordinary platforming with one or two live catches.
// The left and right routes share the twelve shots, but not all obstacles.
constexpr Rhythm DragonVerse[] =
{
    {{C::Pearl,C::Jump,C::Duck},3},
    {{C::Dodge,C::Dash,C::Pearl,C::Gap},4},
    {{C::Jump,C::Pearl,C::Dodge,C::Duck},4},
    {{C::Pearl,C::Dodge,C::Jump,C::Pearl},4},
    {{C::Gap,C::Dash,C::Pearl,C::Duck},4},
    {{C::Dodge,C::Pearl,C::Pearl,C::Jump},4},
    {{C::Pearl,C::Dash,C::Duck,C::Pearl,C::Gap},5},
    {{C::Boost,C::Jump,C::Pearl,C::Dodge,C::Pearl,C::Spring},6}
};
constexpr int DragonSpin[]={0,-1,1,1,1,-1,-1,1,1};
constexpr int DragonCount=int(sizeof(DragonVerse)/sizeof(DragonVerse[0]));
constexpr int Spin[] = {0,1,-1,-1,1,1,1,-1,-1,1,-1,1,1};
constexpr int StagesInStory = int(sizeof(Story)/sizeof(Story[0]));
constexpr C Pool[] = { C::Jump,C::Duck,C::Dash,C::Dodge,C::Dodge,C::Jump,C::Gap,C::Spring,C::Boost };
}

void Course::Generate(Mode M,unsigned Key)
{
    *this=Course{};
    Type=M;
    if(M==Mode::Duet){MakeDuet();return;}
    Seed=M==Mode::Voyage ? 17049u : M==Mode::Tempest ? 735891u : M==Mode::Dragon ? 401831u : Key;
    const int Count=M==Mode::Voyage ? StagesInStory : M==Mode::Tempest ? 16 : M==Mode::Daily ? 10 : M==Mode::Dragon ? DragonCount : 0;
    StageCount=Count;
    for (int I=0;I<(Count?Count:5);++I) BuildStage();
    Sort();
}
void Course::Sort()
{
    auto Less=[](const auto& A,const auto& B){return A.X<B.X;};
    std::stable_sort(Roads.begin(),Roads.end(),Less);
    std::stable_sort(Items.begin(),Items.end(),Less);
    std::stable_sort(Marks.begin(),Marks.end(),Less);
}
void Course::Ensure(float At)
{
    if (Type!=Mode::Endless || Stages.back().End>At+44000.f) return;
    for (int I=0;I<3;++I) BuildStage();
    auto Trim=[At](auto& V)
    {
        V.erase(V.begin(),std::lower_bound(V.begin(),V.end(),At-32000.f,
           [](const auto& A,float X){return A.X<X;}));
    };
    Trim(Items); Trim(Marks); Trim(Roads);
    Sort();
}
float Course::Nominal(float X) const
{
    return Type==Mode::Duet ? DuoSpeed : Type==Mode::Voyage ? 1850.f + 780.f*Unit(X/242000.f)
         : Type==Mode::Dragon ? 2030.f + 740.f*Unit(X/186000.f)
         : Type==Mode::Tempest ? 2620.f + 660.f*Unit(X/380000.f)
         : Type==Mode::Daily ? 2220.f+680.f*Unit(X/210000.f) : 2050.f+1480.f*Unit(X/470000.f);
}
float Course::Palette(float X) const
{
    float T = (Type==Mode::Endless) ? std::fmod(std::max(0.f,X)/265000.f,2.f) : Unit(X/FinishX);
    if(T>1.f) T=2.f-T;
    if(Type==Mode::Duet) return .51f+.65f*Curve(T*2.f)+.71f*Curve((T-.58f)/.39f);
    if(Type==Mode::Dragon)
    {
        // The dragon rises from a midnight sea and breaks into the sunrise.
        return 2.f-Curve((T-.13f)/.29f)-Curve((T-.62f)/.29f);
    }
    if(Type==Mode::Tempest) T=1.f-T;
    if(Type==Mode::Daily && (Seed&1u)) T=1.f-T;
    return Curve((T-.18f)/.2f)+Curve((T-.56f)/.2f);
}
int Course::StageAt(float X) const
{
    auto I=std::lower_bound(Stages.begin(),Stages.end(),X,[](const Stage& S,float At){return S.End<At;});
    return I==Stages.end() ? Stages.back().Index : I->Index;
}
int Course::RouteAt(float X,int Prefer) const
{
    const Stage& A=Stages[StageAt(X)];
    if (A.Twin && Mod4(A.Side+2)==Prefer) return Prefer;
    return A.Side;
}
bool Course::Has(int Side,float X) const
{
    auto I=std::lower_bound(Roads.begin(),Roads.end(),X-3800.f,[](const Piece& A,float At){return A.X<At;});
    for (;I!=Roads.end() && I->X<=X+.01f;++I)
        if (I->Side==Side && I->End>=X-.01f) return true;
    return false;
}
Cue Course::FallCause(int Side,float X) const
{
    // A long glide can carry the runner well beyond the missed corner.
    // Classify the lip they left, not the point where they hit the water.
    float Edge=-Beyond;
    for(const Piece& P:Roads)
    {
        if(P.X>X)break;
        if(P.Side==Side && P.EndGap && P.End<=X)Edge=std::max(Edge,P.End);
    }
    for(const Mark& M:Marks)
    {
        if(M.X>Edge+5.f)break;
        if(M.Side==Side && M.Kind==Cue::Turn && std::abs(M.X-Edge)<5.f)return Cue::Turn;
    }
    return Cue::Gap;
}
bool Course::Available(int Side,float X,float Forecast) const
{
    // A fold may land slightly before a leading edge or skim a short cut.
    return Has(Side,X+Forecast) || Has(Side,X+Forecast+280.f);
}
const Mark* Course::Next(float X,int Side,bool Action) const
{
    auto I=std::lower_bound(Marks.begin(),Marks.end(),X-60.f,[](const Mark& A,float At){return A.X<At;});
    for (;I!=Marks.end() && I->X<X+24500.f;++I)
    {
        if (I->Side!=Side || I->Resolved) continue;
        if (Action && (I->Kind==C::Checkpoint || I->Kind==C::Boost || I->Kind==C::Spring)) continue;
        return &*I;
    }
    return nullptr;
}
const Mark* Course::NextTurn(float X,int Side) const
{
    for(const Mark& A:Marks)
        if(A.Side==Side && A.Kind==C::Turn && A.X>=X-480.f && !A.Resolved) return &A;
    return nullptr;
}
void Course::Road(float A,float B,int Side,bool Rare)
{
    if(B-A<=1.f) return;
    int N=std::max(1,int((B-A)/2175.f+.5f));
    const float Dx=(B-A)/N;
    for(int I=0;I<N;++I)
    {
        float X=A+I*Dx;
        Roads.push_back({X,(I==N-1?B:A+(I+1)*Dx),Side,int(std::abs(X)*.13f)+Side*719,
                          I==0,I==N-1,Rare});
    }
}
void Course::BuildStage()
{
    const int Index=int(Stages.size());
    const bool Voyage=Type==Mode::Voyage, Last=StageCount>0 && Index+1==StageCount;
    const bool Hard=Type==Mode::Tempest, Dragon=Type==Mode::Dragon;
    const float From=Index==0?0.f:Stages.back().End;
    const auto Rotation=[&](int N)
    {
        if(Dragon)return DragonSpin[N];
        if(Voyage) return Spin[N];
        unsigned H=(Seed+unsigned(N)*31337u)*2654435761u;
        return (H&(1u<<19)) ? 1 : -1;
    };
    const auto Branch=[&](int N)
    {
        if(!N) return false;
        if(Dragon) return N==2 || N==4 || N==6;
        if(Voyage) return N==3 || N==6 || N==8 || N==10;
        return N%3==1 || (Hard && N%4==0);
    };
    Dice Random{Seed^(unsigned(Index+7)*3549313u)};
    const int BaseSide=Index==0 ? 0 : Mod4(Stages.back().Side+Rotation(Index));
    const bool Twin=Branch(Index);
    const float Speed=Nominal(From);
    const float Overlap=Speed*(Voyage && Index<4 ? 2.25f : Hard?1.38f:1.76f);
    const int Count=Dragon?DragonVerse[Index].N:Voyage?Story[Index].N:4+Random.Int(Hard?3:2);
    const float Spacing=Voyage ? (Index==0 ? 5200.f : std::max(3300.f,4250.f-Index*98.f)) :
        (Hard ? 3510.f : Type==Mode::Daily ? 3700.f : 3775.f);
    const float Initial=(Index==0? (Voyage ? 6650.f : 5600.f) : Speed*(Hard?1.15f:1.5f));
    float Positions[6]{};
    for(int I=0;I<Count;++I)
    {
        if(!Dragon){Positions[I]=From+Initial+I*Spacing;continue;}
        const bool Shot=DragonVerse[Index].Act[I]==C::Pearl;
        if(!I) Positions[I]=From+Speed*(Index==0?4.25f:Shot?2.30f:1.52f);
        else
        {
            const bool AfterShot=DragonVerse[Index].Act[I-1]==C::Pearl;
            Positions[I]=Positions[I-1]+Speed*(Shot?(AfterShot?2.31f:2.06f):AfterShot?1.76f:1.51f);
        }
    }
    const float End=Dragon?Positions[Count-1]+(Last?9400.f:Overlap+Speed*1.17f):
        From+Initial+Spacing*(Count-1)+(Last ? 6200.f : Overlap+Speed*.98f);
    const float Post=Index==0?-5000.f:From-Overlap;
    Stages.push_back({Index,BaseSide,From,End,Twin});
    if(Last) FinishX=End;
    for(int Route=0; Route<(Twin?2:1); ++Route)
    {
        const int Side=Mod4(BaseSide+Route*2);
        const bool Rare=Route!=0;
        auto Row=[&](float X,C Kind,int Lane=0,int Dir=0,bool Choice=false,float W=0.f)
        {
            Marks.push_back({X,Kind,Side,Lane,Dir,Choice,Rare,W,false});
        };
        auto Drop=[&](float X,int Lane,float Z,bool Halo=false)
        {
            Items.push_back({X,Lane*LaneWidth,Z,Side,Halo?EFoldProp::Ring:EFoldProp::Shard,false,Rare});
        };
        float Pen=Post;
        int Trail=0;
        if(Index==0)
        {
            for(int J=0;J<8;++J) Drop(840.f+J*545.f,0,103.f);
        }
        else
        {
            if(Index%3==0 || Index==1) Row(From+570.f,C::Checkpoint);
            for(int J=0;J<5;++J) Drop(From-1580.f+J*555.f,0,115.f);
        }
        C Prev=C::None;
        for(int Beat=0;Beat<Count;++Beat)
        {
            const float A=Positions[Beat];
            C Kind;
            if(Dragon)
            {
                Kind=DragonVerse[Index].Act[Beat];
                if(Rare && (Kind==C::Jump || Kind==C::Duck))
                    Kind=Kind==C::Jump ? C::Duck : C::Jump;
            }
            else if(Voyage && !Rare) Kind=Story[Index].Act[Beat];
            else
            {
                Kind=Pool[Random.Int(9)];
                if(Kind==Prev) Kind=Kind==C::Dodge?C::Jump:C::Dodge;
                if(Prev==C::Spring && Kind!=C::Dodge) Kind=C::Dodge;
                if(Prev==C::Boost && Kind==C::Gap) Kind=C::Dash;
                if(Rare && Beat==0) Kind=C::Dash;
            }
            int Lane=Trail;
            if(Kind==C::Dodge)
            {
                Lane=(Trail==0 ? (Random.Int(2)?-1:1) : (Hard || Rare) && Random.Int(3)==0 ? -Trail : 0);
                if(Voyage && Index==1 && Beat==0) Lane=-1;
                if(Voyage && Index==1 && Beat==1) Lane=0;
            }
            float Hole=Kind==C::Gap? std::clamp(Speed*(Hard?.54f:.46f),930.f,1680.f):0.f;
            Row(A,Kind,Lane,0,false,Hole);
            if(Kind==C::Gap)
            {
                Road(Pen,A-Hole*.5f,Side,Rare);
                Pen=A+Hole*.5f;
            }
            const bool Ring=(Rare && (Beat%2==0)) || Kind==C::Spring || (Kind==C::Gap && Beat%2==1) ||
                            (Index==0 && Beat==0);
            if(Kind==C::Pearl)
            {
                for(int J=1;J<=4;++J) Drop(A+Speed*(.15f*J),Lane,102.f);
            }
            else if(Kind==C::Jump || Kind==C::Gap)
            {
                // On a gap the ring sits over the leading lip, leaving time to
                // stamp down a paper bridge while still above the water.
                for(int J=-2;J<=2;++J)
                    Drop(A+J*Speed*.19f,Lane,340.f-J*J*43.f,Ring && J==(Kind==C::Gap?-1:0));
            }
            else if (Kind==C::Spring)
            {
                for(int J=1;J<=5;++J) Drop(A+Speed*J*.155f,Lane,90.f+1740.f*(J*.155f)-1240.f*(J*.155f)*(J*.155f),J==4);
            }
            else
            {
                for(int J=-2;J<=2;++J)
                {
                    if((Kind==C::Dash && J<=0) || (Kind==C::Boost && J==-2)) continue;
                    Drop(A+J*465.f,Lane,(Kind==C::Duck?58.f:107.f),Ring && J==0);
                }
            }
            Prev=Kind; Trail=Lane;
        }
        if(!Last)
        {
            const int Turn=Rotation(Index+1)*(Rare?-1:1);
            Row(End,C::Turn,0,Turn,Branch(Index+1));
            // Sparse pickup line along the edge of the fold; the last one is
            // deliberately late so that a perfect transfer carries a reward.
            for(int J=0;J<4;++J) Drop(End-Overlap+320.f+J*485.f,Trail,107.f);
        }
        else Row(End,C::Finish);
        Road(Pen,End+(Last?8400.f:0.f),Side,Rare);
    }
}
}