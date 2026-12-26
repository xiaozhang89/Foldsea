#include "FoldPlay.h"
#include "FoldGame.h"
#include "FoldHero.h"
#include "FoldRoad.h"
#include "FoldRay.h"
#include "FoldVista.h"
#include "FoldIsles.h"
#include "FoldEncounter.h"
#include "FoldCranes.h"
#include "FoldThread.h"
#include "Engine/World.h"

namespace FoldArt
{
using namespace Fold;
using V=FVector;
using C=FColor;
using P=EFoldProp;
using H=FoldSim::Cue;
constexpr float Radius=1220.f;
constexpr float Chase=762.f;
float Sine(float A){return FMath::Sin(A);}
float Cosine(float A){return FMath::Cos(A);}
float Wave(float A){return .5f+.5f*Sine(A);}
float Fade(float A){return FoldSim::Curve(A);}
C Wash(float Sky)
{
    return Sky<1? Mix(Ink(0xB9DBCB),Ink(0xE8BCC3),Sky) : Mix(Ink(0xE8BCC3),Ink(0x635F78),Sky-1);
}
void Gravity(FFoldMesh& M,float Side,float Rotate,float Front,float Lateral=0,float Height=0)
{
    float Sa,Ca;
    FMath::SinCos(&Sa,&Ca,.5f*PI*(Side-Rotate));
    M.X=V(1,0,0);
    M.Y=V(0,Ca,Sa);
    M.Z=V(0,-Sa,Ca);
    M.O=V(Front,Radius*Sa,Radius-Radius*Ca)+M.Y*Lateral+M.Z*Height;
}
void Circle(FFoldMesh& M,float R1,float R2,float Z,C Col,int N=48,float Phase=0.f,float Arc=2.f*PI,float Tilt=0.f)
{
    auto Pt=[&](float R,float T)
    {
        float S=R*Sine(T);
        return V(R*Cosine(T),S*Cosine(Tilt),Z+S*Sine(Tilt));
    };
    for(int I=0;I<N;++I)
    {
        float A=Phase+I*Arc/N,B=A+Arc/N;
        if(R1<=0.f) M.Tri(V(0,0,Z),Pt(R2,A),Pt(R2,B),Col);
        else M.Quad(Pt(R1,A),Pt(R2,A),Pt(R2,B),Pt(R1,B),Col);
    }
}
void Shadow(FFoldMesh& M,float Scale)
{
    const V O=M.O, X=M.X,Y=M.Y;
    M.X*=1.7f;M.Y*=.82f;
    Circle(M,0,61*Scale,1.96f,Ink(0x1D3540),24);
    Circle(M,0,46*Scale,2.08f,Ink(0x102633),20);
    Circle(M,0,30*Scale,2.16f,Ink(0x0C202F),18);
    M.X=X;M.Y=Y;M.O=O;
}
void Shrine(FFoldMesh& M,float T,bool Two)
{
    M.Identity();
    M.O=V(390,145,0);
    const C Gold=Ink(0xF3BD64),Jet=Ink(0x102738), Sea=Ink(0x1B414D),Cream=Ink(0xFFF1C9);
    Circle(M,0,282,-1,Sea,12,.15f);
    Circle(M,0,262,-.92f,Jet,12,.15f);
    Circle(M,0,194,-.84f,Ink(0x163343),12,.15f);
    Circle(M,0,119,-.72f,Ink(0x204A55),12,.15f);
    Circle(M,263,266,-.60f,Gold,12,.15f);
    Circle(M,283,286,-.61f,Cream,12,.15f);
    Circle(M,196,198,-.59f,Ink(0x66C6BE),12,.15f);
    Circle(M,119,121,-.54f,Gold,12,.15f);
    Circle(M,87,88,-.46f,Ink(0x53A696),48);
    Circle(M,80,81,-.43f,Gold,48);
    for(int I=0;I<12;++I)
    {
        float A=I*PI/6+.15f,B=A+PI/6;
        auto Pt=[](float R,float U,float Z){return V(R*Cosine(U),R*Sine(U),Z);};
        M.Quad(Pt(286,A,-.6f),Pt(286,B,-.6f),Pt(312,B,-26),Pt(312,A,-26),I%2?Ink(0x183544):Ink(0x254856));
        M.Quad(Pt(312,A,-26),Pt(312,B,-26),Pt(312,B,-44),Pt(312,A,-44),Jet);
        M.Quad(Pt(312,A,-44),Pt(312,B,-44),Pt(311,B,-47),Pt(311,A,-47),Gold);
        M.Quad(Pt(311,A,-47),Pt(311,B,-47),Pt(185,B,-187),Pt(185,A,-187),Sea);
        M.Tri(Pt(123,A,-.28f),Pt(189,A+.13f,-.28f),Pt(165,A+.26f,-.28f),Ink(0x285460));
        Circle(M,228,232,-.1f,Gold,6,A+.045f,.205f);
        Circle(M,223,224,-.18f,Gold,9,A+.025f,.40f);
        float R=142+Sine(I*7.31f+T*.52f)*8.f;
        const V K=Pt(R,A+T*.081f,4);
        M.Tri(K+V(0,0,7),K+V(3,4,0),K+V(-3,-4,0),Gold);
        M.Tri(K-V(0,0,7),K+V(3,4,0),K+V(-3,-4,0),Ink(0xBB6E43));
    }
    for(int I=0;I<48;++I)
    {
        float A=I*PI/24+T*.023f;
        Circle(M,93,I%4==0?107:98,.2f,I%4==0?Gold:Ink(0x499789),1,A,.015f);
    }
    if(!Two)Shadow(M,1.1f);
}
void Petals(FFoldMesh& M,float T,float D,bool Title,float Sky)
{
    M.Identity();
    const C Amber=Ink(0xFFCB62), Rose=Ink(0xEF5534);
    int N=Title?62:37;
    for(int I=0;I<N;++I)
    {
        float Q=float(I);
        float X=FMath::Fmod(13227.f + Q*783.33f - FMath::Fmod(T*118+D*.78f,6500.f),6500.f);
        float L=T*.77f+Q*2.17f;
        float Y=(I%2?1.f:-1.f)*(975+FMath::Fmod(Q*971.2f,2500.f))+Sine(L*.61f)*310.f;
        float Z=FMath::Fmod(Q*713.3f,2550.f)-920.f+Sine(L)*280.f;
        if(Title)
        {
            X=85.f+FMath::Fmod(3000.f+Q*655.1f-FMath::Fmod(T*39.f,1860.f),1860.f);
            Y=FMath::Fmod(15000.f+Q*369.7f+T*46.f,1590.f)-795.f;
            Z=142.f+355.f*Sine(L*.54f+Q);
            if(X<410 && FMath::Abs(Y-145)<72.f)continue;
        }
        float B=Q*7.74f+T*2.f;
        float W=(Title?6:13)*(1.f+.40f*Sine(Q*4.2f))*Fade(X/320.f);
        V Center(X,Y,Z),U=V(.4,Cosine(B),Sine(B))*W,V0=V(1.2f,-Sine(B)*.5f,Cosine(B)*.5f)*W;
        C Base=I%5==0?Rose:I%2?Amber:Ink(0xFFF6D3);
        Base=Mix(Base,Wash(Sky),.26f*Fade(X/3900.f));
        M.Tri(Center+U,Center-U,Center+V0,Base);
        M.Tri(Center+U,Center-U,Center-V0*.6f-V(0,0,W*.34f),Mix(Base,Rose,.43f));
    }
}
void SpeedGlyphs(FFoldMesh& M,float T,float X,float Amount,C Dye)
{
    if(Amount<=.04f) return;
    M.Identity();
    for(int32 I=0;I<46;++I)
    {
        float K=I*2.40827f;
        float A=K+.31f*Sine(K*2+T*1.4f);
        float R=500.f+380.f*Wave(K*1.7f);
        float Front=FMath::Fmod(24000.f+K*239.f-FMath::Fmod(X*1.9f,4100.f),4100.f);
        const V U(Front, R*Cosine(A), 355.f+.63f*R*Sine(A));
        float W=(2.f+4.6f*Wave(K*3.f))*Amount;
        M.Tri(U,U+V(0,-Sine(A)*W,Cosine(A)*W),U+V(Amount*(260.f+590.f*Wave(K)),0,0),I%3?Dye:Ink(0xFFF6DB));
    }
}
void Path(FFoldMesh& M,FFoldPlay& L,float T,float X,float Rotation,float Palette)
{
    const auto& Track=L.Sim.Map;
    const auto& R=L.Sim.R;
    const float Horizon=L.User.Quality?29600.f:19700.f;
    const float Close=L.User.Quality?6500.f:4300.f;
    const auto Lod=[&](float U){return U<Close?0:U<Close*2.2f?1:2;};
    M.Identity();
    M.Wash=Wash(Palette);
    M.FogStart=1450.f;
    M.FogFactor=.89f/(Horizon-1450.f);
    for(const auto& A:Track.Roads)
    {
        if(A.End<X-Chase-100 || A.X>X+Horizon) continue;
        float U=A.X-X;
        Gravity(M,A.Side,Rotation,U+Chase);
        M.Haze=A.Side==R.Side?.0f:.065f;
        DrawFoldRoad(M,A.End-A.X,A.Seed,A.Side,Lod(U),A.StartGap,A.EndGap);
        if(A.Rare && U<12300)
        {
            C Gold=Ink(0xFFCD52);
            for(float S:{-1.f,1.f})
            {
                float W=777.f*S;
                M.Quad({0,W,9},{A.End-A.X,W,9},{A.End-A.X,W-S*9.f,9},{0,W-S*9.f,9},Gold);
            }
        }
    }
    M.Haze=0;
    for(const auto& A:Track.Marks)
    {
        float U=A.X-X;
        if(U>Horizon*.74f) break;
        if(U<-790.f) continue;
        int Q=Lod(U);
        auto One=[&](P Type,float Y=0.f,float Offset=0.f)
        {
            Gravity(M,A.Side,Rotation,U+Chase+Offset,Y);
            DrawFoldProp(M,Type,T+.0005f*A.X,A.Side,Q);
        };
        if(A.Kind==H::Turn)
        {
            if(U<140.f)continue;
            const float Start=Track.Nominal(A.X)*1.3f;
            if(U>Start-130.f)One(A.Dir<0?P::TurnLeft:P::TurnRight,0,-Start);
            if(A.Choice && U>Start*.46f-120.f)One(A.Dir<0?P::TurnRight:P::TurnLeft,0,-Start*.46f);
            continue;
        }
        if(A.Kind==H::Gap)
        {
            if(U-A.Width*.5f>60.f)
            {
                Gravity(M,A.Side,Rotation,U+Chase-A.Width*.5f);
                for(int32 I=-5;I<=5;++I)
                {
                    float Y=I*127.f;
                    M.Tri({-127,Y-42,5},{-20,Y,5},{-127,Y+42,5},Ink(0xFFAE4C));
                    M.Tri({-127,Y-25,6},{-65,Y,6},{-127,Y+25,6},Ink(0xCC4133));
                }
            }
            continue;
        }
        if(U<-50 && (A.Kind==H::Dash || A.Kind==H::Duck || A.Kind==H::Dodge || A.Kind==H::Checkpoint || A.Kind==H::Finish))continue;
        if(A.Resolved && A.Kind==H::Dash && A.Side==R.Side && L.Sim.Rewind<=0)continue;
        if(A.Kind==H::Finish){One(P::Finish);continue;}
        if(A.Kind==H::Checkpoint){One(P::Checkpoint);continue;}
        for(int Lane=-1;Lane<=1;++Lane)
        {
            float Y=Lane*FoldSim::LaneWidth;
            switch(A.Kind)
            {
                case H::Jump: One(P::Hurdle,Y);break;
                case H::Duck: One(P::Gate,Y);break;
                case H::Dash: One(P::Glass,Y);break;
                case H::Dodge: if(Lane!=A.Lane)One(P::Block,Y);break;
                case H::Boost: One(P::Boost,Y);break;
                case H::Spring: One(P::Spring,Y);break;
                default:break;
            }
        }
    }
    for(const auto& A:Track.Items)
    {
        const float U=A.X-X;
        if(U>Horizon*.63f) break;
        if(A.Taken || U<-255.f)continue;
        bool Halo=A.Kind==P::Ring;
        float Pull=(R.Magnet>0 || R.Flight>0) && R.Side==A.Side?Fade(1.f-U/820.f):0.f;
        float Y=FMath::Lerp(A.Y,R.Y,Pull);
        float Z=FMath::Lerp(A.Z,R.Z+104.f,Pull)+(Halo?11.f:8.f)*Sine(T*3.f+A.X*.002f);
        Gravity(M,A.Side,Rotation,U+Chase,Y,Z);
        DrawFoldProp(M,A.Kind,T+A.X*.00052f,A.Side,Lod(U));
    }
    M.Identity();
}
// A second, airborne slalom is drawn continuously in the camera's gravity frame.
// The player can fly through these aureoles even during a transition below.
// A successful dive unfolds a real, temporary sheet underfoot. Its creases
// radiate from a common hinge and the leading leaves bloom in sequence.
void PaperLotus(FFoldMesh& M, const FoldSim::Runner& R, float X, float Rotation)
{
    if(R.Bloom<=.001f) return;
    const float T=1.f-R.Bloom;
    const float Open=Fade(T/.19f), Close=Fade(R.Bloom/.36f);
    const C Deep=Ink(0x842040), Red=Ink(0xEF3340), Orange=Ink(0xFF7945),
        Silk=Ink(0xFFF0BF), Gold=Ink(0xFFC844), Amber=Ink(0xD78028);
    M.Identity();
    const float Travel=X-R.BloomX;
    for(int J=0;J<3;++J)
    {
        float U=T-.14f*J, Span=(J==0?1.f:.59f)*Fade(U/.15f)*Close;
        if(Span<.01f)continue;
        float DX=(J==0?224.f:J==1?822.f:1400.f)-Travel*.69f;
        if(DX<-720.f)continue;
        Gravity(M,R.BloomSide,Rotation,Chase+DX,R.BloomY,9.f-J);
        float Twist=(J%2?-1.f:1.f)*T*.77f;
        const int Count=J==0?14:10;
        auto P=[&](float Angle,float Length,float H)
        {
            return V(Span*Length*Cosine(Angle),Span*Length*Sine(Angle),Span*H);
        };
        for(int I=0;I<Count;++I)
        {
            float A=I*2.f*PI/Count+Twist, W=PI/Count;
            float Extent=(I%2?513.f:420.f)*(.94f+.06f*Sine(17.f*T+I));
            float Lift=70.f*(1.f-Open)+26.f+9.f*Sine(A*2+5.f*T);
            V Foot=P(A,45,1), Crest=P(A,Extent*.62f,16);
            V B=P(A-W*.84f,Extent*.59f,7), D=P(A+W*.84f,Extent*.59f,5);
            V Tip=P(A,Extent,Lift);
            M.Tri(Foot,B,Crest,I%2?Red:Orange);M.Tri(Foot,Crest,D,I%2?Orange:Red);
            M.Tri(Crest,B,Tip,I%2?Orange:Silk);M.Tri(Crest,Tip,D,I%2?Red:Orange);
            M.Tri(B,Tip,P(A-W*.96f,Extent*.64f,5),Deep);
            M.Tri(D,P(A+W*.91f,Extent*.66f,6),Tip,Gold);
            M.Tri(P(A-W*.14f,94,5),P(A,Extent*.61f,18),P(A+W*.25f,94,5),Gold);
        }
        Circle(M,0,105.f*Span,6,Amber,16);
        Circle(M,0,77.f*Span,7,Gold,12,Twist);
        Circle(M,115.f*Span,121.f*Span,13,Silk,32);
        Circle(M,550.f*Span,554.f*Span,2,Gold,44);
        for(int J0=0;J0<4;++J0)
            Circle(M,573.f*Span,582.f*Span,4,Silk,9,J0*PI*.5f-T,1.06f);
    }
    M.Identity();
}
void SkyGates(FFoldMesh& M, const FoldSim::Runner& R, float Time)
{
    if (R.Flight<=0.f) return;
    const C Jade=Ink(0x66FFE0), Milk=Ink(0xFFF5CF),Amber=Ink(0xFFBC37),Deep=Ink(0x165360);
    for(int I=2; I>=R.GateIndex; --I)
    {
        float Dist=R.GateX[I]-R.X;
        if(Dist<-55.f) continue;
        M.Identity();
        M.O=V(Chase+Dist,FoldSim::LaneWidth*R.GateLane[I],630.f+18.f*Sine(Time*3.1f+I));
        M.X=V(0,1,0);M.Y=V(0,0,1);M.Z=V(-1,0,0);
        const float Reveal=Fade((FoldSim::ChargeDuration-R.Flight)*3.7f);
        const float Size=Reveal*FMath::Clamp(1.12f-Dist/47000.f,.79f,1.f);
        const float Rad=183.f*Size;
        C Edge=(I==2?Amber:Jade);
        const float Phase=Time*(I%2?-1.6f:1.6f);
        Circle(M,Rad-16.f*Size,Rad+10.f*Size,0.f,Deep,38);
        Circle(M,Rad-10.f*Size,Rad+5.f*Size,2.f,Edge,38);
        Circle(M,Rad-18.f*Size,Rad-13.f*Size,3.f,Milk,38);
        Circle(M,Rad+18.f*Size,Rad+21.f*Size,1.f,Milk,10,Phase,1.98f);
        Circle(M,Rad+18.f*Size,Rad+21.f*Size,1.f,Milk,10,Phase+PI,1.98f);
        for(int K=0;K<8;++K)
        {
            float A=Phase*.625f+K*PI/4;
            V N(Cosine(A),Sine(A),0),D(-Sine(A),Cosine(A),0);
            V Mid=N*Rad+V(0,0,4);
            M.Tri(Mid-N*(28*Size), Mid+D*12*Size,Mid+N*(K%2?17:38)*Size,Edge);
            M.Tri(Mid-N*(28*Size), Mid-D*12*Size,Mid+N*(K%2?17:38)*Size,Milk);
        }
        if(Dist>390)
        {
            float Z=5;
            for(float Sign:{-1.f,1.f})
            {
                V A(0,-11.f*Size,Z),B(Sign*69.f*Size,37.f*Size,Z),D(Sign*18.f*Size,-37.f*Size,Z);
                M.Tri(A,B,D,Amber);
                M.Tri(A,B,V(Sign*23.f*Size,10.f*Size,Z+4),Milk);
            }
        }
        if(I>0 && I>R.GateIndex)
        {
            float DX=R.GateX[I]-R.GateX[I-1];
            float DY=FoldSim::LaneWidth*(R.GateLane[I-1]-R.GateLane[I]);
            for(int K=1;K<=8;++K)
            {
                float A=K/9.f;
                V Core(DY*Fade(A),-130.f+53*Sine(A*PI),A*DX);
                M.Tri(Core+V(0,21,0),Core-V(17,0,0),Core+V(17,0,0),Edge);
                M.Tri(Core-V(0,21,0),Core-V(17,0,0),Core+V(17,0,0),Deep);
            }
        }
    }
    M.Identity();
}
// Folded birds fan out from the finish line. The inner hinges oscillate faster
// than the wingtips, so the changing silhouette reads as paper being flexed.
void Farewell(FFoldMesh& M, float T, float Progress, float Lane, int32 Number)
{
    M.Identity();
    const C Snow=Ink(0xFFF4CC), Light=Ink(0xFFC444), Sunset=Ink(0xF25831), Deep=Ink(0xBD5424);
    const auto Fan=[&](float At, float Rate,float Start,float Size)
    {
        float U=(Progress-At)*Rate;
        if(U<=0.f || U>=1.f)return;
        M.O=V(Chase,Lane,4);
        float R=Start+Size*(1.f-(1.f-U)*(1.f-U));
        for(int I=0;I<8;++I)
        {
            float Angle=.78539816f*I+U*.41f;
            Circle(M,R-13.f*(1.f-U),R,1,Light,8,Angle,.66f);
            Circle(M,R+13.f,R+21.f-U*7,1.3f,Snow,5,Angle+.17f,.34f);
        }
    };
    Fan(.05f,1.36f,39.f,540.f);Fan(.94f,1.39f,62.f,495.f);
    Fan(1.07f,1.46f,52.f,420.f);
    const int N=FMath::Clamp(11+Number/17,11,30);
    for(int I=0;I<N;++I)
    {
        float S=I%2?1.f:-1.f,K=I*4.46441f;
        float U=(Progress-.014f*I-.075f)*(.42f+.17f*Wave(K));
        if(U<=0.f || U>=1.f) continue;
        float Out=1.f-(1.f-U)*(1.f-U);
        float Size=(14.f+17.f*Wave(3*K))*Fade(U*11.f)*Fade(3.2f*(1-U));
        float Side=S*(33.f+Out*(393.f+497.f*Wave(2*K)));
        float High=25.f+Out*(224.f+814.f*Wave(K*7.37f))+Sine(T*5.f+K)*19.f;
        float Off=-48.f*Sine(U*PI)+(U*U)*(755.f+1050.f*Wave(K));
        M.O=V(Chase+Off,Lane+Side,High);
        float Yaw=-.55f*S+.48f*Sine(3.1f*U+K);
        M.X=V(Cosine(Yaw),Sine(Yaw),.39f)*Size;
        M.Y=V(-Sine(Yaw),Cosine(Yaw),0)*Size;
        M.Z=V(0,0,1)*Size;
        float Bend=.27f+.72f*Sine(10.f*T+K);
        const V Head(1.f,0,.36f),Tail(-1.42f,0,.03f),Chest(-.16f,0,-.41f);
        C Color=(I%5==0)?Sunset:Light;
        for(float W:{-1.f,1.f})
        {
            V Tip(-.74f,1.53f*W,Bend),Wing(.18f,.48f*W,.09f),Fold(-.5f,.72f*W,Bend*.48f);
            M.Tri(Head,Chest,Wing,Color);
            M.Tri(Chest,Tail,Wing,W<0?Deep:Color);
            M.Tri(Wing,Tail,Fold,Snow);
            M.Tri(Wing,Fold,Tip,W<0?Color:Snow);
            M.Tri(Fold,Tail,Tip,Color);
        }
    }
    M.Identity();
}
// Each front row is split into two tied but independent lanes. Their
// alternating bars sit on the same world-space rail as the timing cues.
void DuetRoad(FFoldMesh& M,const FFoldPlay& L,float T,float X,float Rotation,float Sky)
{
    M.Identity();
    M.Wash=Wash(Sky);M.FogStart=2900.f;M.FogFactor=.79f/17500.f;
    const auto& Course=L.Sim.Map;
    for(const auto& P0:Course.Roads)
    {
        if(P0.End+1040.f<X || P0.X>X+19400.f)continue;
        const float Begin=P0.X-X+Chase;
        Gravity(M,P0.Side,Rotation,Begin);
        const float Len=P0.End-P0.X;
        for(int I:{-1,1})
        {
            const auto Color=Ink(I<0?0xFFA04D:0x68DAFB);
            const float Y=I*657.f;
            M.Quad({0,Y-I*6.f,2.1f},{Len,Y-I*6.f,2.1f},{Len,Y,2.1f},{0,Y,2.1f},Color);
            M.Quad({0,I*5.f,2.8f},{Len,I*5.f,2.8f},{Len,I*11.f,2.8f},{0,I*11.f,2.8f},Color);
        }
    }
    for(const auto& Bar:Course.Music)
    {
        const float Distance=Bar.X()-X;
        if(Distance>18700.f)break;
        if(Distance<-173.f)continue;
        for(int I=0;I<2;++I)
        {
            const int Move=Bar.Move[I];if(!Move)continue;
            const float Lane=I?FoldSim::DuoLane:-FoldSim::DuoLane;
            const int Quality=Distance<5400.f?0:Distance<10400.f?1:2;
            Gravity(M,Bar.Side,Rotation,Distance+Chase,Lane);
            if(Bar.Turn)
            {
                const C Gold=Ink(0xFFBC34),Silk=Ink(0xFFF5CC);
                for(int J=0;J<3;++J)
                {
                    const float X0=-603.f-148.f*J;
                    const float W=188.f-J*23.f;
                    M.Quad({X0,0,4},{X0-98,-W,4},{X0-146,-W,4},{X0-51,0,4},J==0?Silk:Gold);
                    M.Quad({X0,0,4},{X0-98,W,4},{X0-146,W,4},{X0-51,0,4},J==0?Silk:Gold);
                }
                if(Distance>98.f)
                {
                    M.O+=M.Z*(128.f+17.f*Sine(T*5));
                    DrawFoldProp(M,P::Shard,T,Bar.Side,Quality);
                }
            }
            else
            {
                M.Y*=1.337f;
                DrawFoldProp(M,Move>0?P::Hurdle:P::Gate,T,Bar.Side,Quality);
                M.Y/=1.337f;
            }
            if(Distance>840.f && Distance<7950.f)
            {
                for(int J=0;J<2;++J)
                {
                    const float U=-807.f-J*436.f;
                    if(Distance+U<223.f)continue;
                    const float Z=Move>0?(J?124.f:232.f):56.f;
                    Gravity(M,Bar.Side,Rotation,Distance+Chase+U,Lane,Z);
                    M.X*=.68f;M.Y*=.68f;M.Z*=.68f;
                    DrawFoldProp(M,P::Shard,T+I*.6f+J*.4f,Bar.Side,Quality);
                }
            }
        }
    }
    M.Identity();
}
void Partners(FFoldMesh& M,FFoldPlay& L,float T,float X,float Rotation,bool Title)
{
    const auto& R=L.Sim.R;
    const auto& D=L.Sim.Pair;
    const float Portrait=Title?1.f:L.User.Motion?Fade(L.Intro/.60f):0.f;
    const float Success=Title?0.f:L.Salute();
    const float Close=Fade(Success/.88f);
    const float Jump=FoldSim::Unit((Success-.12f)/.58f);
    const float Air=Fade((.875f-D.Passage)/.18f)*Fade(D.Passage/.36f);
    const float Wing=Fade((.875f-D.Launch)/.16f)*Fade(D.Launch/.25f);
    FVector Hips[2];
    const int32 First=L.PreviewSkin>=0?L.PreviewSkin:L.User.Outfit;
    for(int I=0;I<2;++I)
    {
        const auto& F=D.Fox[I];
        const float S=I?1.f:-1.f;
        const float Lane=S*FMath::Lerp(FoldSim::DuoLane,112.f,Close);
        const float Rise=Title?0.f:FMath::Lerp(F.Z,D.Launch>0?226.f:152.f,Air)+133.f*4.f*Jump*(1.f-Jump);
        const float Y=FMath::Lerp(Lane,145.f+S*68.f,Portrait);
        const float Front=FMath::Lerp(Chase,390.f+S*13.f,Portrait);
        M.Identity();
        if(Title || L.Sim.Map.Has(R.Side,X))
        {
            Gravity(M,Title?0.f:float(R.Side),Title?0.f:Rotation,Front,Y);
            Shadow(M,Title?.88f:.92f-.44f*Fade(Rise/355.f));
        }
        M.Identity();
        FFoldPose Hero;
        Hero.Time=T+I*.084f;Hero.DistanceCm=X+I*70.f;
        Hero.Outfit=I?(First==1?0:1):First;
        Hero.Run=1.f-Portrait; Hero.Finish=Success;
        Hero.Slide=Title?0.f:F.Tuck; Hero.Air=Title?0.f:FMath::Max(Air,F.Air);
        Hero.Fold=Title?0.f:R.Dir*R.FoldBeat()*.62f;Hero.Ride=Title?0.f:Wing*.93f;
        Hero.VerticalSpeed=Title?0.f:F.VZ;Hero.Land=Title?0.f:F.Land/.22f;
        Hero.Lean=Title?0.f:S*.67f*Fade(F.Flash/.48f);
        float Heading=Title?PI+.34f+.13f*S+.086f*Sine(T*.64f+I)+(I?0.f:L.MenuYaw):
            -2.78f*Portrait+3.31612f*Fade(Jump)+.14f*Close*S;
        M.X=V(Cosine(Heading),Sine(Heading),0);M.Y=V(-Sine(Heading),Cosine(Heading),0);
        M.O=V(Front,Y,1.6f+Rise);
        Hips[I]=M.O+V(0,0,92.f-45.f*Hero.Slide);
        if(!Title && F.Flash>0.f)
        {
            M.Haze=Fade(F.Flash/.55f)*.54f;M.Wash=Ink(0xFF6847);
        }
        DrawFoldHero(M,Hero);
    }
    M.Identity();
    if(!Title && Portrait<.3f)
        DrawFoldThread(M,T,Hips[0],Hips[1],FoldSim::Unit(D.Chain/4.f),D.Pulse/.64f,Wing,D.Fault/.53f);
}

void Runner(FFoldMesh& M,FFoldPlay& L,float T,float X,float Rotation,bool Title)
{
    const auto& R=L.Sim.R;
    const float Rev=Fade(L.Sim.Rewind/.65f);
    const float Salute=L.Salute();
    const float LastStep=Fade(Salute/.35f);
    const float Arc=FoldSim::Unit((Salute-.12f)/.58f);
    const float Y=FMath::Lerp(R.Y,L.Sim.CrashY,Rev)*(1.f-LastStep);
    const float Rise=FMath::Lerp(R.Z,L.Sim.CrashZ,Rev)*(1.f-LastStep)+155.f*4.f*Arc*(1.f-Arc);
    const float Flight=FMath::Min(Fade(R.Flight/.39f),Fade((FoldSim::ChargeDuration-R.Flight)/.42f))*(1.f-LastStep);
    const float Fly=R.FoldBeat()*(1.f-LastStep);
    FFoldPose Hero;
    Hero.Time=T; Hero.DistanceCm=X;
    Hero.Outfit=L.PreviewSkin>=0?L.PreviewSkin:L.User.Outfit;
    M.Identity();
    if(Title)
    {
        float Yaw=PI+.34f+.15f*Sine(T*.57f)+L.MenuYaw;
        M.O=V(390,145,1);
        M.X=V(Cosine(Yaw),Sine(Yaw),0);
        M.Y=V(-Sine(Yaw),Cosine(Yaw),0);
        DrawFoldHero(M,Hero);
        return;
    }
    if(R.Ground || R.Z<545.f)
    {
        const float First=L.User.Motion?Fade(L.Intro/.60f):0.f;
        Gravity(M,R.Side,Rotation,Chase-First*372.f,Y+First*145.f,0);
        if(L.Sim.Map.Has(R.Side,X))Shadow(M,1.f-.59f*Fade(Rise/545.f));
    }
    M.Identity();
    M.O=V(Chase,Y,Rise+Fly*168.f+1.45f);
    Hero.Run=1.f-Flight;
    Hero.Ride=Flight;
    if(L.Won())
    {
        Hero.Finish=Salute;
        const float Yaw=3.316126f*Fade(Arc);
        M.X=V(Cosine(Yaw),Sine(Yaw),0);
        M.Y=V(-Sine(Yaw),Cosine(Yaw),0);
    }
    if(L.Intro>0 && L.User.Motion)
    {
        const float A=Fade(L.Intro/.60f);
        const float Heading=-2.8f*A;
        M.O.X-=A*372.f; M.O.Y+=A*145.f;
        M.X=V(Cosine(Heading),Sine(Heading),0);
        M.Y=V(-Sine(Heading),Cosine(Heading),0);
        Hero.Run=1.f-A;
    }
    Hero.Air=R.AirTime*(1.f-Flight);Hero.VerticalSpeed=R.VZ*(1.f-Flight);
    Hero.Slide=R.Tuck;Hero.Dash=Fade(R.Dash/.135f);
    Hero.Fold=R.Dir*Fly;Hero.Lean=R.Lean;
    Hero.Land=R.Land;
    Hero.Glide=R.Pose*(1.f-Flight);
    if(Flight>.001f)
    {
        float Tilt=-.16f*R.Lean+.04f*Sine(T*3.4f);
        M.Y=V(0,Cosine(Tilt),Sine(Tilt));M.Z=V(0,-Sine(Tilt),Cosine(Tilt));
        DrawFoldRay(M,T,Flight);
        M.O+=M.Z*1.6f;
    }
    if(R.Guard>0 && !L.Won())
    {
        M.Wash=Ink(0xFEEDA9);M.Haze=.11f+.21f*Wave(T*24.f);
        Circle(M,66,71,7,M.Wash,23,T*2.9f,4.35f,.16f*Sine(T*8));
    }
    DrawFoldHero(M,Hero);
    M.Identity();
    if(!L.Won() && (R.Dash>.001f || R.Slide>0 || R.Boost>.3f))
    {
        float W=FMath::Max(Fade(R.Dash/.12f),R.Slide>0?.42f:.60f);
        float Height=R.Slide>0?8.f:59.f;
        for(float Side:{-1.f,1.f})
        {
            for(int I=0;I<3;++I)
            {
                V B(Chase-4.f,Y+Side*(35.f+I*6.f),Rise+Height+I*5.f);
                const V Trail(-W*(266+I*44),Side*(I*7+27.f),4.f+3*Sine(T*12+Side));
                M.Tri(B,B+Trail,B+V(1,Side*5.f,5),Ink(I==0?0xFFF4C4:0xFF9C4A));
            }
        }
    }
    if(!L.Won() && L.User.Ghost && L.Ghost.Num()>=2 && R.Clock*15.f<L.Ghost.Num()-1 && !L.Demo)
    {
        float Pos=R.Clock*15.f;int32 I=int32(Pos);
        const FEchoKey& A=L.Ghost[I];
        const FEchoKey& B=L.Ghost[I+1];
        float D=FMath::Lerp(A.X,B.X,Pos-I)-X;
        L.BestDelta=D;
        if(D>275.f && D<9800.f)
        {
            Gravity(M,A.Turn,Rotation,Chase+D,FMath::Lerp(A.Y,B.Y,Pos-I),FMath::Lerp(A.Z,B.Z,Pos-I)+6.f);
            M.Haze=.79f; M.Wash=Ink(0x89EDE8);
            FFoldPose Echo;
            Echo.Time=T; Echo.DistanceCm=D+X;Echo.Run=1;Echo.Air=A.Air;Echo.Slide=A.Tuck;
            DrawFoldHero(M,Echo);
            M.Identity();
        }
    }
}
}
void FFoldPlay::DrawScene(float Dt)
{
    using namespace FoldArt;
    auto& M=Mesh;
    const auto& R=Sim.R;
    const bool Title=Menu();
    float X=Title?0.f:WorldX();
    float Rot=Sim.DisplayRoll();
    const bool Dragon=User.Mode==4,Two=User.Mode==5;
    float Sky=Title?(Dragon?1.78f:Two?.61f:0.f):Sim.Map.Palette(X);
    float T=Age;
    M.Reset((Dragon || Two)?27400:20600);
    const float Portrait=Title?1.f:User.Motion?Fade(Intro/.60f):0.f;
    DrawFoldVista(M,T,X,Sky,Portrait,!Dragon && !Two);
    if(Two)DrawFoldCranes(M,T,X,Sky,Portrait,User.Quality?1.f:0.f);
    if(!Title)DrawFoldIsles(M,T,X,Sky,User.Quality?1.f:0.f);
    if(Dragon)DrawFoldEncounter(M,*this,T,Sky,Title);
    Petals(M,T,X,Title,Sky);
    if(Title) Shrine(M,T,Two);
    else
    {
        FoldArt::Path(M,*this,T,X,Rot,Sky);
        if(Two)DuetRoad(M,*this,T,X,Rot,Sky);
        if(!Won()){PaperLotus(M,R,X,Rot);SkyGates(M,R,T);}
        else Farewell(M,T,Result,R.Y*(1.f-Fade(Salute()/.35f)),R.Birds);
        if(!R.Done)for(auto& S:PaperBits)
        {
            Gravity(M,S.Side,Rot,Chase+float(S.P.X)-X,float(S.P.Y),float(S.P.Z));
            float A=S.Spin+T*7.8f;
            float W=S.Scale*Fade(S.Life/S.Born*2.2f);
            FVector U(.37f*W,Cosine(A)*W,Sine(A)*W);
            FVector B(Sine(A*1.2f)*W,-.52f*W*Sine(A),.52f*W*Cosine(A));
            M.Tri(-U,U,B,S.Dye);
            M.Tri(-U,U,-B*.78f+V(.32f*W,0,0),Fold::Mix(S.Dye,Fold::Ink(0x5C273C),.19f));
        }
        M.Identity();
        if(User.Motion && !R.Done)SpeedGlyphs(M,T,X,Wind,Fold::Ink(R.Flight>0?0xFFC976:CurrentColor()));
    }
    if(Two)Partners(M,*this,T,X,Rot,Title);
    else FoldArt::Runner(M,*this,T,X,Rot,Title);
    M.Identity();
    Owner->Paper->SetProcMeshSection(0,M.Section);
    View.bConstrainAspectRatio=false;
    View.AspectRatio=16.f/9.f;
    View.PostProcessBlendWeight=1.f;
    // Keep the unlit pigment scale in packaged builds with fixed show flags.
    auto& Post=View.PostProcessSettings;
    Post.bOverride_ToneCurveAmount=true; Post.ToneCurveAmount=0.f;
    Post.bOverride_ExpandGamut=true; Post.ExpandGamut=0.f;
    Post.bOverride_VignetteIntensity=true; Post.VignetteIntensity=0.f;
    Post.bOverride_AutoExposureMethod=true; Post.AutoExposureMethod=AEM_Manual;
    Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Post.AutoExposureApplyPhysicalCameraExposure=false;
    Post.bOverride_AutoExposureBias=true; Post.AutoExposureBias=0.f;
    View.ProjectionMode=ECameraProjectionMode::Perspective;
    if(Title)
    {
        View.FOV=78.f;View.Location=V(0,0,142+2.f*Sine(T*.65f));View.Rotation=FRotator(-4.f,0.f,0.f);
    }
    else
    {
        const float Power=Fade(R.Flight/.5f);
        const float Spin=User.Motion ? R.Dir*R.FoldBeat():0.f;
        const float Shake=User.Motion?Impact:0;
        const float TargetFov=85.f+(User.Motion?(R.Speed-1850.f)*.004f+7.4f*Fade(R.Dash/.20f)+4.f*Power:0.f);
        CameraFov=FMath::FInterpTo(CameraFov,TargetFov,Dt,7.8f);
        CameraRoll=FMath::FInterpTo(CameraRoll,(User.Motion?R.Lean*2.9f:0.f)-7.6f*Spin,Dt,13.7f);
        SmoothY=FMath::FInterpTo(SmoothY,R.Y*.76f,Dt,10.4f);
        SmoothZ=FMath::FInterpTo(SmoothZ,FMath::Max(0.f,R.Z)*(.43f+.35f*Power)+55.f*R.FoldBeat(),Dt,9.1f);
        View.FOV=FMath::Lerp(CameraFov,78.f,Portrait);
        View.Location=V(-Power*102.f,SmoothY+Shake*10*Sine(T*86),355-213.f*Portrait+SmoothZ+Shake*7*Cosine(T*69));
        View.Rotation=FRotator(-9.5f+Portrait*5.5f+SmoothZ*.0092f+Shake*.6f*Cosine(T*100),R.Y*.0025f,CameraRoll);
    }
    if(Two && !Title)
    {
        View.Location.X-=147.f*(1.f-Portrait);
        View.Location.Z+=(1.f-Portrait)*(21.f+FMath::Min(Sim.Pair.Fox[0].Z,Sim.Pair.Fox[1].Z)*.13f);
    }
    if(Won())
    {
        const float U=Fade(Result/(User.Motion?1.28f:.96f));
        const float Drop=Fade(Result/.43f);
        View.FOV=FMath::Lerp(View.FOV,User.Motion?64.f:77.f,U);
        View.Location=V(FMath::Lerp(float(View.Location.X),Two?206.f:User.Motion?298.f:220.f,U),
            float(View.Location.Y)*(1.f-Drop),FMath::Lerp(float(View.Location.Z),134.f,Fade(Result/1.02f)));
        View.Rotation=FRotator(FMath::Lerp(float(View.Rotation.Pitch),-3.6f,Fade(Result/.85f)),
            float(View.Rotation.Yaw)*(1.f-Drop),float(View.Rotation.Roll)*(1.f-Drop));
    }
    if(Proof && (Frames==4 || Frames%120==0))
        UE_LOG(LogTemp,Display,TEXT("FOLD FRAME %d tris=%d d=%.1f t=%.2f pose=%.1f"), Frames,M.Count(),R.X,R.Clock,Rot);
}