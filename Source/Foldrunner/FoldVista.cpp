#include "FoldVista.h"
#include "FoldMesh.h"

// A moving woodblock print. The far sky is painted in angular coordinates,
// then the rock needles, waves and the swimmer live in real world space.
// There are no random streams or mutable assets to reset at a checkpoint.
namespace FoldVistaArt
{
using Fold::Ink;
using Fold::Mix;

constexpr float Circle = 6.28318530718f;
constexpr float EyeZ = 350.f;
constexpr float WaterZ = -4650.f;
constexpr float SunU = .305f;
constexpr float SunV = .117f;
constexpr float SunR = .124f;

static float Unit(float X)
{
    return FMath::Clamp(X, 0.f, 1.f);
}

static float Smooth(float X)
{
    X = Unit(X);
    return X * X * (3.f - 2.f * X);
}

static float Loop(float X, float Span)
{
    const float V = FMath::Fmod(X, Span);
    return V < 0.f ? V + Span : V;
}

// Fixed irregularities in the carved edges. This also keeps the silhouette
// coherent across frames, different framerates and rewind/restart.
static float Grain(int32 N)
{
    uint32 H = uint32(N) * 0x9E3779B1u;
    H ^= H >> 16;
    H *= 0x7FEB352Du;
    H ^= H >> 15;
    return float(H & 65535u) * (1.f / 65535.f);
}

static FVector Card(float X, float U, float V)
{
    return FVector(X, U * X, EyeZ + V * X);
}

struct FInks
{
    float Phase;
    FColor Zenith, Blue, Horizon, Mist, Glow, CloudTop, CloudBase, Gold;
    FColor SunTop, SunBase, Sea, Shallows, Glimmer, InkBlue, Jade, Red;

    FColor Tint(uint32 Day, uint32 Dusk, uint32 Night) const
    {
        return Phase <= 1.f ? Mix(Ink(Day), Ink(Dusk), Phase)
                           : Mix(Ink(Dusk), Ink(Night), Phase - 1.f);
    }

    explicit FInks(float InPhase) : Phase(FMath::Clamp(InPhase, 0.f, 2.f))
    {
        Zenith    = Tint(0x258FA0, 0x423266, 0x060F25);
        Blue      = Tint(0x8BCDC6, 0xA882B2, 0x1C3152);
        Horizon   = Tint(0xFFF1D1, 0xFFC6A0, 0x957769);
        Mist      = Tint(0xB6D9CD, 0xCFACB9, 0x4C5773);
        Glow      = Tint(0xFFE8B5, 0xFFAD8C, 0xAA7040);
        CloudTop  = Tint(0xFFF7D9, 0xFFE1C1, 0xD6A573);
        CloudBase = Tint(0xDDE8CE, 0xE7ABC3, 0x514966);
        Gold      = Tint(0xFFE09A, 0xFFE5B7, 0xFFD77B);
        SunTop    = Tint(0xF6402D, 0xFF634B, 0xFFBF4F);
        SunBase   = Tint(0xFFA74D, 0xFFE399, 0xFFFAAD);
        Sea       = Tint(0x15596B, 0x342E59, 0x06182E);
        Shallows  = Tint(0x4D9F9E, 0x85618C, 0x1B3D59);
        Glimmer   = Tint(0xFFEAB0, 0xFFCD9D, 0xFFBD55);
        InkBlue   = Tint(0x113747, 0x261F43, 0x081329);
        Jade      = Tint(0x397E81, 0x704F7A, 0x244765);
        Red       = Tint(0xC9492C, 0xD35442, 0xDE6739);
    }

    FColor Sky(float U, float V) const
    {
        const FColor Base = V < .19f
            ? Mix(Horizon, Blue, Smooth((V - .004f) / .21f))
            : Mix(Blue, Zenith, Smooth((V - .19f) / .245f));
        const float Du = U - SunU;
        const float Dv = V - SunV;
        const float Aureole = Unit(1.f - (Du * Du + Dv * Dv) / .252f);
        return Mix(Base, Glow, Aureole * Aureole * Aureole * .83f);
    }
};

// A tapered, horizontal brushstroke with an offset point on each end.
static void Stroke(FFoldMesh& M, float X, float U, float V, float HalfW, float HalfH, FColor Color)
{
    M.Quad(Card(X, U - HalfW, V), Card(X, U - HalfW * .62f, V + HalfH),
           Card(X, U + HalfW, V + HalfH * .12f), Card(X, U + HalfW * .45f, V - HalfH), Color);
}

static void Star(FFoldMesh& M, float X, float U, float V, float R, FColor Color)
{
    M.Quad(Card(X, U, V - R), Card(X, U - R * .33f, V),
           Card(X, U, V + R), Card(X, U + R * .33f, V), Color);
    if (R > .0033f)
    {
        Stroke(M, X - 50.f, U, V, R * .82f, R * .15f, Color);
    }
}

static void Halo(FFoldMesh& M, float R, float A0, float A1, float Width, FColor Color, int32 Count)
{
    auto At = [](float Rad, float Angle)
    {
        return Card(222000.f, SunU + Rad * FMath::Cos(Angle), SunV + .975f * Rad * FMath::Sin(Angle));
    };
    FVector P0 = At(R, A0);
    FVector P1 = At(R + Width, A0);
    for (int32 I = 1; I <= Count; ++I)
    {
        const float Angle = FMath::Lerp(A0, A1, float(I) / float(Count));
        const FVector Q0 = At(R, Angle);
        const FVector Q1 = At(R + Width, Angle);
        M.Quad(P0, P1, Q1, Q0, Color);
        P0 = Q0;
        P1 = Q1;
    }
}

static void DrawSky(FFoldMesh& M, const FInks& C, float T)
{
    constexpr float X = 280000.f;
    constexpr float Columns[] = {
        -2.8f, -1.2f, -.44f, -.21f, -.075f, .025f, .10f, .16f, .23f, .305f,
        .38f, .45f, .51f, .59f, .70f, .83f, 1.24f, 2.8f
    };
    constexpr float Rows[] = {
        -2.7f, -.08f, .0f, .045f, .09f, .14f, .19f, .24f, .29f, .34f, .39f, .46f, 2.7f
    };
    for (int32 J = 1; J < int32(UE_ARRAY_COUNT(Rows)); ++J)
    {
        const float Low = Rows[J - 1], High = Rows[J];
        FColor PrevLow = C.Sky(Columns[0], Low);
        FColor PrevHigh = C.Sky(Columns[0], High);
        for (int32 I = 1; I < int32(UE_ARRAY_COUNT(Columns)); ++I)
        {
            const float U = Columns[I];
            const float PrevU = Columns[I - 1];
            const FColor ThisLow = C.Sky(U, Low), ThisHigh = C.Sky(U, High);
            M.QuadC(Card(X, PrevU, Low), Card(X, U, Low), Card(X, U, High), Card(X, PrevU, High),
                    PrevLow, ThisLow, ThisHigh, PrevHigh);
            PrevLow = ThisLow;
            PrevHigh = ThisHigh;
        }
    }

    // A single luminous seal, intentionally off-axis so the player never
    // disappears into the brightest part of the composition.
    constexpr int32 Slices = 76;
    const FVector Centre = Card(235000.f, SunU, SunV);
    const FColor Core = Mix(C.SunTop, C.SunBase, .37f);
    FVector Previous = Card(235000.f, SunU + SunR, SunV);
    FColor LastColor = Mix(C.SunTop, C.SunBase, .5f);
    for (int32 I = 1; I <= Slices; ++I)
    {
        const float Angle = Circle * float(I) / float(Slices);
        const float S = FMath::Sin(Angle);
        const FVector P = Card(235000.f, SunU + SunR * FMath::Cos(Angle), SunV + SunR * .975f * S);
        const FColor Paint = Mix(C.SunTop, C.SunBase, .5f - S * .5f);
        M.TriC(Centre, Previous, P, Core, LastColor, Paint);
        Previous = P;
        LastColor = Paint;
    }
    const FColor HaloColor = Mix(C.CloudTop, C.Gold, .4f);
    Halo(M, .139f, -.51f, 3.62f, .00145f, HaloColor, 58);
    Halo(M, .158f, .33f, 1.85f, .0009f, C.CloudTop, 29);
    Halo(M, .158f, 2.04f, 2.88f, .0009f, C.CloudTop, 16);
    Star(M, 218000.f, SunU + .158f * FMath::Cos(1.942f), SunV + .154f * FMath::Sin(1.942f),
         .0075f, C.CloudTop);

    const float Night = Smooth((C.Phase - .24f) / 1.39f);
    for (int32 I = 0; I < 100; ++I)
    {
        if (I >= 11 && Night < .02f) break;
        const float U = Grain(159 + I) * 2.7f - 1.35f;
        const float V = .086f + Grain(732 + I) * .45f;
        if (FMath::Square(U - SunU) + FMath::Square(V - SunV) < .03f) continue;
        const float Twinkle = .76f + .24f * FMath::Sin(1.3f * T + 1.45f * float(I));
        const float Brightness = Twinkle * (I < 11 ? .84f : Night);
        const float R = (.0018f + .0007f * Night + .0032f * Grain(I + 66) + (I % 13 == 0 ? .0039f : 0.f)) * Twinkle;
        Star(M, 242000.f, U, V, R, Mix(C.Sky(U, V), I % 4 ? C.CloudTop : C.Gold, Brightness));
    }
}

// Long ruyi cloud banks. A flat lower edge against a scalloped upper edge
// reads like negative space cut into a print, even when projected very small.
static void Cloud(FFoldMesh& M, const FInks& C, float X, float U, float V, float W, float H, float Pale)
{
    constexpr float Arch[] = {
        0.f, .045f, .09f, .13f, .28f, .40f, .43f, .37f, .42f, .65f, .74f,
        .70f, .88f, .985f, 1.f, .93f, .74f, .46f, .50f, .46f, .31f,
        .28f, .20f, .14f, .12f, .05f, .0f
    };
    const FColor High = Mix(C.CloudTop, C.Sky(U, V + H), Pale);
    const FColor Low = Mix(C.CloudBase, C.Sky(U, V), Pale);
    FVector P = Card(X, U - W, V);
    FVector Q = P;
    for (int32 I = 1; I < int32(UE_ARRAY_COUNT(Arch)); ++I)
    {
        const float F = float(I) / float(UE_ARRAY_COUNT(Arch) - 1);
        const float S = U + W * (F * 2.f - 1.f);
        const FVector A = Card(X, S, V + H * Arch[I]);
        const FVector B = Card(X, S, V - H * .028f * FMath::Sin(F * 3.14159f));
        M.QuadC(P, A, B, Q, High, High, Low, Low);
        P = A;
        Q = B;
    }
    Stroke(M, X - 300.f, U - .35f * W, V + .06f * H, .80f * W, .031f * H, High);
    Stroke(M, X - 300.f, U + .47f * W, V - .16f * H, .74f * W, .043f * H, High);
    Stroke(M, X - 300.f, U - .21f * W, V - .28f * H, .22f * W, .022f * H, High);
}

static void DrawClouds(FFoldMesh& M, const FInks& C, float T, float D)
{
    const float Wind = .038f * FMath::Sin(T * .106f + D * .000019f);
    Cloud(M, C, 195000.f, -.91f + Wind, .185f, .395f, .087f, .18f);
    Cloud(M, C, 194000.f, -.136f + Wind, .221f, .128f, .015f, .52f);
    Cloud(M, C, 192000.f, .816f + Wind * .8f, .157f, .325f, .077f, .045f);
    Cloud(M, C, 191000.f, .444f - Wind * .46f, .083f, -.158f, .018f, .05f);
    Cloud(M, C, 189000.f, -.38f - Wind, .066f, .248f, .032f, .07f);
    Stroke(M, 188000.f, .168f + Wind * .7f, .119f, .092f, .0025f, C.CloudTop);
    Stroke(M, 188000.f, .126f + Wind * .7f, .112f, .092f, .0011f, C.CloudTop);
    Stroke(M, 188000.f, .465f - Wind, .139f, .057f, .0012f, C.CloudTop);
    Stroke(M, 188000.f, -.62f + Wind, .29f, .109f, .0013f, C.CloudTop);
}

struct FRidgePoint
{
    float U, V;
};

static void Ridge(FFoldMesh& M, const FInks& C, const FRidgePoint* Points, int32 Count,
                  float X, int32 Index, float Drift, FColor Wash)
{
    const FColor Haze = Mix(C.Mist, C.Horizon, .28f - .09f * float(Index));
    const FColor CatchLight = Mix(Wash, C.CloudTop, .29f);
    const FColor Shade = Mix(Wash, C.InkBlue, .14f);
    const float Base = (WaterZ - EyeZ - 200.f) / X;
    const int32 N = 114 + Index * 12;
    int32 Segment = 1;
    float LastU = Points[0].U + Drift;
    float LastV = Points[0].V;
    for (int32 I = 1; I <= N; ++I)
    {
        const int32 Key = I + Index * 144;
        const float Sample = (float(I) + .38f * (Grain(Key) - .5f)) / float(N);
        const float P = FMath::Lerp(Points[0].U, Points[Count - 1].U, Sample);
        while (Segment + 1 < Count && P > Points[Segment].U) ++Segment;
        const FRidgePoint& A = Points[Segment - 1];
        const FRidgePoint& B = Points[Segment];
        const float U = P + Drift;
        const float Height = FMath::Lerp(A.V, B.V, (P - A.U) / (B.U - A.U));
        const float Noise = (Grain(Key + 211) - .5f) * .023f + (Grain(Key + 185) - .5f) * .012f;
        const float V = FMath::Max(Base + .001f, Height + Noise);
        const bool Lit = (V - LastV) * (SunU - U) < 0.f;
        const FColor Edge = Lit ? Wash : Mix(Wash, Shade, Grain(Key + 9) * .66f);
        M.QuadC(Card(X, LastU, LastV), Card(X, U, V), Card(X, U, Base),
                Card(X, LastU, Base), Edge, Edge, Haze, Haze);
        // The thin chipped facets deliberately run across only the upper
        // third of a slope. Leave the valleys as an unbroken pool of mist.
        if (Lit && (V - Base) > .032f && (LastV - Base) > .032f)
        {
            const float Depth = (.13f + Grain(Key + 329) * .33f) * FMath::Min(LastV - Base, V - Base);
            const float Chisel = U < SunU ? -.005f : .005f;
            M.TriC(Card(X - 130.f, LastU, LastV), Card(X - 130.f, U, V),
                   Card(X - 130.f, (LastU + U) * .5f + Chisel, FMath::Min(LastV, V) - Depth),
                   Wash, CatchLight, Mix(Wash, Haze, .44f));
        }
        LastU = U;
        LastV = V;
    }
}

static void DrawRanges(FFoldMesh& M, const FInks& C, float D)
{
    // Silhouettes are composed, not sampled from random terrain. The dip near
    // the seal reveals its lower rim, and the high bookends frame the runway.
    static constexpr FRidgePoint Snow[] = {
        {-1.65f,.15f}, {-1.12f,.195f}, {-.976f,.11f}, {-.91f,.145f}, {-.79f,.242f},
        {-.68f,.118f}, {-.624f,.145f}, {-.48f,.054f}, {-.376f,.096f}, {-.26f,.035f},
        {-.171f,.06f}, {-.111f,.051f}, {-.041f,.081f}, {.024f,.034f}, {.109f,.055f},
        {.16f,.074f}, {.221f,.022f}, {.302f,.006f}, {.387f,.024f}, {.484f,.079f},
        {.53f,.063f}, {.579f,.129f}, {.656f,.082f}, {.74f,.155f}, {.83f,.195f},
        {.902f,.112f}, {1.06f,.249f}, {1.24f,.129f}, {1.65f,.2f}
    };
    static constexpr FRidgePoint Middle[] = {
        {-1.65f,.18f}, {-1.27f,.056f}, {-.997f,.162f}, {-.88f,.057f}, {-.8f,.075f},
        {-.705f,.053f}, {-.632f,.12f}, {-.581f,.135f}, {-.524f,.064f}, {-.419f,.034f},
        {-.293f,.007f}, {-.226f,.046f}, {-.10f,.006f}, {-.069f,.033f}, {.044f,.01f},
        {.119f,.021f}, {.212f,-.01f}, {.292f,.009f}, {.39f,.057f}, {.48f,.021f},
        {.589f,.074f}, {.63f,.129f}, {.714f,.037f}, {.83f,.092f}, {.985f,.056f},
        {1.09f,.206f}, {1.325f,.031f}, {1.65f,.10f}
    };
    static constexpr FRidgePoint Front[] = {
        {-1.65f,.075f}, {-1.175f,.12f}, {-1.f,.023f}, {-.943f,.092f}, {-.82f,.012f},
        {-.737f,.056f}, {-.609f,-.011f}, {-.48f,.012f}, {-.414f,.059f}, {-.32f,-.016f},
        {-.132f,-.035f}, {-.065f,.004f}, {.019f,-.033f}, {.121f,-.009f}, {.28f,-.04f},
        {.39f,.011f}, {.49f,-.018f}, {.58f,.023f}, {.73f,-.007f}, {.81f,.078f},
        {.9f,.059f}, {.955f,.136f}, {1.137f,-.012f}, {1.353f,.12f}, {1.65f,.08f}
    };
    Ridge(M, C, Snow, UE_ARRAY_COUNT(Snow), 163000.f, 0, .022f * FMath::Sin(D * .000018f),
          C.Tint(0x9CC4BD, 0xBA8DA8, 0x565572));
    Ridge(M, C, Middle, UE_ARRAY_COUNT(Middle), 118000.f, 1, -.037f * FMath::Sin(D * .000023f),
          C.Tint(0x66A6A8, 0x866B96, 0x323C5E));
    Ridge(M, C, Front, UE_ARRAY_COUNT(Front), 81500.f, 2, .059f * FMath::Sin(D * .000029f),
          C.Tint(0x468B8F, 0x5D527E, 0x1C324D));
    const float Breeze = .037f * FMath::Sin(D * .000035f);
    Cloud(M, C, 102000.f, -.74f + Breeze, .019f, .289f, .032f, .27f);
    Cloud(M, C, 100000.f, .679f - Breeze, .004f, -.266f, .031f, .2f);
    const FColor Rime = Mix(C.CloudTop, C.Mist, .29f);
    Stroke(M, 76300.f, -.403f + Breeze, -.008f, .214f, .003f, Rime);
    Stroke(M, 76200.f, -.293f + Breeze, -.016f, .138f, .001f, Rime);
    Stroke(M, 76400.f, .599f - Breeze, -.017f, .235f, .0024f, Rime);
}

static FColor WaterColor(const FInks& C, float X, float U)
{
    const float Fade = Smooth((X - 18000.f) / 78000.f);
    const FColor Base = Mix(Mix(C.Sea, C.Shallows, Smooth((X - 5350.f) / 31000.f)), C.Mist, Fade);
    const float Glint = Unit(1.f - FMath::Abs(U - SunU) * 4.1f);
    return Mix(Base, C.Glimmer, Glint * Glint * Glint * (.16f + .23f * Fade));
}

static void DrawSea(FFoldMesh& M, const FInks& C, float T, float D)
{
    constexpr float Depths[] = {200.f, 5600.f, 10700.f, 16200.f, 24100.f, 33800.f, 48400.f, 72000.f, 118000.f, 200000.f};
    constexpr float Angles[] = {-2.8f, -.82f, -.15f, .09f, .18f, .245f, SunU, .362f, .422f, .565f, .95f, 2.8f};
    for (int32 I = 1; I < int32(UE_ARRAY_COUNT(Depths)); ++I)
    {
        const float A = Depths[I - 1], B = Depths[I];
        for (int32 J = 1; J < int32(UE_ARRAY_COUNT(Angles)); ++J)
        {
            const float U = Angles[J - 1], V = Angles[J];
            M.QuadC(FVector(A, A * U, WaterZ), FVector(A, A * V, WaterZ),
                    FVector(B, B * V, WaterZ), FVector(B, B * U, WaterZ),
                    WaterColor(C, A, U), WaterColor(C, A, V), WaterColor(C, B, V), WaterColor(C, B, U));
        }
    }
    const FColor Foam = Mix(C.Mist, C.CloudTop, .21f);
    for (int32 I = 0; I < 193; ++I)
    {
        const float X = 4800.f + Loop(59000.f * Grain(I + 2111) - D * .92f, 59000.f);
        const bool SunTrail = I < 67;
        const float U = SunTrail ? SunU + (Grain(I + 101) - .5f) * .225f
                                 : (Grain(I + 201) - .5f) * 2.61f;
        const float Y = X * U + 65.f * FMath::Sin(T * .55f + I * .37f);
        const float Pulse = .62f + .38f * FMath::Sin(T * 1.78f + float(I) * 7.5f);
        const float W = (.005f + .039f * Grain(405 + I)) * X * (.71f + .29f * Pulse);
        const float L = X * (.0021f + Grain(I + 631) * .011f);
        const float Z = WaterZ + 16.f + float(I % 11) * 1.6f;
        const float Glint = SunTrail ? Unit(1.28f - 8.f * FMath::Abs(U - SunU)) : .32f;
        const float Fade = Smooth((63800.f - X) / 10000.f);
        const FColor Pigment = Mix(WaterColor(C, X, U), SunTrail ? C.Glimmer : Foam, Glint * Pulse * Fade);
        M.Quad(FVector(X, Y - W, Z), FVector(X + L, Y - .13f * W, Z),
               FVector(X + L * .21f, Y + W, Z), FVector(X - L, Y + W * .28f, Z), Pigment);
    }
}

// A local horizontal basis that keeps the distant architectural details
// legible as a peak passes the player on either side.
struct FTerrace
{
    FVector Base, Right, Toward;
    FTerrace(float X, float Y, float Z) : Base(X, Y, Z)
    {
        const float Length = FMath::Sqrt(X * X + Y * Y);
        Right = FVector(-Y / Length, X / Length, 0.f);
        Toward = FVector(-X / Length, -Y / Length, 0.f);
    }
    FVector At(float U, float H, float Depth = 0.f) const
    {
        return Base + U * Right + H * FVector::UpVector + Depth * Toward;
    }
};

static void Shrine(FFoldMesh& M, const FInks& C, const FTerrace& Site, int32 Tiers, float Radius, float Fog)
{
    const FColor Roof = Mix(C.InkBlue, C.Mist, Fog);
    const FColor Tiles = Mix(C.Jade, C.Mist, Fog);
    const FColor Wall = Mix(C.Red, C.Mist, Fog);
    const FColor Lit = Mix(C.Gold, C.Mist, Fog);
    const FColor Eave = Mix(Roof, Lit, .64f);
    const FColor Doors = Mix(Roof, Wall, .28f);
    float Z = 0.f;
    float W = Radius;
    for (int32 I = 0; I < Tiers; ++I)
    {
        auto At = [&Site, W, Z](float U, float V, float Depth)
        {
            return Site.At(U * W, Z + V * W, Depth * W);
        };
        M.QuadC(At(-.51f, -.035f, .01f), At(.51f, -.035f, .01f), At(.51f, .5f, .01f), At(-.51f, .5f, .01f),
                Wall, Wall, Doors, Doors);
        M.Quad(At(-.62f, .04f, .07f), At(.62f, .04f, .07f), At(.62f, .11f, .07f), At(-.62f, .11f, .07f), Roof);
        for (int32 J = -1; J <= 1; ++J)
        {
            const float U = J * .275f;
            M.Quad(At(U - .085f, .145f, .06f), At(U + .085f, .145f, .06f),
                   At(U + .085f, .37f, .06f), At(U - .085f, .37f, .06f), J ? Doors : Lit);
        }
        for (float Sign : {-1.f, 1.f})
        {
            // The dark underside and gold lip separate the upturned tiles
            // from the level above, even on a small screen.
            M.Quad(At(0.f, .36f, .105f), At(Sign * .72f, .39f, .105f),
                   At(Sign, .565f, .105f), At(0.f, .53f, .105f), Roof);
            M.QuadC(At(0.f, .505f, .11f), At(Sign * .73f, .485f, .11f), At(Sign * .37f, .663f, .11f),
                    At(0.f, .82f, .11f), Roof, Tiles, Roof, Tiles);
            M.Tri(At(Sign * .33f, .66f, .13f), At(Sign * .69f, .484f, .13f), At(Sign, .63f, .13f), Tiles);
            M.Quad(At(0.f, .468f, .17f), At(Sign * .71f, .45f, .17f), At(Sign * .72f, .486f, .17f),
                   At(0.f, .496f, .17f), Eave);
            M.Tri(At(Sign * .70f, .449f, .17f), At(Sign * .70f, .487f, .17f), At(Sign * 1.04f, .65f, .17f), Eave);
            M.Tri(At(Sign * .812f, .497f, .09f), At(Sign * .856f, .497f, .09f), At(Sign * .834f, .30f, .09f), Wall);
        }
        Z += .68f * W;
        W *= .825f;
    }
    M.Tri(Site.At(-.074f * W, Z), Site.At(.074f * W, Z), Site.At(0.f, Z + W * 1.28f), Roof);
    for (int32 I = 0; I < 4; ++I)
    {
        const float H = Z + W * (.31f + .16f * I);
        const float R = W * (.18f - I * .029f);
        M.Tri(Site.At(-R, H, 25.f), Site.At(R, H, 25.f), Site.At(0.f, H + .105f * W, 25.f), I == 0 ? Lit : Roof);
    }
}

static void Pine(FFoldMesh& M, const FTerrace& Site, float U, float Height, float Lean, FColor Dark, FColor Leaf)
{
    auto P = [&Site, U, Height, Lean](float Y, float Z)
    {
        return Site.At(U + Height * (Y + Lean * Z), Height * Z, 54.f + Z * 22.f);
    };
    M.Tri(P(-.053f, -.06f), P(.053f, -.06f), P(.016f, 1.f), Dark);
    for (int32 I = 0; I < 3; ++I)
    {
        const float H = .37f + float(I) * .251f;
        const float Sign = I % 2 ? -1.f : 1.f;
        const float W = .59f - float(I) * .104f;
        M.Tri(P(0.f, H - .15f), P(Sign * W * .76f, H), P(0.f, H - .055f), Dark);
        M.QuadC(P(-Sign * W * .32f, H), P(Sign * W, H - .042f), P(Sign * W * .75f, H + .12f),
                P(Sign * W * .14f, H + .186f), Dark, Dark, Leaf, Dark);
    }
}

static void Falls(FFoldMesh& M, const FInks& C, const FTerrace& Site, float Radius, float Length, float Fog, float T)
{
    const FColor Edge = Mix(C.CloudTop, C.Mist, .13f + Fog * .71f);
    const FColor Stream = Mix(C.Mist, C.Jade, .28f);
    const FColor Foam = Mix(C.CloudTop, C.Mist, .37f);
    const float R = Radius;
    const float Wave = FMath::Sin(T * 1.7f + float(Site.Base.Y) * .01f);
    auto At = [&Site, R, Length, Wave](float U, float V)
    {
        const float Lip = Unit(V * 26.f);
        return Site.At(R * (U + .135f + V * V * .032f * Wave), 9.f - Length * V, R * (.49f + .49f * Lip + .37f * V));
    };
    M.QuadC(At(-.136f, 0.f), At(.108f, 0.f), At(.096f, .046f), At(-.123f, .046f), Edge, Foam, Stream, Edge);
    M.QuadC(At(-.123f, .046f), At(.096f, .046f), At(.086f, .19f), At(-.109f, .19f), Edge, Stream, Stream, Edge);
    M.QuadC(At(-.109f, .19f), At(.086f, .19f), At(.109f, 1.f), At(-.144f, 1.f), Edge, Stream, Foam, C.Mist);
    M.QuadC(At(.145f, .02f), At(.192f, .02f), At(.19f, 1.f), At(.14f, 1.f), Edge, Stream, Foam, Stream);
    M.Tri(At(-.185f, .054f), At(-.156f, .054f), At(-.191f, .88f), Foam);
    for (int32 I = 0; I < 4; ++I)
    {
        const float Flow = Loop(T * .57f + float(I) * .25f, .78f) + .19f;
        const float Y = I % 2 ? -.039f : .047f;
        const FVector Shift = Site.Toward * 25.f;
        M.Tri(At(Y - .014f, Flow - .118f) + Shift, At(Y + .01f, Flow) + Shift, At(Y - .022f, Flow) + Shift, Foam);
    }
    const FVector Origin = At(0.f, 1.f) + FVector::UpVector * 34.f;
    M.Quad(Origin - Site.Right * (.54f * R), Origin + Site.Toward * (.22f * R),
           Origin + Site.Right * (.49f * R), Origin - Site.Toward * (.24f * R), Foam);
}


static void Buttress(FFoldMesh& M, const FTerrace& Site, float R, float H,
                      float Side, float Distance, int32 Seed, FColor InkFace, FColor Light, FColor Root)
{
    const float Width = R * (.209f + Grain(Seed) * .27f);
    const float Rise = H * (.26f + Grain(Seed + 19) * .57f);
    const float Tilt = .82f * (Grain(Seed + 28) - .5f);
    auto At = [&Site, R, H, Side, Distance, Width, Rise, Tilt](float U, float V, float Z)
    {
        return Site.At(Side * R + Width * (U + Tilt * V), -H + Rise * V, Distance * R + Z * Width);
    };
    const FVector A = At(-1.25f, -.01f, 0.f);
    const FVector B = At(.09f, -.01f, .67f);
    const FVector D = At(1.28f, -.01f, 0.f);
    const FVector E = At(-.72f, .51f, .1f);
    const FVector F = At(-.19f, .559f, .73f);
    const FVector G = At(.643f, .431f, .19f);
    const FVector J = At(-.614f, .92f, .03f);
    const FVector K = At(.008f, 1.f, .35f);
    const FVector L = At(.45f, .813f, .16f);
    const FColor Pale = Mix(Light, Root, .38f);
    const FColor Dark = Mix(InkFace, Light, .34f);
    M.QuadC(A, B, F, E, Root, Pale, Light, Dark);
    M.QuadC(B, D, G, F, Light, Root, Dark, InkFace);
    M.QuadC(E, F, K, J, Light, Dark, Light, Pale);
    M.QuadC(F, G, L, K, InkFace, Dark, Light, Dark);
    M.TriC(J, K, L, Light, Pale, Light);
    M.TriC(E, F, At(-.488f, .181f, .69f), InkFace, Dark, Light);
    M.TriC(K, L, At(.338f, .342f, .694f), InkFace, Light, Light);
}

static void Shore(FFoldMesh& M, const FInks& C, const FTerrace& Site, float Radius,
                  float Height, FColor InkFace, float T)
{
    const float X = FMath::Max(1000.f, float(Site.Base.X));
    const float U = float(Site.Base.Y) / X;
    const FColor Water = WaterColor(C, X, U);
    const FColor Deep = Mix(Water, InkFace, .69f);
    const FColor Line = Mix(Water, C.Mist, .51f);
    const FVector Centre = Site.At(0.f, -Height + 6.f, Radius * .74f);
    FVector Last = Centre + Site.Toward * (2.13f * Radius);
    float EdgeX = FMath::Max(1000.f, float(Last.X));
    FColor LastWater = WaterColor(C, EdgeX, float(Last.Y) / EdgeX);
    for (int32 I = 1; I <= 14; ++I)
    {
        const float A = Circle * float(I) / 14.f;
        const FVector Next = Centre + Radius * (Site.Toward * (2.13f * FMath::Cos(A))
                                      + Site.Right * (1.62f * FMath::Sin(A)));
        EdgeX = FMath::Max(1000.f, float(Next.X));
        const FColor NextWater = WaterColor(C, EdgeX, float(Next.Y) / EdgeX);
        M.TriC(Centre, Last, Next, Deep, LastWater, NextWater);
        LastWater = NextWater;
        Last = Next;
    }
    for (int32 I = 0; I < 9; ++I)
    {
        const float Side = I % 2 ? 1.f : -1.f;
        const float S = Side * (.32f + 1.16f * Grain(I + 473));
        const float D = .73f + .179f * I + .047f * FMath::Sin(T * 1.3f + I);
        const float W = .185f + Grain(I + 443) * .307f;
        const float H = -Height + 62.f + float(I);
        M.Quad(Site.At((S - W) * Radius, H, D * Radius), Site.At((S + .04f) * Radius, H, (D + .047f) * Radius),
               Site.At((S + W) * Radius, H, D * Radius), Site.At((S - .153f) * Radius, H, (D - .025f) * Radius),
               I % 3 ? Line : Deep);
    }
}

struct FCrag
{
    float Start, Y, Radius, Height;
    int32 Tiers;
    bool Waterfall;
};

static void DrawCrags(FFoldMesh& M, const FInks& C, float T, float D)
{
    static constexpr FCrag Peaks[] = {
        {13200.f, 13200.f, 2270.f, 810.f, 0, false},
        {18800.f, -15700.f, 2460.f, 1670.f, 3, true},
        {28400.f, 18400.f, 3520.f, 1520.f, 4, true},
        {35500.f, -17100.f, 3620.f, 590.f, 0, true},
        {43500.f, 39900.f, 4690.f, 5630.f, 0, false},
        {52300.f, -39600.f, 4410.f, 4800.f, 3, false},
        {62100.f, 24600.f, 3520.f, -410.f, 0, false},
        {71800.f, -23600.f, 3830.f, 930.f, 4, true},
        {82300.f, 21900.f, 3170.f, 2300.f, 2, true},
        {91100.f, -14100.f, 2580.f, 1520.f, 0, false},
        {102400.f, 17500.f, 2880.f, 2170.f, 3, false},
        {112000.f, -24700.f, 4120.f, 1150.f, 0, true},
        {120300.f, 32400.f, 5290.f, 4390.f, 0, true},
        {126900.f, -21000.f, 3740.f, 2780.f, 4, true}
    };
    int32 Seed = 204;
    for (const FCrag& Peak : Peaks)
    {
        Seed += 53;
        const float X = Loop(Peak.Start - D * .88f, 132000.f);
        const float Y = Peak.Y;
        if (X > 78400.f || X + 2.2f * Peak.Radius < FMath::Abs(Y) * .57f) continue;
        const float Rise = Smooth((78400.f - X) / 17400.f);
        const float Radius = Peak.Radius * FMath::Sqrt(Rise);
        if (Radius < 20.f) continue;
        const float Height = (Peak.Height - WaterZ) * Rise;
        const FTerrace Site(X, Y, WaterZ + Height);
        const float Fog = .045f + .82f * Smooth((X - 11600.f) / 62000.f);
        const FColor InkFace = Mix(C.InkBlue, C.Mist, Fog);
        const FColor LightFace = Mix(C.Jade, C.Mist, Fog);
        const FColor Root = Mix(LightFace, C.Mist, .44f);
        const FColor Cap = Mix(LightFace, C.CloudTop, .18f);

        constexpr int32 Sides = 9;
        constexpr float SectionH[] = {-1.013f, -.769f, -.53f, -.28f, -.087f, 0.f};
        constexpr float SectionR[][6] = {
            {1.29f, 1.15f, .98f, .91f, .778f, .74f},
            {1.07f, .952f, .98f, .751f, .693f, .67f},
            {1.03f, .94f, .855f, .674f, .813f, .739f},
            {1.25f, 1.08f, .945f, .861f, .821f, .718f}
        };
        FVector Stone[6][Sides];
        for (int32 I = 0; I < Sides; ++I)
        {
            const float A = Circle * float(I) / float(Sides);
            const float W = .792f + Grain(Seed + I) * .333f;
            for (int32 J = 0; J < 6; ++J)
            {
                const float Chisel = (Grain(Seed + I + J * 17) - .5f) * .198f;
                const float R = Radius * W * (SectionR[Seed % 4][J] + Chisel);
                const float Split = (J == 0 || J == 5) ? 0.f : .127f * (Grain(Seed + I * 7 + J) - .5f);
                const float Lean = SectionH[J] * .421f * (Seed % 2 ? 1.f : -1.f);
                Stone[J][I] = Site.At(FMath::Sin(A) * R + Radius * Lean, (SectionH[J] + Split) * Height, FMath::Cos(A) * R);
            }
        }
        for (int32 I = 0; I < Sides; ++I)
        {
            const int32 K = (I + 1) % Sides;
            const float Incidence = FMath::Sin(Circle * (float(I) + .5f) / float(Sides)) * (Y > 0.f ? -1.f : 1.f);
            const FColor Side = Mix(InkFace, LightFace, Unit(.35f + .42f * Incidence + .26f * Grain(Seed - I)));
            const FColor Band[] = {Root, Mix(Side, Root, .22f), Side, Mix(Side, LightFace, .29f), InkFace, LightFace};
            for (int32 J = 0; J < 5; ++J)
            {
                M.QuadC(Stone[J][I], Stone[J][K], Stone[J + 1][K], Stone[J + 1][I],
                        Band[J], Band[J], Band[J + 1], Band[J + 1]);
            }
            M.TriC(Stone[5][I], Stone[5][K], Site.Base, LightFace, Cap, Cap);
            if (I < 2 || I >= 7)
            {
                const FVector Edge = Stone[2][K] - Stone[2][I];
                const FVector Offset = Site.Toward * 19.f;
                M.TriC(Stone[2][I] + Offset, Stone[2][I] + .165f * Edge + Offset, Stone[1][I] + Offset,
                       LightFace, Side, Root);
            }
        }
        Shore(M, C, Site, Radius, Height, InkFace, T);
        for (int32 I = 0; I < 4; ++I)
        {
            const float Sign = I % 2 ? 1.f : -1.f;
            const float S = Sign * ((I < 2 ? .81f : .477f) + .211f * Grain(Seed + 41 + I));
            const float NearEdge = (I < 2 ? .156f : .768f) + .216f * Grain(Seed + 19 + I);
            Buttress(M, Site, Radius, Height, S, NearEdge, Seed + I * 17, InkFace, LightFace, Root);
        }
        if (Peak.Waterfall) Falls(M, C, Site, Radius, Height, Fog, T);
        if (Peak.Tiers) Shrine(M, C, Site, Peak.Tiers, Radius * .44f, Fog);
        Pine(M, Site, Radius * -.57f, Radius * .32f, -.32f, InkFace, LightFace);
        Pine(M, Site, Radius * .52f, Radius * .47f, .2f, InkFace, LightFace);
        if (!Peak.Tiers)
        {
            Pine(M, Site, Radius * -.15f, Radius * .52f, -.11f, InkFace, LightFace);
            Pine(M, Site, Radius * .18f, Radius * .28f, .31f, InkFace, LightFace);
        }
    }
}

// The sky swimmer. A fluked, articulated body with a separate jaw, baleen
// grooves, pectoral fins, eye and long streamers. Its spine undulates from the
// head back to the tail, with the flukes following the tangent at the peduncle.
struct FSection
{
    float S, Width, Top, Bottom;
};

static constexpr FSection Body[] = {
    {0.f,    .003f, .013f,  .005f},
    {.007f,  .032f, .031f, -.014f},
    {.026f,  .054f, .044f, -.037f},
    {.062f,  .067f, .054f, -.061f},
    {.115f,  .078f, .061f, -.078f},
    {.184f,  .085f, .073f, -.089f},
    {.245f,  .094f, .085f, -.094f},
    {.312f,  .096f, .091f, -.094f},
    {.388f,  .089f, .089f, -.086f},
    {.469f,  .077f, .079f, -.074f},
    {.541f,  .065f, .064f, -.061f},
    {.608f,  .053f, .053f, -.049f},
    {.673f,  .043f, .044f, -.038f},
    {.741f,  .032f, .031f, -.030f},
    {.804f,  .023f, .023f, -.023f},
    {.864f,  .017f, .017f, -.017f},
    {.914f,  .013f, .013f, -.013f},
    {.942f,  .003f, .003f, -.003f}
};

struct FSwimmer
{
    FVector Origin, Head, Cheek;
    float Size, T;

    FSwimmer(float X, float U, float V, float Length, float Time, float Direction)
        : Size(Length), T(Time)
    {
        const FTerrace Basis(X, U * X, EyeZ + V * X);
        Origin = Basis.Base;
        const float Yaw = .15f + .085f * FMath::Sin(.21f * Time);
        Head = Basis.Right * (FMath::Cos(Yaw) * Direction) + Basis.Toward * FMath::Sin(Yaw);
        Cheek = Basis.Toward * FMath::Cos(Yaw) - Basis.Right * (FMath::Sin(Yaw) * Direction);
    }
    FVector Spine(float S) const
    {
        const float Rise = .038f * (.48f - S) + .12f * S * S * S * FMath::Sin(T * 1.14f - S * 4.1f);
        const float Sway = .039f * S * S * FMath::Cos(T * .72f - S * 4.8f);
        return Origin + Size * (Head * (.47f - S) + Cheek * Sway + FVector::UpVector * Rise);
    }
    FVector At(float S, float W, float H) const
    {
        return Spine(S) + Size * (Cheek * W + FVector::UpVector * H);
    }
    FVector Skin(int32 I, float Angle, float Lift = 0.f) const
    {
        const FSection& Slice = Body[I];
        return At(Slice.S, Slice.Width * FMath::Cos(Angle) + Lift,
                  .5f * ((Slice.Top + Slice.Bottom) + (Slice.Top - Slice.Bottom) * FMath::Sin(Angle)));
    }
};

static void Streamer(FFoldMesh& M, const FSwimmer& W, const FVector& Base, float Length,
                     float Drift, float Phase, FColor Start, FColor End)
{
    FVector Upper = Base, Lower = Base;
    FColor Last = Start;
    for (int32 I = 1; I <= 17; ++I)
    {
        const float P = float(I) / 17.f;
        const float Wave = FMath::Sin(.96f * W.T - P * 5.25f + Phase);
        const FVector Centre = Base + W.Size * (W.Head * (-Length * P)
            + FVector::UpVector * (P * Drift + .029f * P * Wave) + W.Cheek * (.027f * P * Wave));
        const FVector Offset = FVector::UpVector * (W.Size * (.00079f + .0046f * (1.f - P)));
        const FColor Dye = Mix(Start, End, P);
        M.QuadC(Upper, Centre + Offset, Centre - Offset, Lower, Last, Dye, Dye, Last);
        Upper = Centre + Offset;
        Lower = Centre - Offset;
        Last = Dye;
    }
}

static void Flukes(FFoldMesh& M, const FInks& C, const FSwimmer& W, FColor Back, FColor Rim, FColor Ivory)
{
    const FVector Root = W.Spine(.905f);
    const FVector Tail = (W.Spine(.926f) - W.Spine(.887f)).GetSafeNormal();
    const float Bank = .87f + .29f * FMath::Sin(W.T * .86f - 3.7f);
    const FVector Lateral = W.Cheek * FMath::Cos(Bank) + FVector::UpVector * FMath::Sin(Bank);
    // Each pair gives forward and rear distances along the moving tail.
    constexpr float Chord[][2] = {
        {-.022f,.065f}, {-.009f,.083f}, {.004f,.092f}, {.013f,.096f}, {.026f,.101f},
        {.042f,.11f}, {.061f,.123f}, {.088f,.139f}, {.124f,.153f}, {.162f,.163f}
    };
    for (float Sign : {-1.f, 1.f})
    {
        FVector Fwd = Root, Mid = Root, Aft = Root;
        for (int32 I = 0; I < int32(UE_ARRAY_COUNT(Chord)); ++I)
        {
            const float P = float(I) / float(UE_ARRAY_COUNT(Chord) - 1);
            const FVector Axis = Root + W.Size * (.149f * P * Sign * Lateral
                + .013f * P * P * FMath::Sin(W.T - P * 2.f) * FVector::UpVector);
            const FVector A = Axis + Tail * (W.Size * Chord[I][0]);
            const FVector B = Axis + Tail * (W.Size * Chord[I][1]);
            const FVector Centre = A + (B - A) * .80f + W.Cheek * (.008f * W.Size * (1.f - P));
            if (I > 0)
            {
                M.QuadC(Fwd, A, Centre, Mid, Rim, Rim, Back, Back);
                M.QuadC(Mid, Centre, B, Aft, Back, Back, Ivory, Ivory);
            }
            Fwd = A;
            Mid = Centre;
            Aft = B;
        }
        Streamer(M, W, Aft, Sign < 0.f ? .146f : .219f, -.042f * Sign, Sign * 2.f, C.Gold, Ivory);
    }
}

static void Flipper(FFoldMesh& M, const FInks& C, const FSwimmer& W, float Sign,
                    FColor Back, FColor Rim, FColor Ivory)
{
    FVector Lead = W.Origin, RidgeLine = W.Origin, End = W.Origin;
    const float Beat = FMath::Sin(W.T * .95f + Sign * .86f);
    for (int32 I = 0; I <= 13; ++I)
    {
        const float P = float(I) / 13.f;
        const float S = .274f + P * (Sign > 0.f ? .357f : .125f);
        const float Span = .057f + P * (.161f + .032f * Beat);
        const float Level = -.018f - .212f * P + .093f * P * P + (.042f * Beat - .021f * Sign) * P;
        const FVector Core = W.At(S, Sign * Span, Level);
        const float Width = (.035f - .017f * P) * FMath::Sqrt(Unit(1.f - FMath::Square(2.f * P - 1.f)));
        const FVector Cross = (W.Head * .47f - FVector::UpVector * .87f) * (W.Size * Width);
        const FVector A = Core + Cross, B = Core - Cross;
        const FVector Crest = Core + .48f * Cross + W.Cheek * (.35f * Width * W.Size);
        if (I > 0)
        {
            M.QuadC(Lead, A, Crest, RidgeLine, Ivory, Ivory, Rim, Rim);
            M.QuadC(RidgeLine, Crest, B, End, Rim, Rim, Back, Back);
        }
        Lead = A;
        RidgeLine = Crest;
        End = B;
    }
    if (Sign > 0.f) Streamer(M, W, End, .235f, .021f, 1.8f, C.Red, C.Gold);
}

static void Eye(FFoldMesh& M, const FSwimmer& W, const FVector& Origin, float Radius,
                FColor Iris, FColor Pupil)
{
    FVector Last = Origin + W.Head * Radius;
    for (int32 I = 1; I <= 18; ++I)
    {
        const float A = Circle * float(I) / 18.f;
        const FVector Next = Origin + Radius * (W.Head * FMath::Cos(A) + FVector::UpVector * FMath::Sin(A));
        M.TriC(Origin, Last, Next, Pupil, Iris, Iris);
        Last = Next;
    }
}

static void DrawWhale(FFoldMesh& M, const FInks& C, float T, float D, float Portrait)
{
    // Let the swimmer cross the sun in each passage, then turn off-camera.
    // Only the run advances the crossing, so the title view never loses it.
    const float Path = Loop(1.29f + D * .0000177f, 6.8f);
    const float Direction = Path < 3.4f ? 1.f : -1.f;
    const float U = FMath::Lerp((Path < 3.4f ? Path - 1.7f : 5.1f - Path),.060f,Portrait) + .021f * FMath::Sin(T * .217f);
    if (FMath::Abs(U) > 1.68f) return;
    const float V = .142f + Portrait*.065f + .013f * FMath::Sin(T * .37f) - .012f * FMath::Sin(D * .000098f);
    const float X = 65200.f + 2250.f * FMath::Sin(.18f * T + .00007f * D);
    const FSwimmer W(X, U, V, X * (.513f - .172f * Portrait + .029f * FMath::Sin(D * .000046f)), T, Direction);
    const FColor Back = C.Tint(0x11384D, 0x2E2856, 0x071A36);
    const FColor Side = C.Tint(0x205F73, 0x554576, 0x164465);
    const FColor Light = C.Tint(0x3E9298, 0x876A9C, 0x2A7388);
    const FColor Rim = C.Tint(0xAACFBB, 0xFFBA9F, 0xEFA951);
    const FColor Ivory = C.Tint(0xFFE7B5, 0xFFE0B2, 0xFFDA8A);
    const FColor Throat = Mix(Side, Ivory, .65f);
    const FColor Pleat = Mix(Side, Ivory, .34f);
    const FColor Skin[] = {Side, Side, Light, Light, Rim, Light, Side, Back, Back,
                           Back, Back, Side, Light, Side, Back, Back, Side};
    constexpr int32 Sides = 16;
    constexpr int32 Rings = UE_ARRAY_COUNT(Body);
    FVector Tube[Rings][Sides];
    for (int32 I = 0; I < Rings; ++I)
    {
        for (int32 J = 0; J < Sides; ++J)
        {
            Tube[I][J] = W.Skin(I, Circle * float(J) / float(Sides));
        }
    }
    for (int32 I = 1; I < Rings; ++I)
    {
        const float A = Smooth((Body[I - 1].S - .39f) / .29f), B = Smooth((Body[I].S - .39f) / .29f);
        for (int32 J = 0; J < Sides; ++J)
        {
            const int32 K = (J + 1) % Sides;
            const bool Belly = J >= 9 && J <= 14;
            const FColor Top = Belly ? (J == 9 || J == 13 ? Throat : Ivory) : Skin[J];
            const FColor Bottom = Belly ? (J == 9 || J == 13 ? Ivory : Throat) : Skin[J + 1];
            M.QuadC(Tube[I - 1][J], Tube[I][J], Tube[I][K], Tube[I - 1][K],
                    Mix(Top, Skin[J], A), Mix(Top, Skin[J], B), Mix(Bottom, Skin[J + 1], B), Mix(Bottom, Skin[J + 1], A));
        }
    }

    // Long pleats sweeping back from the lower lip.
    for (int32 J = 0; J < 5; ++J)
    {
        const float Angle = -.486f - .182f * J;
        for (int32 I = 2; I <= 10; ++I)
        {
            const float Width = .028f + .006f * J;
            M.Quad(W.Skin(I - 1, Angle, .003f), W.Skin(I, Angle, .003f),
                   W.Skin(I, Angle - Width, .003f), W.Skin(I - 1, Angle - Width, .003f), Pleat);
        }
    }
    for (int32 I = 1; I <= 7; ++I)
    {
        M.Quad(W.Skin(I - 1, -.393f, .003f), W.Skin(I, -.393f, .003f),
               W.Skin(I, -.454f, .003f), W.Skin(I - 1, -.454f, .003f), C.Gold);
    }
    // A thin glowing seam along the back, and pairs of little star markings.
    for (int32 I = 1; I < Rings; ++I)
    {
        M.Quad(W.Skin(I - 1, 1.39f, .005f), W.Skin(I, 1.39f, .005f),
               W.Skin(I, 1.566f, .005f), W.Skin(I - 1, 1.566f, .005f), Ivory);
    }
    for (int32 I = 3; I < 15; ++I)
    {
        const float Theta = .16f + .26f * FMath::Sin(I * 1.61f);
        const FVector P = W.Skin(I, Theta, .005f);
        const float R = W.Size * (.003f + .0027f * Grain(923 + I));
        M.Quad(P - W.Head * (R * 1.7f), P - FVector::UpVector * R, P + W.Head * (R * 1.7f),
               P + FVector::UpVector * R, I % 3 ? Rim : C.Gold);
        if (I % 2)
        {
            const FVector Q = W.Skin(I, Theta + .29f, .004f);
            M.Tri(Q - W.Head * R, Q + W.Head * R, Q + FVector::UpVector * R, C.Gold);
        }
    }
    const FVector Pupil = W.Skin(5, -.016f, .007f);
    Eye(M, W, Pupil, .0138f * W.Size, Back, Back);
    Eye(M, W, Pupil + W.Cheek * (.0016f * W.Size), .0094f * W.Size, C.Gold, C.Red);
    Eye(M, W, Pupil + W.Cheek * (.0032f * W.Size) + W.Head * (.002f * W.Size), .0047f * W.Size, Back, Back);

    const FVector Dorsal = W.At(.714f, 0.f, .075f);
    M.QuadC(W.At(.568f, 0.f, .045f), W.At(.646f, 0.f, .068f), Dorsal, W.At(.668f, 0.f, .033f),
            Side, Light, Rim, Back);
    Flukes(M, C, W, Back, Light, Ivory);
    Flipper(M, C, W, -1.f, Back, Side, Throat);
    Flipper(M, C, W, 1.f, Back, Light, Ivory);
}

static void Swifts(FFoldMesh& M, const FInks& C, float T, float D)
{
    for (int32 Group = 0; Group < 2; ++Group)
    {
        const float Centre = Group == 0 ? .513f - .124f * FMath::Sin(T * .094f + D * .000062f)
                                        : -.478f + .312f * FMath::Sin(T * .112f + D * .000053f);
        const float Height = Group == 0 ? .179f : .085f;
        const FColor Feather = Group == 0 ? Mix(C.InkBlue, C.Mist, .19f) : C.InkBlue;
        for (int32 I = 0; I < (Group ? 7 : 11); ++I)
        {
            const int32 Key = Group * 41 + I;
            const float Flap = FMath::Sin(T * (3.2f + Grain(Key) * 1.3f) + Key * 1.7f);
            const float U = Centre + (.023f + .003f * Grain(Key + 21)) * (float(I) - 4.f);
            const float V = Height + .009f * FMath::Abs(I - 4.f) + .015f * (Grain(Key + 18) - .5f)
                          + .018f * FMath::Sin(T * .65f + Key * .37f);
            const float X = (Group == 0 ? 53100.f : 47100.f) + Grain(Key + 45) * 2900.f;
            const float R = (.005f + .0073f * Grain(Key + 442)) * (Group ? 1.41f : 1.f);
            const FVector Root = Card(X, U, V);
            for (float Sign : {-1.f, 1.f})
            {
                const FVector Joint = Card(X, U + Sign * .47f * R, V + (.28f + Flap * .38f) * R);
                const FVector Inside = Card(X, U + Sign * .25f * R, V + (.043f + Flap * .19f) * R);
                const FVector Tip = Card(X, U + Sign * R, V + (.18f + Flap * .8f) * R);
                M.Tri(Root, Joint, Inside, Feather);
                M.Tri(Inside, Joint, Tip, Feather);
            }
        }
    }
}
}

void DrawFoldVista(FFoldMesh& Mesh, float Time, float DistanceCm, float Palette, float Portrait, bool Whale)
{
    using namespace FoldVistaArt;
    const FInks Colors(Palette);
    DrawSky(Mesh, Colors, Time);
    DrawClouds(Mesh, Colors, Time, DistanceCm);
    DrawRanges(Mesh, Colors, DistanceCm);
    DrawSea(Mesh, Colors, Time, DistanceCm);
    DrawCrags(Mesh, Colors, Time, DistanceCm);
    if(Whale)DrawWhale(Mesh, Colors, Time, DistanceCm, Portrait);
    Swifts(Mesh, Colors, Time, DistanceCm);
}
