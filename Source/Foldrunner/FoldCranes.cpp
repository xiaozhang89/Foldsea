#include "FoldCranes.h"
#include "FoldMesh.h"

// The cranes share a travelling figure eight. The left and right banks are
// staggered, so the two birds never turn head-on at the same instant.
namespace FoldCraneArt
{
using V = FVector;
using Fold::Ink;
using Fold::Mix;

constexpr float Circle = 6.28318530718f;
static float Sn(float A) { return FMath::Sin(A); }
static float Cs(float A) { return FMath::Cos(A); }
static float Unit(float X) { return FMath::Clamp(X, 0.f, 1.f); }
static float Ease(float X)
{
    const float V0 = Unit(X);
    return V0 * V0 * (3.f - 2.f * V0);
}
static V Between(const V& A, const V& B, float F) { return A + (B - A) * F; }
static V Cross(const V& A, const V& B) { return V::CrossProduct(A, B); }

struct FLacquer
{
    FColor InkBlue, Shade, Fold, Paper, Snow, White, Gold, Silk, Brass, Red, Crown, Thread, Edge, Core;
    FLacquer(float Sky, bool Blue)
    {
        const float Dusk = Unit(Sky);
        const float Night = Unit(Sky - 1.f);
        InkBlue = Mix(Ink(0x101C32), Ink(0x101022), Night);
        Shade = Mix(Ink(0x25435B), Ink(0x364877), Dusk);
        Fold = Mix(Ink(0x749DA8), Ink(0x8799BE), Dusk);
        Paper = Mix(Ink(0xBBD9D2), Ink(0xCBCDEF), Dusk);
        Snow = Mix(Ink(0xFFF1CA), Ink(0xFCE4C4), Night);
        White = Ink(0xFFFDEC);
        Gold = Ink(0xFFB942);
        Silk = Ink(0xFFE293);
        Brass = Ink(0xA55A29);
        Red = Ink(0xBD2027);
        Crown = Ink(0xFF452C);
        Thread = Blue ? Ink(0x087DAD) : Ink(0xBF1233);
        Edge = Blue ? Ink(0x1CE0E7) : Ink(0xFF4429);
        Core = Blue ? Ink(0xB3FFF1) : Ink(0xFFAF4B);
    }
};

struct FFlight
{
    V O, Forward, Across, Up;
    float Size, Beat, Lift, Nod, Turn, Flare, Clock, Blend, Distance;
    bool Blue;
    FFlight(float Time, float Travel, float Portrait, bool IsBlue)
        : Clock(Time), Blend(Portrait), Distance(Travel), Blue(IsBlue)
    {
        const float Sign = Blue ? -1.f : 1.f;
        const float Offset = Blue ? 1.76f : 0.f;
        const float Phrase = .3482f * Time + .0000017f * Travel;
        const float Passage = 2.f * Phrase + .78f + .185f * Sn(Phrase + .63f) + .117f * Sn(3.f * Phrase);
        const float Phase = Passage + Sign * .337f * FMath::Square(Cs(Passage));
        const float Air = Time * .83f + Offset;
        const float Meet = Ease((FMath::Square(Sn(Passage)) - .516f) * 2.126f) * (1.f - Blend);
        Flare = Sign * Meet * Sn(Passage);
        Beat = 4.33f * Time + Offset + .39f * Sn(Air * 1.45f) + Sign * .23f * Cs(Phrase) + (Blue ? -.13f : .82f) * Blend;
        const float Speed = FMath::Lerp(Sign * Sn(Phase), Sign, Blend);
        Turn = FMath::Lerp(1.f - FMath::Abs(Sn(Phase)), .06f, Blend);
        const float Drift = .025f * Sn(3.32f * Phrase + .94f);
        const float RunU = Drift - Sign * (.468f + .051f * Sn(Phrase + Offset)) * Cs(Phase);
        const float RunV = .103f + .061f * Sn(Passage) * Sign + .013f * Sn(Air * .95f)
                                 - .007f * Sn(Beat - .49f);
        // In portrait view both beaks point into the space between the two
        // runners. The left third remains available for the paper menu.
        const float FrontU = (Blue ? .478f : .004f) + Sign * .024f * Sn(Time * .704f + .42f);
        const float FrontV = .184f + .017f * Sn(Air + .51f) - .006f * Sn(Beat - .28f);
        const float U = FMath::Lerp(RunU, FrontU, Blend);
        // During the opening camera move one companion dives underneath
        // while the other clears the ribbon, including reversed formations.
        const float Handoff = 4.f * Blend * (1.f - Blend);
        const float Height = FMath::Lerp(RunV, FrontV, Blend)
                           + (Blue ? -.094f : .051f) * Handoff;
        const float X = 70900.f + 6410.f * Sn(Phase + Offset) * Sign + 1540.f * Sn(Air);
        const float Eye = FMath::Lerp(380.f, 142.f, Blend);
        O = V(X, U * X, Eye + Height * X);
        Size = X * FMath::Lerp(.000095f, .000077f, Blend) * (1.f + .04f * Sn(Phrase + Offset));
        const V Screen = V(-U, 1.f, 0.f).GetSafeNormal();
        const V In = V(-1.f, -U, 0.f).GetSafeNormal();
        const float Yaw = FMath::Lerp(.165f + .128f * FMath::Square(Cs(Phase)), .136f + .054f * Sn(Air * .83f), Blend);
        const V Heading = (Screen * Speed + In * Yaw).GetSafeNormal();
        const V Port(-Heading.Y, Heading.X, 0.f);
        const float Pitch = .026f * Sn(Beat - .91f) + .064f * Sign * Cs(Phase) * (1.f - Blend) + .036f * Sn(Air);
        const float Bank = -.208f * Speed + .103f * Cs(Air) + .243f * Turn * Cs(Phase);
        const V Normal = V::UpVector * Cs(Pitch) - Heading * Sn(Pitch);
        Forward = Heading * Cs(Pitch) + V::UpVector * Sn(Pitch);
        Across = Port * Cs(Bank) + Normal * Sn(Bank);
        Up = Normal * Cs(Bank) - Port * Sn(Bank);
        Lift = 1.f - .55f * Meet + .054f * Sn(Air) - .101f * Blend;
        Nod = 53.f * Sn(Beat - 1.81f) + 79.f * Sn(Air) - 55.f * Sign * Sn(Passage);
        // A soft upper bound on the eye position keeps the countdown clear.
        const V Head = P(1810.f, 0.f, 348.f + Nod);
        const float Excess = float(Head.Z) - Eye - FMath::Lerp(.191f, .251f, Blend) * float(Head.X);
        O.Z -= .5f * (Excess + FMath::Sqrt(Excess * Excess + 14400.f));
    }
    V P(float X, float Y, float H) const
    {
        return O + Size * (Forward * X + Across * Y + Up * H);
    }
};

static void Taper(FFoldMesh& M, const V& A, const V& B, float Start, float End,
                  FColor Dark, FColor Pale, int32 Sides)
{
    const V Axis = (B - A).GetSafeNormal();
    const V U = Cross(Axis, FMath::Abs(float(Axis.Z)) > .89f ? V::RightVector : V::UpVector).GetSafeNormal();
    const V H = Cross(U, Axis);
    V Last = U;
    for (int32 I = 1; I <= Sides; ++I)
    {
        const float Theta = Circle * I / float(Sides);
        const V N = U * Cs(Theta) + H * Sn(Theta);
        const FColor Color = Mix(Dark, Pale, Unit(.49f + .64f * float(N.Z) - .19f * float(N.X)));
        if (End > 0.f)
            M.QuadC(A + Start * Last, A + Start * N, B + End * N, B + End * Last, Dark, Color, Pale, Color);
        else M.TriC(A + Start * Last, A + Start * N, B, Dark, Color, Pale);
        Last = N;
    }
}

static void Plume(FFoldMesh& M, const V& RootA, const V& RootB, const V& Tip, const V& Lift,
                  FColor Dark, FColor Side, FColor Ridge)
{
    const V L = Between(RootA, Tip, .72f) + .23f * (RootA - RootB);
    const V R = Between(RootB, Tip, .61f) + .23f * (RootB - RootA);
    const V Mid = (L + R) * .5f + Lift;
    M.QuadC(RootA, RootB, Mid, L, Dark, Dark, Ridge, Side);
    M.TriC(RootB, R, Mid, Dark, Side, Ridge);
    M.TriC(L, Mid, Tip, Side, Ridge, Side);
    M.TriC(R, Mid, Tip, Dark, Ridge, Side);
}

struct FSection
{
    float X, HalfW, Upper, Lower;
};

static void Body(FFoldMesh& M, const FFlight& F, const FLacquer& C, bool Rich)
{
    static constexpr FSection Hull[] = {
        {-1042.f, 51.f, 93.f, -56.f}, {-787.f, 185.f, 184.f, -135.f},
        {-514.f, 286.f, 253.f, -222.f}, {-151.f, 362.f, 311.f, -286.f},
        {197.f, 338.f, 296.f, -315.f}, {474.f, 242.f, 212.f, -226.f},
        {638.f, 120.f, 126.f, -71.f}, {702.f, 24.f, 82.f, 2.f}
    };
    const int32 N = Rich ? 8 : 6;
    V Last[8];
    for (int32 I = 0; I < 8; ++I)
    {
        V Ring[8];
        const FSection& H = Hull[I];
        for (int32 J = 0; J < N; ++J)
        {
            const float Angle = Circle * J / float(N);
            Ring[J] = F.P(H.X, Sn(Angle) * H.HalfW, .5f * (H.Upper + H.Lower + Cs(Angle) * (H.Upper - H.Lower)));
        }
        if (I > 0)
        {
            for (int32 J = 0; J < N; ++J)
            {
                const int32 K = (J + 1) % N;
                const float H0 = Cs(Circle * (J + .5f) / float(N));
                const FColor White = H0 > .59f ? C.White : (H0 > -.49f ? C.Snow : C.Paper);
                const FColor Base = H0 > .0f ? C.Paper : C.Fold;
                M.QuadC(Last[J], Last[K], Ring[K], Ring[J], I == 1 ? C.Shade : Base, White, White, White);
            }
        }
        for (int32 J = 0; J < N; ++J) Last[J] = Ring[J];
    }
    const int32 Count = Rich ? 7 : 5;
    for (int32 I = 0; I < Count; ++I)
    {
        const float K = I / float(Count - 1) * 2.f - 1.f;
        const float Arch = 83.f * Sn(F.Beat - 1.32f + K * .574f);
        const V A = F.P(-526.f, 198.f * K - 76.f, 72.f);
        const V B = F.P(-526.f, 198.f * K + 76.f, 72.f);
        const V End = F.P(-1540.f + FMath::Abs(K) * 303.f, K * (321.f + 94.f * F.Turn), -39.f + Arch + 87.f * K * K);
        Plume(M, A, B, End, F.Up * (64.f * F.Size), C.InkBlue, C.Shade, I % 3 ? C.Fold : C.Silk);
    }
}

static V NeckPoint(const FFlight& F, float U)
{
    const float Bend = .5f - .5f * Cs(U * 3.14159265f);
    const float H = 41.f + (313.f + F.Nod) * Bend - 89.f * Sn(Circle * U);
    const float Sway = 73.f * F.Turn * Sn(3.14159265f * U) + U * 17.f * Sn(F.Beat);
    return F.P(488.f + 1276.f * U, Sway, H);
}

static void Neck(FFoldMesh& M, const FFlight& F, const FLacquer& C, bool Rich)
{
    const int32 Steps = Rich ? 9 : 6;
    const int32 N = Rich ? 7 : 5;
    V Last[7];
    for (int32 I = 0; I <= Steps; ++I)
    {
        const float U = I / float(Steps);
        const V Mid = NeckPoint(F, U);
        const V Tangent = (NeckPoint(F, U + .015f) - NeckPoint(F, U - .015f)).GetSafeNormal();
        const V Up = Cross(Tangent, F.Across).GetSafeNormal();
        const float Radius = F.Size * (83.f + 85.f * FMath::Square(1.f - U) + 31.f * Ease((U - .7f) / .3f));
        V Ring[7];
        for (int32 J = 0; J < N; ++J)
        {
            const float A = Circle * J / float(N);
            Ring[J] = Mid + Radius * (Up * Cs(A) + F.Across * Sn(A));
        }
        if (I > 0)
        {
            for (int32 J = 0; J < N; ++J)
            {
                const int32 K = (J + 1) % N;
                const bool Nape = J == 0 || J == N - 1;
                const FColor Base = Nape ? C.White : C.InkBlue;
                const FColor Edge = Nape ? C.Snow : C.Shade;
                M.QuadC(Last[J], Last[K], Ring[K], Ring[J], Base, Base, Edge, Base);
            }
        }
        for (int32 J = 0; J < N; ++J) Last[J] = Ring[J];
    }
    if (Rich)
    {
        Taper(M, NeckPoint(F, .154f), NeckPoint(F, .203f), F.Size * 159.f, F.Size * 151.f, C.Brass, C.Gold, 7);
        Taper(M, NeckPoint(F, .208f), NeckPoint(F, .24f), F.Size * 155.f, F.Size * 146.f, C.Edge, C.Core, 7);
    }
}


static void Face(FFoldMesh& M, const FFlight& F, const FLacquer& C, bool Rich)
{
    const float H = 354.f + F.Nod;
    const float Y = 17.f * Sn(F.Beat);
    auto P = [&](float X, float W, float Z) { return F.P(X, Y + W, H + Z); };
    static constexpr FSection Skull[] = {
        {1654.f, 99.f, 115.f, -93.f}, {1759.f, 155.f, 149.f, -122.f},
        {1898.f, 153.f, 140.f, -119.f}, {1993.f, 99.f, 81.f, -78.f},
        {2022.f, 72.f, 46.f, -58.f}
    };
    const int32 Sides = Rich ? 8 : 6;
    V Last[8];
    for (int32 J = 0; J < 5; ++J)
    {
        const FSection& S = Skull[J];
        V Ring[8];
        for (int32 I = 0; I < Sides; ++I)
        {
            const float A = Circle * I / float(Sides);
            Ring[I] = P(S.X, S.HalfW * Sn(A), .5f * (S.Upper + S.Lower + Cs(A) * (S.Upper - S.Lower)));
        }
        if (J != 0)
        {
            for (int32 I = 0; I < Sides; ++I)
            {
                const int32 K = (I + 1) % Sides;
                const bool Top = I == 0 || K == 0;
                const FColor Color = Top ? C.Red : C.InkBlue;
                M.QuadC(Last[I], Last[K], Ring[K], Ring[I], J == 1 && Top ? C.White : Color,
                        Color, Top ? C.Crown : C.Shade, Color);
            }
        }
        for (int32 I = 0; I < Sides; ++I) Last[I] = Ring[I];
    }
    // The cap is a folded vermilion petal. The edges hang over the temples.
    const V Crest = P(1835.f, 0.f, 204.f);
    const V Brow = P(1984.f, 0.f, 88.f);
    const V Nape = P(1631.f, 0.f, 114.f);
    const V Point = P(2510.f, 0.f, -94.f + 38.f * Cs(F.Beat - 1.f));
    for (float S : {-1.f, 1.f})
    {
        const V A = P(1762.f, S * 144.f, 97.f);
        const V B = P(1913.f, S * 124.f, 85.f);
        M.TriC(Nape, A, Crest, C.Red, C.Crown, C.Crown);
        M.QuadC(Crest, A, B, Brow, C.Crown, C.Red, C.Crown, C.Gold);
        M.TriC(P(1500.f, S * 64.f, 66.f), A, P(1840.f, S * 166.f, 59.f), C.Paper, C.White, C.Snow);
        const V Eye = P(1900.f, S * 151.f, 14.f);
        const V Horizontal = F.Forward * (55.f * F.Size);
        const V Vertical = F.Up * (37.f * F.Size);
        M.QuadC(Eye - Horizontal, Eye + Vertical, Eye + Horizontal, Eye - Vertical, C.Gold, C.Silk, C.White, C.Gold);
        if (Rich)
        {
            const V Iris = Eye + F.Across * (S * 6.f * F.Size);
            M.Quad(Iris - Horizontal * .31f, Iris + Vertical * .65f, Iris + Horizontal * .35f, Iris - Vertical * .52f, C.InkBlue);
        }
        const V Cheek = P(1978.f, S * 103.f, -10.f);
        M.TriC(P(1964.f, 0.f, 69.f), Cheek, Point, C.Silk, C.Gold, C.Brass);
        M.TriC(P(1959.f, 0.f, -72.f), Cheek, Point, C.InkBlue, C.Brass, C.InkBlue);
    }
}

static void Wing(FFoldMesh& M, const FFlight& F, const FLacquer& C, float S, bool Rich)
{
    // Integrate lengths from shoulder through elbow, carpus, manus and outer
    // primaries. Delayed bending of each successive joint shapes the downbeat.
    static constexpr float Arm[] = {0.f, 565.f, 566.f, 514.f, 455.f, 395.f, 328.f};
    static constexpr float Lead[] = {325.f, 198.f, 341.f, 379.f, 225.f, -13.f, -367.f};
    static constexpr float Chord[] = {1029.f, 1389.f, 1507.f, 1317.f, 1034.f, 730.f, 314.f};
    static constexpr float Delay[] = {0.f, .0f, .22f, .47f, .75f, 1.04f, 1.37f};
    V Shoulder[7], Ridge[7], Saddle[7], Trailing[7];
    float Y = 173.f, H = 104.f;
    const float T = F.Beat + S * (.12f + .084f * Sn(F.Clock * .94f));
    // Feather the stroke as the near wing banks past the top of the frame.
    // The whole chain changes its sweep, preserving all six bone lengths.
    const V Reach = F.P(-860.f, S * 2620.f, 0.f);
    const float Ceiling = FMath::Lerp(.295f, .337f, F.Blend);
    const float Sight = FMath::Lerp(380.f, 142.f, F.Blend);
    const float High = float(Reach.X * Ceiling + Sight - Reach.Z) / F.Size;
    const float Low = float(Reach.Z - Sight + Reach.X * .067f) / F.Size;
    const float Rise = FMath::Clamp((High - 190.f) / 1720.f, .34f, 1.f);
    const float Fall = FMath::Clamp((Low - 151.f) / 1227.f, .45f, 1.f);
    for (int32 I = 0; I <= 6; ++I)
    {
        const float U = I / 6.f;
        const float Phase = T - Delay[I];
        const float Sweep = .163f - .245f * U + (.391f + U * .376f) * F.Lift * Sn(Phase)
                        + .164f * Sn(Phase - .67f) * Sn(Phase) - .096f * F.Turn * S + (F.Flare > 0.f ? .235f : .039f) * F.Flare;
        const float Bend = Sweep * (Sweep > 0.f ? Rise : Fall);
        Y += Arm[I] * Cs(Bend);
        H += Arm[I] * Sn(Bend);
        const float X = Lead[I] - U * U * (223.f + 240.f * Cs(Phase));
        const float Curl = Chord[I] * (.069f + .135f * Cs(Phase - .8f));
        Shoulder[I] = F.P(X, S * Y, H);
        Ridge[I] = F.P(X - .249f * Chord[I], S * Y, H + .087f * Chord[I]);
        Saddle[I] = F.P(X - .526f * Chord[I], S * Y, H + .037f * Chord[I] - .36f * Curl);
        Trailing[I] = F.P(X - Chord[I], S * (Y + 112.f + 229.f * U * U), H - Curl);
        if (I == 0) continue;
        const int32 J = I - 1;
        M.QuadC(Shoulder[J], Shoulder[I], Ridge[I], Ridge[J], C.Gold, C.Silk, C.White, C.Snow);
        M.QuadC(Ridge[J], Ridge[I], Saddle[I], Saddle[J], C.White, C.White, C.Paper, C.Snow);
        M.QuadC(Saddle[J], Saddle[I], Trailing[I], Trailing[J], C.Paper, C.Fold, C.InkBlue, C.Shade);
        if (Rich)
        {
            const V A = Between(Shoulder[J], Ridge[J], .24f);
            const V B = Between(Shoulder[I], Ridge[I], .24f);
            M.QuadC(Shoulder[J] + F.Forward * (F.Size * 24.f), Shoulder[I] + F.Forward * (F.Size * 24.f),
                    B + F.Up * (F.Size * 11.f), A + F.Up * (F.Size * 11.f), C.Brass, C.Gold, C.Silk, C.Gold);
        }
    }
    auto At = [](const V* Strip, float U)
    {
        const float T0 = Unit(U) * 6.f;
        const int32 J = FMath::Min(5, FMath::FloorToInt(T0));
        return Between(Strip[J], Strip[J + 1], T0 - float(J));
    };
    const int32 N = Rich ? 12 : 9;
    for (int32 I = 0; I < N; ++I)
    {
        const float U = (I + .5f) / float(N);
        const float A = Unit(U - .60f / N), B = Unit(U + .60f / N);
        const float Outer = Ease((U - .26f) * 1.39f);
        const float Flick = Sn(T - 1.23f - 1.37f * U);
        const float Fan = 193.f + 292.f * Outer;
        const V Tip = At(Trailing, U)
                    + (F.Across * (S * Fan * Outer) + F.Up * ((Fan + 90.f) * Flick * .58f)
                       - F.Forward * (Fan + 97.f * Sn(Circle * U))) * F.Size;
        const V Raised = F.Up * (F.Size * 59.f);
        const V RootA = At(Saddle, A) - Raised * .25f;
        const V RootB = At(Saddle, B) - Raised * .25f;
        Plume(M, RootA, RootB, Tip, -Raised, C.Shade, C.InkBlue, I % 4 == 3 ? C.Gold : C.Fold);
        // The second, ivory row overlaps each inky primary. Its lower crease
        // remains visible from the ground as the wrist rolls on the upstroke.
        const V Cover = Between(At(Saddle, U), Tip, .413f - .173f * Outer) - Raised * .79f;
        const V L = At(Ridge, A), R = At(Ridge, B);
        const V Peak = Between((L + R) * .5f, Cover, .66f) - Raised * .47f;
        M.TriC(L, Peak, Cover, C.White, C.Paper, C.Snow);
        M.TriC(R, Peak, Cover, C.Snow, C.White, C.Silk);
        M.TriC(L, Peak, R, C.White, C.Paper, C.White);
    }
}


static void Legs(FFoldMesh& M, const FFlight& F, const FLacquer& C, bool Rich)
{
    const int32 N = Rich ? 4 : 3;
    for (float S : {-1.f, 1.f})
    {
        const float Kick = 43.f * Sn(F.Beat - 1.14f + S * .93f) + S * 92.f + 111.f * F.Flare;
        const V Hip = F.P(-399.f, S * 126.f, -108.f);
        const V Knee = F.P(-1157.f, S * 143.f, -212.f + Kick * .6f);
        const V Ankle = F.P(-2079.f, S * 196.f, -239.f + Kick);
        const V Heel = Between(Knee, Ankle, .905f);
        const float R = F.Size;
        Taper(M, Hip, Knee, R * 46.f, R * 32.f, C.InkBlue, C.Shade, N);
        Taper(M, Knee, Ankle, R * 31.f, R * 23.f, C.InkBlue, C.Shade, N);
        Taper(M, Heel, Ankle, R * 36.f, R * 27.f, C.Brass, C.Silk, N);
        for (int32 J = -1; J <= 1; ++J)
        {
            const V Toe = F.P(J == 0 ? -2450.f : -2357.f, S * 201.f + 48.f * J, -263.f + Kick - J * 23.f);
            Taper(M, Ankle, Toe, R * 18.f, 0.f, C.InkBlue, C.Shade, 3);
        }
    }
}

// Sample each bird's own flight retrospectively. The fabric follows its
// turning path even through a cut, pause or a frame-rate change.
static void Streamer(FFoldMesh& M, const FFlight& F, const FLacquer& C, bool Rich)
{
    const int32 N = Rich ? 21 : 13;
    const float S = F.Blue ? -1.f : 1.f;
    V PrevL, PrevR, PrevFold;
    FColor PrevColor = C.Core;
    for (int32 I = 0; I <= N; ++I)
    {
        const float U = I / float(N);
        const float Wave = F.Clock * 3.91f - 8.9f * U + S * .89f;
        const float Twist = .63f * Sn(Wave - 1.95f) + .33f * Cs(Wave * .73f);
        const float W = 74.f * (1.f - U * U * U * .958f);
        const float H = -138.f - 381.f * U - 111.f * Sn(3.14159f * U)
                      + (249.f * Sn(Wave) + 110.f * Cs(1.58f * Wave)) * U
                      + 412.f * F.Flare * Ease(U * 2.65f);
        const float A = .71f * Ease(U);
        const FFlight Past(F.Clock - U * (1.17f - .32f * F.Blend), F.Distance, F.Blend, F.Blue);
        const V Near = F.P(-614.f - U * 4498.f, 181.f * Sn(Wave + .92f) * U, H);
        const V Far = Past.P(-614.f - U * 2222.f, 0.f, H - U * 180.f);
        const V Centre = Between(Near, Far, A);
        const V Rise = Between(F.Up, Past.Up, A);
        const V Side = Between(F.Across, Past.Across, A);
        const V Weft = (Rise * Cs(Twist) + Side * Sn(Twist)) * (W * F.Size);
        const V L = Centre - Weft;
        const V R = Centre + Weft;
        const V Seam = Centre + Side * (F.Size * W * .43f) + Weft * .25f;
        const FColor Color = Mix(C.Edge, C.Core, FMath::Square(Sn(Wave * 1.43f)) * .56f);
        if (I > 0)
        {
            M.QuadC(PrevL, L, Seam, PrevFold, C.Thread, C.Thread, Color, PrevColor);
            M.QuadC(PrevFold, Seam, R, PrevR, PrevColor, Color, C.Core, C.Core);
        }
        PrevL = L;
        PrevR = R;
        PrevFold = Seam;
        PrevColor = Color;
    }
}

static void Fly(FFoldMesh& M, float Time, float Distance, float Sky, float Blend, bool Blue, bool Rich)
{
    const FLacquer C(Sky, Blue);
    const FFlight F(Time, Distance, Blend, Blue);
    Body(M, F, C, Rich);
    Neck(M, F, C, Rich);
    Face(M, F, C, Rich);
    Wing(M, F, C, 1.f, Rich);
    Wing(M, F, C, -1.f, Rich);
    Legs(M, F, C, Rich);
    Streamer(M, F, C, Rich);
}
}

void DrawFoldCranes(FFoldMesh& M, float Time, float DistanceCm, float Sky, float Portrait, float Detail)
{
    M.Identity();
    const float Blend = FoldCraneArt::Ease(Portrait);
    FoldCraneArt::Fly(M, Time, DistanceCm, Sky, Blend, false, Detail > .5f);
    FoldCraneArt::Fly(M, Time, DistanceCm, Sky, Blend, true, Detail > .5f);
    M.Identity();
}
