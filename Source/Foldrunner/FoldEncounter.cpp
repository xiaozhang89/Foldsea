#include "FoldEncounter.h"
#include "FoldPlay.h"
#include "FoldDragon.h"
#include "FoldPearl.h"

namespace FoldEncounter
{
using V=FVector;
using Fold::Ink;
using Fold::Mix;
using FoldSim::Curve;
using FoldSim::Unit;

static V Between(const V& A,const V& B,float P){return A+(B-A)*P;}

// The burst occupies the depth of the head and breaks into tumbling paper
// triangles. A second, slower wave starts only at the final unbinding.
static void BreakLock(FFoldMesh& M,V Jaw,float T,float Age,int32 Count,bool Last)
{
    const float Life=Last?1.72f:.48f;
    if(Age<0.f || Age>=Life)return;
    const float U=Age/Life;
    const float J=1.f-(1.f-U)*(1.f-U);
    M.Identity();
    M.O=Jaw;
    const auto Gold=Ink(0xFFCC4D),Light=Ink(0xFFFADE),Pool=Ink(0x62FFE6);
    if(!Last)
    {
        for(int32 I=0;I<36;++I)
        {
            const float P=.17453293f*I+T*.53f,Q=P+.148f;
            auto At=[](float Radius,float A){return V(-39.f,Radius*FMath::Cos(A),Radius*FMath::Sin(A));};
            const float R=148.f+948.f*J, W=R+45.f*(1.f-U);
            M.Quad(At(R,P),At(W,P),At(W,Q),At(R,Q),I%3?Light:Gold);
        }
    }
    for(int32 I=0;I<Count;++I)
    {
        const float A=I*2.39996323f;
        const V Axis(0.f,FMath::Cos(A),FMath::Sin(A));
        const V Tangent=V::CrossProduct(V::ForwardVector,Axis);
        const float R=(Last?2240.f:1050.f)*(.7f+.31f*FMath::Sin(I*13.55f));
        const float Flutter=T*8.4f+A*1.2f;
        V Center=Axis*((.03f+J)*R)-V(R*U*.27f,0,U*U*(Last?1920.f:480.f));
        if(Last)Center+=V(1750.f+I%7*229.f,(I%11-5)*912.f,327.f);
        const float W=(Last?61.f:33.f)*(1.f-Curve((U-.52f)/.48f));
        const V V0=Axis*W, U0=(Tangent*FMath::Cos(Flutter)+V::ForwardVector*FMath::Sin(Flutter))*W;
        M.Tri(Center+V0*1.6f,Center-V0,Center+U0,I%3?Gold:Pool);
        M.Tri(Center+V0*1.6f,Center-V0,Center-U0*.54f,Light);
    }
    M.Identity();
}

static void Mirror(FFoldMesh& M,const V& Point,float Time,bool Perfect,float Age)
{
    M.Identity();
    M.O=Point;
    const FColor A=Ink(Perfect?0x60FFDA:0xFFB22B), B=Ink(0xFFFAD6);
    const float Size=127.f+46.f*Curve(Age/.14f);
    for(int I=0;I<8;++I)
    {
        const float P=I*PI*.25f+Time*.89f;
        const float Radius=Size+9.f*FMath::Sin(Time*14.f);
        const V Y(0,FMath::Cos(P),FMath::Sin(P));
        const V Z(0,-FMath::Sin(P),FMath::Cos(P));
        const V Tip=Y*(Radius+26.f);
        const V Root=Y*(Radius-28.f);
        M.Tri(Tip,Root,Z*16.f+Y*Radius,A);
        M.Tri(Root,Tip,Y*Radius-Z*11.f,B);
        for(int J=0;J<4;++J)
        {
            auto Q=[P](int K,float R)
            {
                const float X=P+.10f+.146f*K;
                return V(0,FMath::Cos(X)*R,FMath::Sin(X)*R);
            };
            M.Quad(Q(J,Radius),Q(J,Radius+4),Q(J+1,Radius+4),Q(J+1,Radius),B);
        }
    }
    M.Identity();
}
}

void DrawFoldEncounter(FFoldMesh& M,const FFoldPlay& L,float T,float Sky,bool Title)
{
    using namespace FoldEncounter;
    const auto& R=L.Sim.R;
    const float Eta=Title?FoldSim::Beyond:L.Sim.PearlETA();
    const float Burst=Title?0.f:R.LockFlash/.48f;
    const bool Wild=R.Released>0.f && !Title;
    const float TimeSince=R.Time-R.LastVolley;
    const float CurrentSign=(R.Touched&1)?-1.f:1.f;
    float Side=(R.Touched?2.f*Curve((TimeSince-.84f)/1.03f)-1.f:1.f)*CurrentSign;
    Side*=.92f+.054f*FMath::Sin(T*.94f);
    if(Wild)Side=FMath::Lerp(Side,.89f*FMath::Sin(R.Released*.89f+1.42f),Curve(R.Released/1.35f));
    if(!L.User.Motion)Side=.78f+.086f*FMath::Sin(T*.73f);
    if(Title) Side=.093f+.1f*FMath::Sin(T*.42f);
    if(L.Won()) Side=FMath::Lerp(Side,-.78f,Curve(L.Result/.93f));
    const float Attack=Title?.11f+.06f*FMath::Sin(T*2.3f):
        Curve((2.04f-Eta)/.51f)*Curve((Eta-1.19f)/.32f);
    const float Freedom=Title?0.f:float(R.Returned-(R.Riposte>0.f?1:0))/FoldSim::DragonSeals;
    const V Jaw=DrawFoldDragon(M,T,Sky,Side,Attack,Curve(Burst),Freedom,L.User.Quality?1.f:0.f);
    if(Title)return;
    if(R.LockFlash>0.f)BreakLock(M,Jaw,T,.48f-R.LockFlash,L.User.Quality?55:28,false);
    if(Wild)BreakLock(M,Jaw,T,R.Released,L.User.Quality?115:56,true);
    if(L.Sim.Rewind>0.f || R.Done)return;
    const V Target(920,R.Y,151.f+FMath::Max(0.f,R.Z));
    if(Eta<=1.54f && Eta>=-.04f)
    {
        const float U=Unit(1.f-Eta/1.54f);
        const float Q=U*(.88f+.12f*U);
        M.Identity();
        M.O=Between(Jaw,Target,Q)+V(0.f,Side*336.f,264.f)*(4.f*U*(1.f-U));
        const float Size=(181.f-102.f*U)*(1.f+.044f*FMath::Sin(T*25.f));
        DrawFoldPearl(M,T,Size,Curve((FoldSim::MirrorWindow+.21f-Eta)/.48f));
        if(R.Mirror>0.f) Mirror(M,Target-V(45,0,0),T,R.Pure,.94f-R.Mirror);
    }
    if(R.Riposte>0.f)
    {
        const float Age=FoldSim::PhoenixTime-R.Riposte;
        const float U=Unit(Age/FoldSim::PhoenixTime);
        const V From(910,R.RiposteY,202.f+FMath::Max(0.f,R.RiposteZ));
        M.Identity();
        M.O=From-V(15,0,59);
        DrawFoldGuard(M,T,Age/.55f,R.Pure);
        const V Lift(-174.f,Side*375.f,284.f);
        M.O=Between(From,Jaw,U)+Lift*(4.f*U*(1.f-U));
        M.X=(Jaw-From+Lift*(4.f-8.f*U)).GetSafeNormal();
        M.Y=V::CrossProduct(V::UpVector,M.X).GetSafeNormal();
        M.Z=V::CrossProduct(M.X,M.Y);
        DrawFoldPhoenix(M,T,U,R.Pure);
    }
    M.Identity();
}
