#include "FoldRoad.h"

namespace FoldRoadArt
{
using Fold::Ink;
using Fold::Mix;
using V = FVector;
using C = FColor;

struct FDye
{
    C Paper, Edge, Body, Deep, Tip;
};

static FDye Dye(int32 Side)
{
    // The bevel and its inlaid line carry the same colour all the way to the horizon.
    switch (Side & 3)
    {
        case 1: return {Ink(0xFFEBC1), Ink(0xFFB452), Ink(0x49403A), Ink(0x271F26), Ink(0xB67038)};
        case 2: return {Ink(0xD9F5FF), Ink(0x6EBBFF), Ink(0x30425B), Ink(0x172036), Ink(0x4378BE)};
        case 3: return {Ink(0xFFE1D7), Ink(0xF78BAF), Ink(0x50364A), Ink(0x291D32), Ink(0xB95580)};
        default:return {Ink(0xD8FFDB), Ink(0x56DFBE), Ink(0x25494C), Ink(0x112632), Ink(0x258A84)};
    }
}

// A sheet is either the running surface (u = across, v = forward) or a sign
// facing the runner (u = across, v = up). All relief is actual mesh geometry.
struct FSheet
{
    FFoldMesh& M;
    V Base, U, W;

    V P(float X, float Y) const { return Base + U*X + W*Y; }

    void Tri(float A,float B,float D,float E,float G,float H,C Col) const
    {
        M.Tri(P(A,B),P(D,E),P(G,H),Col);
    }

    void Quad(float A,float B,float D,float E,float G,float H,float I,float J,C Col) const
    {
        M.Quad(P(A,B),P(D,E),P(G,H),P(I,J),Col);
    }

    void Band(float L,float Low,float R,float High,C Col) const
    {
        Quad(L,Low,R,Low,R,High,L,High,Col);
    }

    void Fade(float L,float Low,float R,float High,C Bottom,C Top) const
    {
        M.QuadC(P(L,Low),P(R,Low),P(R,High),P(L,High),Bottom,Bottom,Top,Top);
    }

    void Lozenge(float X,float Y,float A,float B,C Col) const
    {
        Quad(X-A,Y,X,Y+B,X+A,Y,X,Y-B,Col);
    }

    void Stroke(float A,float B,float D,float E,float R,C Col,float Taper=1.f) const
    {
        const float DX = D-A, DY = E-B;
        const float S = R*FMath::InvSqrt(FMath::Max(0.01f,DX*DX+DY*DY));
        const float X = -DY*S, Y = DX*S;
        Quad(A-X,B-Y,D-X*Taper,E-Y*Taper,D+X*Taper,E+Y*Taper,A+X,B+Y,Col);
    }

    void Chevron(float X,float Y,float HalfWidth,float Rise,float Weight,C Col) const
    {
        Quad(X-HalfWidth,Y-Rise,X,Y,X,Y-Weight,X-HalfWidth,Y-Rise-Weight,Col);
        Quad(X,Y,X+HalfWidth,Y-Rise,X+HalfWidth,Y-Rise-Weight,X,Y-Weight,Col);
    }

    void Circle(float X,float Y,float RX,float RY,float Inner,int32 N,C Col,C Light,float Start=0.f,float Sweep=2.f*PI) const
    {
        float S,Cs;
        FMath::SinCos(&S,&Cs,Start);
        V A = P(X+RX*Cs,Y+RY*S);
        V B = P(X+RX*Inner*Cs,Y+RY*Inner*S);
        for (int32 I=1; I<=N; ++I)
        {
            FMath::SinCos(&S,&Cs,Start+Sweep*I/N);
            const V D = P(X+RX*Cs,Y+RY*S);
            const V E = P(X+RX*Inner*Cs,Y+RY*Inner*S);
            if (Inner>0.f) M.QuadC(A,D,E,B,Col,Col,Light,Light);
            else M.TriC(A,D,B,Col,Col,Light);
            A = D;
            B = E;
        }
    }
};

static FSheet Front(FFoldMesh& M,float X)
{
    return {M, V(X,0,0), V(0,1,0), V(0,0,1)};
}

static FSheet Ground(FFoldMesh& M,float Z)
{
    return {M, V(0,0,Z), V(0,1,0), V(1,0,0)};
}

// A lacquered timber with a visible highlight and a darker side. No invisible
// back faces on objects whose collision runs out once the runner passes.
static void Timber(FFoldMesh& M,float X,float Y,float Z,float DX,float DY,float DZ,C Face,C Top,C Edge)
{
    const float A = X-DX, B = X+DX, L = Y-DY, R = Y+DY, Lo = Z-DZ, Hi = Z+DZ;
    M.Quad(V(A,L,Lo),V(A,L,Hi),V(A,R,Hi),V(A,R,Lo),Face);
    M.Quad(V(A,L,Hi),V(B,L,Hi),V(B,R,Hi),V(A,R,Hi),Top);
    M.Quad(V(A,L,Lo),V(B,L,Lo),V(B,L,Hi),V(A,L,Hi),Edge);
    M.Quad(V(A,R,Lo),V(B,R,Lo),V(B,R,Hi),V(A,R,Hi),Edge);
}

static void Shadow(FFoldMesh& M,float X,float Y,float A,float B)
{
    const FSheet S = Ground(M,3.f);
    S.Quad(Y-A,X-B,Y+A-20,X-B-19,Y+A+27,X+B-6,Y-A+9,X+B,Ink(0x101C27));
}

// Inlaid wave crests on the margins of the paper. Their long axis follows
// the run, while the curl always faces the centre of the strip.
static void Breaker(FFoldMesh& M,float X,float Sign,float Size,const FDye& D)
{
    const FSheet S {M,V(X,Sign*713,1.9),V(Size,0,0),V(0,-Sign,0)};
    const C ShadowInk = Mix(D.Body,D.Edge,0.30f);
    const C LightInk = Mix(D.Body,D.Paper,0.41f);
    const FSheet Foam {M,V(X,Sign*713,1.56),V(Size,0,0),V(0,-Sign,0)};
    Foam.Tri(-466,4,-16,5,-39,57,ShadowInk);

    S.Circle(0,32,57,34,0.61f,11,ShadowInk,LightInk,0.1f,4.23f);
    S.Stroke(57,36,386,4,6,ShadowInk,0.09f);

    const FSheet H {M,V(X,Sign*713,2.25),V(Size,0,0),V(0,-Sign,0)};
    H.Circle(6,31,21,12,0.f,6,LightInk,ShadowInk,0.16f,4.3f);
    H.Tri(-391,1,-81,5,-132,21,LightInk);
    H.Tri(-112,46,-136,31,-227,25,LightInk);
    H.Lozenge(86,50,15,5,LightInk);
    H.Lozenge(133,40,7,3,ShadowInk);
}

static void Watermark(FFoldMesh& M,float X,float S,const FDye& D)
{
    // A koi printed under the lacquer. Fleeting details near a lane boundary
    // make acceleration visible even on a stretch without obstacles.
    const C Oil = Mix(D.Body,D.Deep,0.63f);
    const C Scale = Mix(D.Body,D.Edge,0.065f);
    const C Gleam = Mix(D.Body,D.Paper,0.105f);
    const FSheet K {M,V(X,409*S,0.49),V(0,S,0),V(1,0,0)};
    const FSheet H {M,V(X,409*S,0.70),V(0,S,0),V(1,0,0)};
    K.Quad(-52,186,-21,241,33,232,66,158,Oil);
    K.Quad(-52,186,66,158,47,21,-69,55,Oil);
    K.Quad(-69,55,47,21,-12,-83,-85,-63,Oil);
    K.Quad(-85,-63,-12,-83,-86,-208,-114,-198,Oil);
    K.Tri(-60,124,-68,49,-136,19,Oil);
    K.Tri(57,103,45,28,121,-33,Oil);
    K.Quad(-114,-198,-86,-208,8,-280,-82,-262,Oil);
    K.Tri(-114,-198,-82,-262,-138,-332,Oil);
    H.Tri(-102,-219,-56,-252,-84,-240,Scale);
    H.Tri(-71,-101,-31,-67,-90,-145,Scale);
    H.Tri(-43,146,16,100,-52,-99,Scale);
    H.Tri(-42,46,33,115,16,86,Scale);
    H.Tri(-11,73,21,34,-37,-60,Scale);
    H.Lozenge(29,182,6,14,Gleam);
    H.Lozenge(-35,193,6,14,Gleam);
    H.Tri(-43,131,33,115,8,127,Scale);
    K.Circle(0,227,113,123,0.92f,9,Scale,Gleam,-0.12f,3.36f);
    K.Circle(0,227,140,157,0.96f,7,Scale,Scale,0.06f,2.20f);
    H.Lozenge(-136,290,7,15,Gleam);
    H.Lozenge(101,375,6,12,Gleam);
}

static void Lantern(FFoldMesh& M,float X,float Sign,const FDye& D,bool Pennant,int32 Lod)
{
    const float Y = 816*Sign;
    const C Black = Ink(0x141E2A), Bronze = Ink(0xAE7747), Gold = Ink(0xFFDA85);
    const float H = Pennant ? 326.f : 153.f;
    Timber(M,X,Y,0.5f*H-30,12,12,0.5f*H+30,Black,Bronze,Ink(0x353640));
    Timber(M,X,Y,26,26,24,28,D.Deep,D.Tip,Black);
    if (Lod==0) Timber(M,X,Y,55,24,22,4,Bronze,Gold,Bronze);

    if (Pennant)
    {
        const V A(X,Y,H), B(X-87,Y+Sign*30,H-6), E(X-198,Y+Sign*12,H-27);
        const V F(X-278,Y+Sign*48,H-21);
        const V Down(0,0,-97);
        const C Warm = Ink(0xEF6244), Cool = Ink(0xAB3D39);
        M.QuadC(A,B,B+Down,A+Down,Cool,Warm,Warm,Cool);
        M.QuadC(B,E,E+Down,B+Down,Warm,Cool,Cool,Warm);
        M.Tri(E,F,E+Down*0.71,Warm);
        M.Tri(E+Down*0.71,F+Down*1.07,E+Down,Cool);
        if (Lod==0)
        {
            M.Beam(A,B,3.0f,Gold,3);
            M.Beam(B,E,2.6f,Bronze,3);
            const FSheet Silk { M, V(X-44,Y+13*Sign,H-51),V(-1,Sign*0.345f,-0.067f),V(0,0,1) };
            Silk.Lozenge(0,0,24,27,Gold);
            M.Beam(A+V(0,0,2),A+V(0,0,32),8,Bronze,4);
        }
    }
    else
    {
        const V Low(X,Y,H-57), High(X,Y,H-7);
        M.Beam(Low,High,26,D.Paper,4);
        Timber(M,X,Y,H,29,28,6,D.Deep,D.Tip,Black);
        if (Lod==0)
        {
            Timber(M,X,Y,H-57,24,23,5,Bronze,Gold,Bronze);
            Front(M,X-27).Lozenge(Y,H-31,9,18,D.Tip);
        }
    }
}

// The paper roll at a free edge is deliberately different from a hazard.
// The exposed gold axle can be seen from a neighbouring gravity plane.
static void OpenEdge(FFoldMesh& M,float X,float Inward,const FDye& D,int32 Lod)
{
    const C Gold = Ink(0xEDC078), Umber = Ink(0x805939);
    const FSheet F = Front(M,X);
    F.Fade(-786,-79,786,0,D.Deep,D.Tip);
    FSheet T {M,V(X,0,2.6),V(0,1,0),V(Inward,0,0)};
    T.Band(-790,0,790,14,D.Paper);
    T.Band(-735,14,735,39,D.Edge);
    if (Lod>=2) return;
    M.Beam(V(X+27*Inward,-809,-53),V(X+27*Inward,809,-53),39,Umber,6);
    FSheet Rim {M,V(X-Inward,0,0),V(0,1,0),V(0,0,1)};
    Rim.Band(-735,-29,735,-21,Gold);
    for (float S : {-1.f,1.f})
    {
        M.Beam(V(X+27*Inward,S*771,-53),V(X+27*Inward,S*842,-53),47,Gold,6);
        T.Quad(S*650,39,S*732,39,S*732,186,S*708,110,D.Tip);
        if (Lod==0)
        {
            T.Tri(S*610,39,S*639,39,S*699,112,D.Edge);
            T.Tri(S*562,39,S*595,39,S*642,78,D.Edge);
            const FSheet Knob { M,V(X+27*Inward,843*S,-53),V(1,0,0),V(0,0,1) };
            Knob.Circle(0,0,29,29,0.37f,6,Umber,D.Tip);
        }
    }
}

} // namespace FoldRoadArt

void DrawFoldRoad(FFoldMesh& M,float Length,int32 Seed,int32 Side,int32 Lod,bool Start,bool End)
{
    using namespace FoldRoadArt;
    if (Length <= 0) return;
    const FDye D = Dye(Side);
    const C Gold = Ink(0xE5B874);
    const C Stripe = Mix(D.Body,D.Paper,0.28f);
    const C Waist = Mix(D.Deep,D.Body,0.57f);
    const C Soot = Ink(0x0F1C28);
    const float X = Length;
    const FSheet Floor = Ground(M,0);
    const FSheet Paint = Ground(M,0.92f);

    // Continuous, broad quiet areas down the centre keep the character and
    // pickups readable at speed. Detail accumulates towards the margins.
    for (float S : {-1.f,1.f})
    {
        M.QuadC(V(0,0,0),V(X,0,0),V(X,718*S,0),V(0,718*S,0),D.Body,D.Body,Waist,Waist);
        Floor.Band(718*S,0,790*S,X,D.Deep);
        M.QuadC(V(0,S*790,0),V(X,S*790,0),V(X,S*790,-70),V(0,S*790,-70),D.Tip,D.Tip,D.Deep,D.Deep);
        M.QuadC(V(0,S*790,-70),V(X,S*790,-70),V(X,S*673,-121),V(0,S*673,-121),Waist,Waist,Soot,Soot);

        // A continuous line of colour along the two turned edges.
        M.QuadC(V(0,S*728,0),V(X,S*728,0),V(X,S*754,10),V(0,S*754,10),D.Tip,D.Tip,D.Edge,D.Edge);
        M.QuadC(V(0,S*754,10),V(X,S*754,10),V(X,S*782,10),V(0,S*782,10),D.Paper,D.Paper,D.Edge,D.Edge);
        M.Quad(V(0,S*782,10),V(X,S*782,10),V(X,S*790,0),V(0,S*790,0),D.Edge);
        Paint.Band(704*S,0,714*S,X,D.Edge);
        if (Lod>=2) continue;

        const float Seal = X*0.515f;
        Paint.Band(241*S,0,248*S,Seal-86,Stripe);
        Paint.Band(241*S,Seal+86,248*S,X,Stripe);
        Paint.Lozenge(244.5f*S,Seal,9,44,Mix(Stripe,D.Paper,0.29f));
        Paint.Band(686*S,0,690*S,X,D.Tip);
        Paint.Band(615*S,0,620*S,X,Mix(D.Body,D.Paper,0.13f));
        const FSheet SidePanel { M,V(0,S*791,0),V(1,0,0),V(0,0,1) };
        SidePanel.Band(0,-27,X,-15,D.Edge);
        SidePanel.Band(0,-60,X,-55,Gold);

        // Dovetailed laminated brackets, visible below a rotated course.
        const float T = X*0.71f;
        const V Foot(T,S*555,-237);
        const V Lip(T,S*811,-39);
        const V OuterA(T-157,S*794,-46), OuterB(T+157,S*794,-46);
        M.TriC(OuterA,OuterB,Foot,D.Tip,Waist,Soot);
        M.TriC(OuterA,Foot,V(T-117,S*424,-108),D.Deep,Soot,Soot);
        M.TriC(OuterB,Foot,V(T+117,S*424,-108),D.Deep,Soot,Soot);
        M.Quad(OuterA,OuterB,Lip+V(94,0,20),Lip-V(94,0,-20),D.Deep);
        if (Lod>0) continue;

        Breaker(M,X*0.37f,S,X/2280.f,D);
        // Dry-brush streaks on the lacquer. Keep contrast low to prevent shimmer.
        const C Tint = Mix(Waist,D.Body,0.62f);
        Paint.Tri(543*S,X*0.96f,585*S,X*0.51f,573*S,X*0.79f,Tint);
        Ground(M,0.31f).Tri(359*S,X*0.09f,418*S,X*0.54f,398*S,X*0.23f,Tint);
        Paint.Tri(681*S,X*0.90f,661*S,X*0.74f,676*S,X*0.70f,D.Tip);
        Paint.Tri(648*S,X*0.79f,643*S,X*0.68f,664*S,X*0.64f,D.Tip);
        Paint.Band(240*S,Seal-68,249*S,Seal-59,Stripe);
        Paint.Band(240*S,Seal+59,249*S,Seal+68,Stripe);

        const FSheet Brush = Ground(M,0.28f);
        const C BlackInk = Mix(D.Deep,D.Body,0.65f);
        const C BrightInk = Mix(D.Body,D.Paper,0.03f);
        Brush.Tri(217*S,X*0.91f,214*S,X*0.89f,34*S,X*0.89f,BlackInk);
        Brush.Tri(215*S,X*0.91f,214*S,X*0.912f,76*S,X*0.90f,BrightInk);
        Brush.Tri(264*S,X*0.89f,264*S,X*0.91f,592*S,X*0.91f,BlackInk);
        Brush.Tri(264*S,X*0.91f,264*S,X*0.915f,499*S,X*0.913f,BrightInk);
        Brush.Tri(64*S,X*0.02f,43*S,X*0.04f,98*S,X*0.39f,Mix(D.Body,BlackInk,0.55f));

        const FSheet Gilt = Ground(M,10.6f);
        Gilt.Band(754*S,T-64,782*S,T+64,D.Deep);
        FSheet Marks = Ground(M,11.f);
        Marks.Lozenge(768*S,T,11,46,Gold);
        Marks.Band(754*S,T-62,782*S,T-56,Gold);
        Marks.Band(754*S,T+56,782*S,T+62,Gold);

        M.Beam(OuterA,Foot,6,D.Tip,3);
        M.Beam(OuterB,Foot,6,Gold,3);
        const FSheet Stud { M,V(T,S*820,-31),V(1,0,0),V(0,0,1) };
        Stud.Lozenge(0,0,31,18,Gold);
    }

    M.Quad(V(0,-673,-121),V(X,-673,-121),V(X,673,-121),V(0,673,-121),Soot);
    if (Lod<2)
    {
        const FSheet Belly = Ground(M,-122);
        Belly.Fade(-581,X*0.68f,581,X*0.74f,D.Deep,Waist);
        Belly.Band(-87,0,87,X*0.68f,D.Deep);
        Belly.Band(-87,X*0.74f,87,X,D.Deep);
        Ground(M,0.67f).Band(-684,0,684,4,D.Deep);

        const uint32 K = static_cast<uint32>(Seed)*2654435761u + static_cast<uint32>(Side)*8321u;
        const float S = ((K>>6u)&1u) ? 1.f : -1.f;
        const bool Pennant = ((K>>9u)%5u)==0;
        Lantern(M,X*0.71f,S,D,Pennant,Lod);
        if (Lod==0 && ((K>>12u)%3u)==0) Lantern(M,X*0.71f,-S,D,false,Lod);

        if (Lod==0)
        {
            Watermark(M,X*0.43f,S,D);
            // Small flecks of loose folded paper under the outer arc.
            for (int32 I=0; I<3; ++I)
            {
                const V P(X*(0.28f+I*0.11f),-S*(877.f+I*52.f),-124.f-I*61.f);
                const V A = P+V(-42,26*S,14), B = P+V(77,-16*S,-9);
                M.Tri(P,A,B,(I==0) ? D.Paper : D.Tip);
                M.Tri(A,B,P+V(-17,-11*S,39),D.Edge);
            }
        }
    }
    if (Start) OpenEdge(M,0,1,D,Lod);
    if (End) OpenEdge(M,X,-1,D,Lod);
}

namespace FoldRoadArt
{
static void Hurdle(FFoldMesh& M,int32 Lod)
{
    const C Red = Ink(0xE94932), RedDark = Ink(0x982B2E), White = Ink(0xFFF8D5);
    const C Deep = Ink(0x3E2330), Gold = Ink(0xFFBA53);
    if (Lod<2) Shadow(M,0,0,207,59);
    Timber(M,0,0,53,40,205,50,Red,Gold,RedDark);
    const FSheet Face = Front(M,-41);
    Face.Fade(-205,5,205,92,RedDark,Red);
    Face.Band(-205,92,205,103,White);
    FSheet Mark = Front(M,-43);
    Mark.Chevron(0,95,71,46,29,White);
    if (Lod>=2) return;

    for (float S : {-1.f,1.f})
    {
        Timber(M,0,184*S,54,42,20,54,Deep,Gold,RedDark);
        Mark.Band(S*163,80,S*205,90,Gold);
        Mark.Band(S*163,21,S*205,28,Red);
        Mark.Quad(S*78,42,S*143,77,S*143,57,S*78,22,Gold);
        if (Lod==0)
        {
            Front(M,-44).Lozenge(184*S,54,12,15,Gold);
            Front(M,-45).Lozenge(184*S,54,6,8,Deep);
            Mark.Tri(S*102,27,S*143,49,S*143,40,RedDark);
            Ground(M,104).Band(S*148,-40,S*155,40,Deep);
            Ground(M,104).Band(S*15,-40,S*27,40,White);
        }
    }
    Mark.Band(-160,4,160,12,Deep);
    Front(M,-42).Chevron(0,90,78,48,37,RedDark);
    if (Lod==0) Ground(M,105).Chevron(0,37,103,37,30,RedDark);
}

static void Gate(FFoldMesh& M,int32 Lod)
{
    const C Dark = Ink(0x122A43), Blue = Ink(0x2075A6), Lapis = Ink(0x123B68);
    const C Cool = Ink(0x4BD8EE), White = Ink(0xF7FFDE), Gold = Ink(0xF7BF67);
    if (Lod<2) Shadow(M,0,0,195,61);
    Timber(M,0,0,220,43,205,114,Blue,Cool,Lapis);
    const FSheet Face = Front(M,-44);
    Face.Fade(-205,121,205,297,Lapis,Blue);
    Face.Band(-205,106,205,121,Cool);
    FSheet Sign = Front(M,-47);
    Sign.Chevron(0,130,106,-74,-53,White);
    if (Lod>=2)
    {
        for (float S : {-1.f,1.f}) Face.Band(185*S,0,205*S,106,Dark);
        return;
    }
    M.Quad(V(-43,-205,106),V(43,-205,106),V(43,205,106),V(-43,205,106),Cool);
    Timber(M,0,0,319,50,205,21,Dark,Cool,Lapis);
    for (float S : {-1.f,1.f})
    {
        Timber(M,0,S*194,149,45,11,149,Dark,Lapis,Lapis);
        Sign.Band(184*S,89,205*S,111,Gold);
        Sign.Band(184*S,19,205*S,29,Blue);
        Front(M,-45).Quad(125*S,127,179*S,140,179*S,288,125*S,288,Dark);
        Sign.Band(106*S,125,111*S,288,Cool);
        Sign.Lozenge(151*S,212,15,51,Gold);
        if (Lod==0)
        {
            Front(M,-51).Band(152*S,302,177*S,337,Gold);
            Front(M,-48).Lozenge(151*S,212,8,27,Dark);
            Sign.Band(145*S,153,157*S,161,Cool);
            Sign.Band(145*S,265,157*S,273,Cool);
            Front(M,-51).Band(0,327,152*S,334,Cool);
            Ground(M,341).Band(152*S,-50,177*S,50,Gold);
            Front(M,-48).Band(183*S,1,205*S,17,Lapis);
        }
    }
    Front(M,-46).Chevron(0,121,114,-78,-61,Dark);
    Sign.Chevron(0,224,65,-44,-18,Cool);
    Front(M,-52).Lozenge(0,318,47,17,Gold);
}

static void Block(FFoldMesh& M,int32 Lod)
{
    // Heavy red binding strips and the crossed seal distinguish this from
    // breakable glass, even when viewed from across the cylinder.
    const C Black = Ink(0x171D2B), BlueBlack = Ink(0x2C3141), Brown = Ink(0x552735);
    const C Coral = Ink(0xFC5840), Crimson = Ink(0xA42D33), White = Ink(0xFFE5AF);
    if (Lod<2) Shadow(M,0,0,208,185);
    Timber(M,0,0,242,161,202,239,Black,Brown,BlueBlack);
    const FSheet Face = Front(M,-162);
    Face.Fade(-185,10,185,480,Brown,Black);
    for (float S : {-1.f,1.f})
    {
        M.Tri(V(-161,112*S,481),V(-161,202*S,481),V(-161,202*S,520),Crimson);
        Front(M,-163).Band(159*S,0,202*S,481,Crimson);
        Front(M,-166).Stroke(92*S,144,-92*S,356,24,Coral);
    }
    if (Lod>=2) return;
    Front(M,-163).Lozenge(0,250,157,184,Crimson);
    Front(M,-164).Lozenge(0,250,143,165,Black);
    Front(M,-165).Lozenge(0,250,120,140,Brown);
    const FSheet Trim = Front(M,-167);
    Trim.Band(-202,14,202,26,Coral);
    Trim.Band(-202,463,202,476,Coral);
    for (float S : {-1.f,1.f})
    {
        const float Y = S*202;
        M.Quad(V(-161,Y,520),V(161,Y,520),V(161,Y,481),V(-161,Y,481),Brown);
        M.Quad(V(-161,Y,520),V(161,Y,520),V(161,112*S,481),V(-161,112*S,481),Coral);
        Trim.Band(150*S,26,159*S,463,Coral);
        Trim.Quad(0,397,147*S,463,76*S,463,0,422,Crimson);
        Trim.Quad(0,100,147*S,26,76*S,26,0,75,Crimson);
        const FSheet Flank { M,V(0,203*S,0),V(1,0,0),V(0,0,1) };
        Flank.Band(-161,26,-128,465,Brown);
        Flank.Band(-161,465,161,476,Crimson);
        Flank.Band(-161,14,161,26,Crimson);
        if (Lod==0)
        {
            for (float H : {69.f,238.f,423.f})
            {
                Trim.Lozenge(180*S,H,14,21,Black);
                Front(M,-168).Lozenge(180*S,H,6,10,White);
            }
            Trim.Stroke(92*S,144,-92*S,356,7,White);
            Flank.Lozenge(0,247,109,180,Brown);
            const FSheet Slash { M,V(0,204*S,0),V(1,0,0),V(0,0,1) };
            Slash.Stroke(-42,182,42,309,12,Crimson);
            Slash.Stroke(42,182,-42,309,12,Crimson);
            if (S>0) Ground(M,482).Band(-111,105,111,136,Crimson);
        }
    }
}

static void Glass(FFoldMesh& M,float Time,int32 Lod)
{
    const C Dusk = Ink(0x164265), Edge = Ink(0x6AF2FA), White = Ink(0xECFFF3);
    const C Near = Ink(0x237C9B), Far = Ink(0x46CEE8), Gold = Ink(0xFFDF6E);
    const C Tint = Mix(Edge,White,0.48f + 0.30f*FMath::Sin(4.f*Time));
    if (Lod<2) Shadow(M,0,0,201,50);

    const FSheet Face = Front(M,-29);
    if (Lod>=2) Face.Fade(-205,0,205,370,Near,Far);
    else
    {
        // A single radial fracture with irregular leading lines. The facets
        // are contiguous, giving a glassy sparkle without transparency.
        const float Y[] = {-205,-124,39,143,205,205,205,117,26,-173,-205,-205};
        const float Z[] = {0,0,0,0,0,158,370,370,370,370,370,192};
        const V Hub(-30,0,184);
        for (int32 I=0; I<12; ++I)
        {
            const int32 J = (I+1)%12;
            const C Mid = (I&1) ? Dusk : Near;
            M.TriC(Hub,Face.P(Y[I],Z[I]),Face.P(Y[J],Z[J]),Mid,(I%3) ? Far : Edge,(I&1) ? Near : Tint);
            if (Lod==0)
            {
                const float U = Y[I]*0.66f, W = 184+(Z[I]-184)*0.66f;
                Front(M,-31).Stroke(0,184,U,W,3.7f,White,0.23f);
                Front(M,-31).Stroke(U,W,Y[I],Z[I],1.3f,White,0.18f);
                if (I%3==0) Front(M,-31).Stroke(U,W,U+36,W+6,2,White,0.08f);
            }
        }
        for (float S : {-1.f,1.f})
        {
            const float A = S*205;
            M.QuadC(V(-29,A,0),V(29,A,0),V(29,A,370),V(-29,A,370),Dusk,Near,Far,Tint);
            Front(M,-32).Band(A,0,S*194,370,Edge);
            Front(M,-33).Tri(A,369,S*117,369,A,277,White);
            Front(M,-33).Tri(A,0,S*117,0,A,80,Edge);
        }
        M.Quad(V(-29,-205,370),V(-29,205,370),V(29,205,370),V(29,-205,370),Tint);
    }
    const FSheet Trim = Front(M,-32);
    Trim.Band(-194,357,194,370,Edge);
    Trim.Band(-194,0,194,10,Edge);
    Front(M,-33).Lozenge(0,185,97,133,Tint);
    Front(M,-34).Lozenge(0,185,87,120,Dusk);
    const FSheet Bolt = Front(M,-35);
    Bolt.Quad(14,267,49,267,-1,196,-57,170,White);
    Bolt.Quad(-57,170,-1,196,58,206,5,170,Gold);
    Bolt.Tri(5,170,58,206,-50,96,White);
}

static void Pad(FFoldMesh& M,bool Spring,float Time,int32 Lod)
{
    const C Body = Spring ? Ink(0x9E4735) : Ink(0x146569);
    const C Core = Spring ? Ink(0xF08339) : Ink(0x24BAA7);
    const C Trim = Spring ? Ink(0xFFCE55) : Ink(0x75FADD);
    const C White = Ink(0xFFFBD6);
    const C InkBlue = Ink(0x142739);
    const FSheet Rim = Ground(M,3.2f);
    const FSheet Face = Ground(M,4.6f);
    const FSheet Sign = Ground(M,6.0f);
    Rim.Band(-205,-210,205,210,InkBlue);
    Face.Fade(-189,-203,189,203,Body,Core);

    if (Spring)
    {
        if (Lod<2)
        {
            Sign.Circle(0,0,143,171,0.f,Lod>0 ? 12 : 24,Body,InkBlue);
            Ground(M,6.4f).Circle(0,0,151,181,0.9f,Lod>0 ? 12 : 24,Trim,White);
        }
        FSheet Lift = Ground(M,7.f);
        Lift.Chevron(0,123,86,77,49,White);
        Lift.Chevron(0,46,86,77,45,Trim);
        Lift.Lozenge(0,-71,18,35,Trim);
    }
    else
    {
        for (int32 I=0; I<3; ++I)
        {
            const float Pulse = 0.5f+0.5f*FMath::Cos(Time*11.f-I*2.09f);
            Sign.Chevron(0,-53+120*I,142,77,41,Mix(Trim,White,Pulse));
        }
    }
    if (Lod>=2) return;

    for (float S : {-1.f,1.f})
    {
        Sign.Band(184*S,-192,198*S,192,Trim);
        Sign.Quad(164*S,-197,177*S,-197,177*S,-103,164*S,-129,White);
        Sign.Quad(164*S,127,177*S,102,177*S,197,164*S,197,White);
        if (Spring)
        {
            // Lift vanes are open through the centre, unlike a solid hurdle.
            const float Z = 31.f+13.f*FMath::Sin(5.f*Time);
            const FSheet Side {M,V(0,S*183,0),V(1,0,0),V(0,0,1)};
            Side.Chevron(0,Z+44,96,43,18,Trim);
            Side.Chevron(0,Z+75,96,43,16,White);
            Front(M,-39).Chevron(172*S,Z+37,25,18,9,White);
        }
        else if (Lod==0)
        {
            for (int32 I=0; I<4; ++I)
            {
                const float X = -75.f+I*39.f;
                Sign.Quad(160*S,X,177*S,X+16,177*S,X+35,160*S,X+19,Trim);
            }
        }
    }
}

// Collectibles are hand-folded swifts. Their wing seams hold the silhouette
// against both dark ink and a light sky, with a narrow ivory paper edge.
static void Shard(FFoldMesh& M,float Time,int32 Lod)
{
    const float Wing = 25.f*FMath::Sin(Time*7.7f);
    const float B = 6.f*FMath::Sin(Time*4.f);
    const C Yellow = Ink(0xFFD339), Orange = Ink(0xF6801D), Umber = Ink(0xBB4C21);
    const C Light = Ink(0xFFF5A6), White = Ink(0xFFFFE5);
    const V Head(27,0,24+B), Keel(-13,0,-22+B), Nape(-14,0,14+B);
    for (float S : {-1.f,1.f})
    {
        const V Neck(3,15*S,0+B), Fold(-26,36*S,12+B+Wing*0.34f);
        const V Tip(-11,70*S,37+B+Wing), Tail(-46,21*S,-39+B);
        M.TriC(Head,Nape,Neck,White,Light,Yellow);
        M.Tri(Nape,Neck,Keel,Yellow);
        M.TriC(Neck,Keel,Tail,Orange,Umber,Orange);
        M.TriC(Neck,Head,Tip,Yellow,Light,White);
        M.TriC(Neck,Tip,Fold,Orange,Light,Yellow);
        M.TriC(Fold,Keel,Neck,Orange,Umber,Yellow);
        if (Lod<2)
        {
            M.Tri(Fold,Tip,Tip-V(2,10*S,13),Orange);
            M.Tri(Fold,Keel,Tail,Orange);
            M.TriC(Nape,Keel,Neck+V(-18,0,0),White,Yellow,Light);
        }
    }
    if (Lod==0)
    {
        const float Scale = 0.55f+0.45f*FMath::Sin(Time*5.7f);
        Front(M,-50).Lozenge(-43,40+B,8*Scale,21*Scale,White);
        Front(M,-51).Lozenge(-43,40+B,17*Scale,4*Scale,Light);
        Front(M,-50).Lozenge(57,-18+B,4,8,White);
    }
}

static void Halo(FFoldMesh& M,float Time,int32 Lod)
{
    const C Gold = Ink(0xFFAF26), Yellow = Ink(0xFFDB56), White = Ink(0xFFFFD7);
    const C Shade = Ink(0xBE5523);
    const int32 N = Lod==0 ? 24 : (Lod==1 ? 16 : 10);
    Front(M,7).Circle(0,0,133,133,0.77f,N,Shade,Gold);
    Front(M,-6).Circle(0,0,130,130,0.81f,N,Gold,White);
    if (Lod>=2) return;
    const float T = Time*0.83f;
    for (int32 I=0; I<4; ++I)
    {
        float S,Cs;
        FMath::SinCos(&S,&Cs,T+I*(0.5f*PI));
        const FSheet Gem { M,V(-9,Cs*118,S*118),V(0,-S,Cs),V(0,Cs,S) };
        Gem.Lozenge(0,0,14,25,White);
        if (Lod==0)
        {
            Front(M,-11).Circle(0,0,126,126,0.967f,5,White,Yellow,T+I*(0.5f*PI)+0.18f,0.70f);
            const FSheet Inlay { M,V(-10,Cs*118,S*118),V(0,-S,Cs),V(0,Cs,S) };
            Inlay.Lozenge(0,0,7,13,Shade);
        }
    }
    if (Lod==0) Front(M,-8).Circle(0,0,105,105,0.97f,24,Yellow,White);
}

static void Portal(FFoldMesh& M,bool Finish,float Time,int32 Lod)
{
    // A gently swept roof, hanging silk and a paper medallion over the open
    // path. The finish carries a sun instead of the smaller checkpoint seal.
    const C Black = Ink(0x192534), Blue = Ink(0x294255), White = Ink(0xFFF6C9);
    const C Gold = Ink(0xFFCE70), Bronze = Ink(0xA6623A);
    const C Accent = Finish ? Ink(0xF1573B) : Ink(0x44DABE);
    const C Light = Finish ? Ink(0xFFD055) : Ink(0xDDFFCE);
    const C Dark = Finish ? Ink(0x9B3030) : Ink(0x19666C);
    const float Z = Finish ? 817.f : 719.f;
    const FSheet Road = Ground(M,4.7f);
    Road.Band(-735,-92,735,92,Dark);
    Road.Band(-735,101,735,119,Light);
    Road.Band(-735,-119,735,-101,Light);

    Timber(M,0,0,Z-89,51,864,19,Accent,Gold,Dark);
    Timber(M,0,0,Z,70,539,30,Black,Gold,Blue);
    for (float S : {-1.f,1.f})
    {
        const float Y = 744*S;
        Timber(M,0,Y,0.5f*Z,43,37,0.5f*Z,Dark,Gold,Black);
        Front(M,-44).Band(Y-S*34,0,Y+S*13,Z-109,Accent);

        const V A(-70,539*S,Z+30), B(-79,894*S,Z+61), E(-81,1004*S,Z+108);
        const V Back(140,0,0), Lower(0,0,-60);
        M.Quad(A,B,B+Lower,A+Lower,Black);
        M.QuadC(B,E,E+Lower*0.47,B+Lower,Black,Blue,Black,Black);
        M.Quad(A,B,B+Back,A+Back,Gold);
        M.Quad(B,E,E+Back,B+Back,Light);
        M.Quad(E,E+Back,E+Back+Lower*0.47,E+Lower*0.47,Bronze);
        if (Lod>=2) continue;

        FSheet Eave = Front(M,-82);
        Eave.Stroke(0,Z+18,539*S,Z+18,7,Gold);
        Eave.Stroke(539*S,Z+18,894*S,Z+49,7,Gold);
        Eave.Stroke(894*S,Z+49,1004*S,Z+97,7,Gold,0.26f);

        Timber(M,0,Y,62,68,54,62,Black,Gold,Blue);
        Timber(M,0,Y,Z-132,62,52,19,Black,Bronze,Blue);
        FSheet Gilt = Front(M,-69);
        Gilt.Band(Y-51,91,Y+51,105,Gold);
        Gilt.Band(Y-37,142,Y+37,155,Gold);
        Gilt.Band(Y-37,Z-173,Y+37,Z-162,Gold);
        Gilt.Lozenge(Y,46,17,27,Accent);
        // Side silk hangs clear of all lanes.
        const float Y0 = 822*S, Y1 = 923*S;
        const float Drift = 18.f*FMath::Sin(2.8f*Time+S);
        const V L(0,Y0,Z+12), R(0,Y1,Z+26);
        const V Drop(-28,Drift,-252);
        const V Tail(-74,-Drift*0.7,-433);
        M.QuadC(L,R,R+Drop,L+Drop,Dark,Dark,Accent,Accent);
        M.QuadC(L+Drop,R+Drop,R+Tail,L+Tail,Accent,Accent,Dark,Dark);
        M.Tri(L+Tail,R+Tail,R+Tail+V(-35,Drift,-77),Dark);
        M.Tri(L+Tail,R+Tail,L+Tail+V(-35,Drift,-116),Dark);
        FSheet Seal = Front(M,-78);
        Seal.Lozenge(S*872,Z-159,29,68,Gold);

        if (Lod>0) continue;
        Gilt.Band(Y-40,118,Y+40,124,Bronze);
        Gilt.Band(Y-33,160,Y+33,165,White);
        Front(M,-70).Lozenge(Y,46,8,15,Light);
        Front(M,-79).Lozenge(S*872,Z-159,16,41,Dark);
        const float Hor = 542*S;
        M.Beam(V(0,Hor,Z-106),V(0,Hor,Z-204),5,Gold,4);
        M.Beam(V(0,Hor,Z-190),V(0,Hor,Z-284),48,Light,6);
        Timber(M,0,Hor,Z-190,41,41,7,Bronze,Gold,Dark);
        Timber(M,0,Hor,Z-284,41,41,7,Bronze,Gold,Dark);
        M.Beam(V(0,Hor,Z-291),V(-23,Hor+Drift,Z-360),6,Accent,4);
        Front(M,-49).Lozenge(Hor,Z-235,20,33,Accent);
        // Small folded paper shide on a sagging braided cord.
        for (int32 I=0; I<4; ++I)
        {
            const float A0 = 129+98*I, A1 = A0+98;
            const float H0 = Z-198+I*I*5;
            const float H1 = Z-198+(I+1)*(I+1)*5;
            Eave.Stroke(A0*S,H0,A1*S,H1,3.8f,Gold);
            if (I>0)
            {
                const FSheet Paper = Front(M,-83);
                Paper.Quad(A0*S,H0,(A0+22)*S,H0,(A0+6)*S,H0-29,(A0-16)*S,H0-29,White);
                Paper.Quad((A0-16)*S,H0-29,(A0+6)*S,H0-29,(A0+23)*S,H0-58,(A0+1)*S,H0-58,Light);
            }
        }
    }

    const float StampZ = Z-126;
    if (Lod<2)
    {
        Timber(M,0,0,Z-37,71,47,41,Black,Bronze,Blue);
        Front(M,-74).Circle(0,StampZ,125,125,0.f,Lod==0 ? 24 : 14,Black,Blue);
        Front(M,-75).Circle(0,StampZ,117,117,0.90f,Lod==0 ? 24 : 14,Gold,White);
    }
    FSheet Seal = Front(M,-77);
    if (Finish)
    {
        Seal.Circle(0,StampZ,89,89,0.f,Lod==0 ? 24 : 12,Accent,Light);
        if (Lod<2)
        {
            FSheet Inlay = Ground(M,5.6f);
            for (int32 I=0; I<16; ++I)
            {
                const float Y = -734.f+91.75f*I;
                Inlay.Band(Y,-92,Y+91.75f,0,(I&1) ? White : Black);
                Inlay.Band(Y,0,Y+91.75f,92,(I&1) ? Black : White);
            }
        }
    }
    else
    {
        Seal.Stroke(-64,StampZ+4,-16,StampZ-46,16,Light);
        Seal.Stroke(-16,StampZ-46,66,StampZ+48,16,Light);
        Ground(M,5.6f).Band(-735,-34,735,34,Accent);
    }
}

static void Turn(FFoldMesh& M,bool Right,float Time,int32 Side,int32 Lod)
{
    const FDye D = Dye(Side+(Right ? 1 : 3));
    const float S = Right ? 1.f : -1.f;
    const C Soot = Ink(0x10202C);
    // Read the command from either perspective. Ground strokes sweep towards
    // the new wall, then the two finials repeat it in elevation.
    for (int32 I=0; I<3; ++I)
    {
        const float Y = S*(I*409.f-406.f);
        const float Pulse = 0.5f+0.5f*FMath::Cos(Time*9.f-I*1.5f);
        const FSheet Under {M,V(0,Y,3.25),V(1,0,0),V(0,S,0)};
        const FSheet Over {M,V(0,Y,4.7),V(1,0,0),V(0,S,0)};
        if (Lod<2) Under.Chevron(0,217,207,246,138,Soot);
        Over.Chevron(0,185,195,230,92,Mix(D.Edge,D.Paper,Pulse));
    }
    if (Lod>=2) return;
    for (float J : {-1.f,1.f})
    {
        const float H = 182.f+10.f*FMath::Sin(4.f*Time);
        const float Y = 707*J;
        const FSheet Rim {M,V(0,Y,H),V(0,0,1),V(0,S,0)};
        const FSheet Mark {M,V(-3,Y,H),V(0,0,1),V(0,S,0)};
        Rim.Chevron(0,99,109,102,79,Soot);
        Mark.Chevron(0,83,95,92,48,D.Paper);
        if (Lod==0)
        {
            const FSheet Shine {M,V(-4,Y,H),V(0,0,1),V(0,S,0)};
            Shine.Chevron(0,72,89,85,29,D.Edge);
            Rim.Lozenge(0,-81,16,32,D.Edge);
            Rim.Lozenge(0,-136,9,17,D.Tip);
        }
    }
}
} // namespace FoldRoadArt

void DrawFoldProp(FFoldMesh& M,EFoldProp Type,float Time,int32 Side,int32 Lod)
{
    using namespace FoldRoadArt;
    switch (Type)
    {
        case EFoldProp::Hurdle:     Hurdle(M,Lod); break;
        case EFoldProp::Gate:       Gate(M,Lod); break;
        case EFoldProp::Block:      Block(M,Lod); break;
        case EFoldProp::Glass:      Glass(M,Time,Lod); break;
        case EFoldProp::Boost:      Pad(M,false,Time,Lod); break;
        case EFoldProp::Spring:     Pad(M,true,Time,Lod); break;
        case EFoldProp::Shard:      Shard(M,Time,Lod); break;
        case EFoldProp::Ring:       Halo(M,Time,Lod); break;
        case EFoldProp::Checkpoint: Portal(M,false,Time,Lod); break;
        case EFoldProp::Finish:     Portal(M,true,Time,Lod); break;
        case EFoldProp::TurnLeft:   Turn(M,false,Time,Side,Lod); break;
        case EFoldProp::TurnRight:  Turn(M,true,Time,Side,Lod); break;
    }
}
