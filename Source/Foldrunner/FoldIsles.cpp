#include "FoldIsles.h"
#include "FoldMesh.h"

// Three short encounters on the outer edges of the course. Their movement
// comes from distance, so rewinding a jump also restores the parade.
namespace FoldIslesArt
{
using Fold::Ink;
using Fold::Mix;

constexpr float Turn = 6.28318530718f;
constexpr float Passage = 265000.f;

static float Unit(float X) { return FMath::Clamp(X, 0.f, 1.f); }
static float Ease(float X)
{
    const float T = Unit(X);
    return T * T * (3.f - 2.f * T);
}

static float Loop(float X, float Period)
{
    const float D = FMath::Fmod(X, Period);
    return D < 0.f ? D + Period : D;
}

// Pick a side once for a whole encounter. The swimmer's centre follows this
// triangle wave in FoldVista. Do not switch sides in the middle of a pass.
static float EmptySky(float Travel)
{
    const float P = Loop(1.29f + Travel * .0000177f, 6.8f);
    const float Whale = P < 3.4f ? P - 1.7f : 5.1f - P;
    return Whale < 0.f ? 1.f : -1.f;
}

static float Grain(int32 N)
{
    uint32 H = uint32(N) * 0x9E3779B1u;
    H ^= H >> 16;
    H *= 0x7FEB352Du;
    H ^= H >> 15;
    return float(H & 65535u) * (1.f / 65535.f);
}

struct FWash
{
    FColor Black, Wine, Red, Vermilion, Gold, Light, Milk, Jade, Blue, Glaze;

    explicit FWash(float Palette, float Fog)
    {
        const float Night = Unit(Palette - 1.f);
        const FColor Air = Mix(Ink(0xCBA8B6), Ink(0x475775), Night);
        Black = Mix(Ink(0x15213A), Air, Fog);
        Wine = Mix(Ink(0x682238), Air, Fog);
        Red = Mix(Ink(0xC63830), Air, Fog);
        Vermilion = Mix(Ink(0xFF6543), Air, Fog * .73f);
        Gold = Mix(Ink(0xFFB441), Air, Fog * .46f);
        Light = Mix(Ink(0xFFF3A8), Air, Fog * .31f);
        Milk = Mix(Ink(0xFFF6D5), Air, Fog);
        Jade = Mix(Ink(0x65DBC3), Air, Fog * .54f);
        Blue = Mix(Ink(0x24546B), Air, Fog);
        Glaze = Mix(Ink(0x087F84), Air, Fog);
    }
};

// Local A runs along the hull. Positive B is its camera-facing broadside.
// Rotation out of the view plane reveals the deck, hull and backs of rings.
struct FStage
{
    FVector O, A, B, Z;
    float K;

    FStage(float X, float Y, float Height, float Scale, float Side, float Yaw, float Pitch) : K(Scale)
    {
        const float Length = FMath::Sqrt(X * X + Y * Y);
        const FVector Lateral = FVector(-Y / Length, X / Length, 0.f) * (-Side);
        const FVector Toward(-X / Length, -Y / Length, 0.f);
        const FVector Flat = Lateral * FMath::Cos(Yaw) + Toward * FMath::Sin(Yaw);
        O = FVector(X, Y, Height);
        A = Flat * FMath::Cos(Pitch) + FVector::UpVector * FMath::Sin(Pitch);
        B = Toward * FMath::Cos(Yaw) - Lateral * FMath::Sin(Yaw);
        Z = FVector::UpVector * FMath::Cos(Pitch) - Flat * FMath::Sin(Pitch);
    }

    FVector P(float Along, float Across, float Up) const
    {
        return O + K * (A * Along + B * Across + Z * Up);
    }
};

static void Stroke(FFoldMesh& M, const FVector& A, const FVector& B, const FVector& Half, FColor Dye)
{
    M.Quad(A - Half, A + Half, B + Half, B - Half, Dye);
}

static void Pennon(FFoldMesh& M, const FStage& S, float X, float H, float Width, float T, FColor Edge, FColor Tip)
{
    FVector Upper = S.P(X, 0.f, H);
    FVector Lower = S.P(X, 0.f, H - Width * .153f);
    for (int32 I = 1; I <= 7; ++I)
    {
        const float F = I / 7.f;
        const float Wave = T * 4.08f - 6.4f * F;
        const float Drop = F * Width * (.08f * FMath::Sin(Wave) - .136f);
        const FVector High = S.P(X - Width * F, 97.f * F * FMath::Cos(Wave), H + Drop);
        const FVector Low = High - S.Z * (S.K * Width * .153f * (1.f - F * F));
        M.QuadC(Upper, High, Low, Lower, Edge, Edge, Tip, Tip);
        Upper = High;
        Lower = Low;
    }
}

// Radial battens stretch the silk into the scalloped silhouette of a junk.
// All three vessels have their own yaw, mast motion, altitude and speed.
static void Canvas(FFoldMesh& M, const FStage& S, const FWash& C, float T, float X, float W, float H,
                   bool Main, bool Rich)
{
    const float Billow = .175f + .031f * FMath::Sin(2.67f * T);
    auto Cloth = [&S, X, W, H, Billow](float U, float V, float Depth)
    {
        const float Arch = FMath::Sin(3.14159265f * V);
        const float Span = .913f + .244f * Arch - .447f * V * V;
        const float A = X + W * (U * Span - .138f * Arch + .051f * V);
        const float B = W * (.045f + Billow * (1.f - U * U * 4.f)) + Depth;
        return S.P(A, B, 271.f + H * (V - U * (.076f + .094f * V)));
    };
    const FVector Tape = S.Z * (S.K * 10.f);
    const FColor Bright = Main ? C.Milk : C.Vermilion;
    const FColor Shadow = Main ? Mix(C.Gold, C.Milk, .32f) : C.Red;
    const FColor Batten = Main ? C.Red : C.Wine;
    const int32 Bands = Rich ? 6 : 4;
    const int32 Cuts = Rich ? 4 : 2;
    for (int32 I = 0; I < Bands; ++I)
    {
        const float A = float(I) / float(Bands);
        const float B = float(I + 1) / float(Bands);
        for (int32 J = 0; J < Cuts; ++J)
        {
            const float U = float(J) / float(Cuts) - .5f;
            const float V = float(J + 1) / float(Cuts) - .5f;
            const FColor Fold = J < Cuts / 2 ? Bright : Shadow;
            M.QuadC(Cloth(U, A, 0.f), Cloth(V, A, 0.f), Cloth(V, B, 0.f), Cloth(U, B, 0.f),
                    Shadow, Fold, Bright, Bright);
            Stroke(M, Cloth(U, A, 12.f), Cloth(V, A, 12.f), Tape, Batten);
        }
        if (Rich)
        {
            Stroke(M, Cloth(-.5f, A, 10.f), Cloth(-.5f, B, 10.f), S.A * (S.K * 14.f), Batten);
            Stroke(M, Cloth(.5f, A, 10.f), Cloth(.5f, B, 10.f), S.A * (S.K * 12.f), C.Wine);
        }
    }
    Stroke(M, S.P(X, -32.f, -33.f), S.P(X, -32.f, H + 620.f), S.A * (S.K * 23.f), C.Black);
    Pennon(M, S, X, H + 605.f, Main ? 1150.f : 794.f, T, C.Red, C.Gold);
    if (Main && Rich)
    {
        // A vermilion seal with a little negative-space flying swallow.
        const FVector Centre = Cloth(-.048f, .533f, 57.f);
        const FVector Across = S.A * (W * S.K * .205f);
        const FVector Up = S.Z * (W * S.K * .205f);
        FVector Previous = Centre + Across;
        for (int32 I = 1; I <= 16; ++I)
        {
            const float Angle = Turn * I / 16.f;
            const FVector V = Centre + Across * FMath::Cos(Angle) + Up * FMath::Sin(Angle);
            M.TriC(Centre, Previous, V, C.Red, C.Vermilion, C.Vermilion);
            Previous = V;
        }
        const FVector Mark = Centre + S.B * (S.K * 19.f);
        M.Tri(Mark - .96f * Across + .47f * Up, Mark + .34f * Across, Mark - .13f * Across - .44f * Up, C.Milk);
        M.Tri(Mark - .13f * Across - .44f * Up, Mark + .96f * Across + .54f * Up, Mark + .2f * Across, C.Milk);
    }
}

static void Junk(FFoldMesh& M, const FStage& S, const FWash& C, float T, bool Rich)
{
    constexpr float X[] = {-2240.f, -2020.f, -1390.f, -417.f, 756.f, 1530.f, 2140.f, 2460.f};
    constexpr float Width[] = {24.f, 396.f, 593.f, 652.f, 546.f, 311.f, 118.f, 12.f};
    constexpr float Top[] = {392.f, 223.f, 51.f, 0.f, 47.f, 177.f, 397.f, 678.f};
    constexpr float Bottom[] = {81.f, -212.f, -394.f, -490.f, -415.f, -205.f, 146.f, 601.f};
    for (int32 I = 0; I < 7; ++I)
    {
        const int32 J = I + 1;
        M.QuadC(S.P(X[I], -Width[I], Top[I]), S.P(X[J], -Width[J], Top[J]),
                S.P(X[J], Width[J], Top[J]), S.P(X[I], Width[I], Top[I]), C.Gold, C.Gold, C.Red, C.Wine);
        for (float Sign : {-1.f, 1.f})
        {
            const FVector A = S.P(X[I], Sign * Width[I], Top[I]);
            const FVector B = S.P(X[J], Sign * Width[J], Top[J]);
            const FVector D = S.P(X[I], Sign * Width[I] * .69f, Bottom[I]);
            const FVector E = S.P(X[J], Sign * Width[J] * .69f, Bottom[J]);
            M.QuadC(A, B, E, D, C.Blue, C.Black, C.Wine, C.Black);
            M.QuadC(D, E, S.P(X[J], 0.f, Bottom[J] - 163.f), S.P(X[I], 0.f, Bottom[I] - 163.f),
                    C.Red, C.Wine, C.Black, C.Black);
            Stroke(M, A, B, S.Z * (S.K * 33.f), C.Gold);
            if (Rich && Sign > 0.f) Stroke(M, D, E, S.Z * (S.K * 16.f), C.Vermilion);
        }
    }
    if (Rich)
    {
        // Lantern cabin on the high stern, its angular eaves rising at both ends.
        M.QuadC(S.P(-2028.f, 375.f, 190.f), S.P(-1302.f, 381.f, 74.f),
                S.P(-1302.f, 381.f, 534.f), S.P(-2028.f, 375.f, 574.f), C.Wine, C.Red, C.Black, C.Wine);
        for (int32 I = 0; I < 3; ++I)
        {
            const float A = -1926.f + 223.f * I;
            M.QuadC(S.P(A, 404.f, 231.f), S.P(A + 131.f, 404.f, 231.f),
                    S.P(A + 131.f, 404.f, 486.f), S.P(A, 404.f, 486.f), C.Light, C.Light, C.Gold, C.Gold);
        }
        M.QuadC(S.P(-2190.f, 502.f, 631.f), S.P(-1660.f, 502.f, 482.f),
                S.P(-1121.f, 502.f, 569.f), S.P(-1658.f, 0.f, 841.f), C.Glaze, C.Black, C.Blue, C.Gold);
        Stroke(M, S.P(-2200.f, 510.f, 632.f), S.P(-1660.f, 510.f, 486.f), S.Z * (16.f * S.K), C.Gold);
        Stroke(M, S.P(-1660.f, 510.f, 486.f), S.P(-1120.f, 510.f, 570.f), S.Z * (16.f * S.K), C.Gold);
        for (int32 I = 0; I < 7; ++I)
        {
            const float A = -1150.f + 326.f * I;
            const float D = 637.f - 87.f * FMath::Abs(A / 1400.f);
            const float H = -183.f + 54.f * FMath::Square(A / 1200.f);
            M.Quad(S.P(A - 67.f, D, H), S.P(A, D, H + 73.f), S.P(A + 67.f, D, H),
                   S.P(A, D, H - 73.f), C.Light);
        }
        Stroke(M, S.P(-2208.f, -60.f, 355.f), S.P(-1135.f, -60.f, 2097.f), S.Z * (S.K * 14.f), C.Wine);
        Stroke(M, S.P(327.f, -55.f, 2774.f), S.P(2424.f, -55.f, 671.f), S.Z * (S.K * 13.f), C.Wine);
        M.TriC(S.P(1356.f, 121.f, 453.f), S.P(2154.f, 103.f, 625.f), S.P(1157.f, -31.f, 1714.f),
               C.Red, C.Gold, C.Vermilion);
    }
    Canvas(M, S, C, T, 327.f, 1630.f, 2145.f, true, Rich);
    Canvas(M, S, C, T + .63f, -1135.f, 1017.f, 1460.f, false, Rich);
    Pennon(M, S, -1921.f, -61.f, 1040.f, T + .38f, C.Vermilion, C.Gold);
    if (Rich) Pennon(M, S, -1502.f, -271.f, 1420.f, T + .72f, C.Gold, C.Red);
}

static void Fleet(FFoldMesh& M, float T, float D, float Side, float Palette, bool Rich)
{
    const float Dusk = Ease((Palette - .035f) / .32f);
    if (Dusk <= .004f) return;
    for (int32 I = 0; I < (Rich ? 3 : 2); ++I)
    {
        constexpr float Start[] = {62100.f, 55100.f, 73600.f};
        constexpr float Duration[] = {53500.f, 48300.f, 42800.f};
        constexpr float Depth[] = {21100.f, 27100.f, 15300.f};
        constexpr float Beam[] = {12550.f, 19700.f, 8660.f};
        constexpr float Size[] = {.88f, .591f, .398f};
        constexpr float Height[] = {3360.f, 4930.f, 2520.f};
        const float P = (D - Start[I]) / Duration[I];
        if (P <= 0.f || P >= 1.f) continue;
        const float Rise = Dusk * Ease(P / .26f);
        const float Scale = Size[I] * Rise * Ease((1.f - P) / .112f);
        if (Scale < .004f) continue;
        const float Clock = T + I * 1.41f;
        const float X = Depth[I] * (1.f - .378f * P - .444f * P * P);
        const float Y = Side * (Beam[I] * (1.f - .224f * P) + (Side > 0.f ? 1150.f : 0.f));
        const float H = -4480.f + Height[I] * Rise + 112.f * FMath::Sin(Clock * 1.81f);
        const FStage Ship(X, Y, H, Scale, Side, -.27f + .321f * P, .038f * FMath::Sin(1.97f * Clock));
        const FWash Colour(Palette, I == 1 ? .32f : .08f);
        Junk(M, Ship, Colour, Clock, Rich && I == 0);
    }
}

// An armillary sphere riding a ten-sided floating lotus. Each nested circle
// has a real, differently tilted plane and passes behind the spinning core.
static void Orbit(FFoldMesh& M, const FStage& S, const FWash& C, const FVector& U, const FVector& V,
                  float Radius, float Half, bool Outer, int32 Sides)
{
    const FVector Offset = S.B * (S.K * 118.f);
    FVector PreviousAxis = U * S.K;
    FVector In = S.O + U * ((Radius - Half) * S.K);
    FVector Out = S.O + U * ((Radius + Half) * S.K);
    for (int32 I = 1; I <= Sides; ++I)
    {
        const float A = Turn * I / float(Sides);
        const FVector Axis = S.K * (U * FMath::Cos(A) + V * FMath::Sin(A));
        const FVector Inner = S.O + Axis * (Radius - Half);
        const FVector Edge = S.O + Axis * (Radius + Half);
        if (Outer)
        {
            M.QuadC(Out, Edge, Edge - Offset, Out - Offset, C.Gold, C.Gold, C.Wine, C.Black);
            M.QuadC(In, Inner, Inner - Offset, In - Offset, C.Gold, C.Gold, C.Black, C.Blue);
            M.QuadC(In, Inner, Edge, Out, C.Jade, C.Glaze, C.Black, C.Blue);
            const FVector Lip = Offset * .047f;
            M.Quad(In + Lip, Inner + Lip, Inner + Lip + Axis * 31.f, In + Lip + PreviousAxis * 31.f, C.Light);
            M.Quad(Edge + Lip, Out + Lip, Out + Lip - PreviousAxis * 39.f, Edge + Lip - Axis * 39.f, C.Gold);
            if (I % 2 == 0)
            {
                const FVector Tip = S.O + Axis * (Radius + Half + (I % 4 ? 71.f : 166.f));
                M.TriC(Edge + Lip, Tip, Edge + Lip + (Out - Edge) * .43f, C.Gold, C.Light, C.Gold);
            }
        }
        else
        {
            M.QuadC(In, Inner, Edge, Out, C.Gold, C.Light, C.Light, C.Gold);
        }
        In = Inner;
        Out = Edge;
        PreviousAxis = Axis;
    }
}

static void Pendants(FFoldMesh& M, const FStage& S, const FWash& C, float T, float A, float B, float H)
{
    const float Swing = FMath::Sin(2.3f * T + .0013f * A);
    const FVector Top = S.P(A, B, H);
    const FVector Centre = S.P(A + 63.f * Swing, B, H - 401.f);
    Stroke(M, Top, Centre, S.A * (11.f * S.K), C.Gold);
    const FVector V = S.Z * (S.K * 140.f);
    const FVector U = S.A * (S.K * 106.f);
    M.QuadC(Centre + V, Centre - U, Centre - V, Centre + U, C.Gold, C.Vermilion, C.Light, C.Gold);
    M.TriC(Centre - V - U * .43f, Centre - V + U * .43f, Centre - V * 3.f + U * Swing,
           C.Red, C.Vermilion, C.Gold);
}

static void Lotus(FFoldMesh& M, const FStage& S, const FWash& C, float T, bool Rich)
{
    constexpr int32 Count = 10;
    for (int32 I = 0; I < Count; ++I)
    {
        const float A = Turn * I / Count + .31f;
        const float B = Turn * (I + 1) / Count + .31f;
        const float Mid = (A + B) * .5f;
        auto At = [&S](float Theta, float Radius, float Z)
        {
            return S.P(Radius * FMath::Cos(Theta), Radius * FMath::Sin(Theta), Z);
        };
        const FVector RimA = At(A, 1590.f, -1280.f);
        const FVector RimB = At(B, 1590.f, -1280.f);
        const FVector EaveA = At(A, 1740.f, -1380.f);
        const FVector EaveB = At(B, 1740.f, -1380.f);
        const FVector RibA = At(A, 856.f, -1810.f);
        const FVector RibB = At(B, 856.f, -1810.f);
        const FVector Petal = At(Mid, 1815.f, -1090.f);
        M.TriC(S.P(0.f, 0.f, -1280.f), RimA, RimB, C.Gold, C.Blue, C.Jade);
        M.QuadC(RimA, RimB, EaveB, EaveA, C.Light, C.Gold, C.Red, C.Wine);
        M.QuadC(EaveA, EaveB, RibB, RibA, C.Blue, C.Glaze, C.Black, C.Wine);
        M.TriC(RibA, RibB, S.P(0.f, 0.f, -2370.f), C.Black, C.Glaze, C.Blue);
        M.TriC(RimA, EaveA, Petal, C.Gold, C.Wine, C.Vermilion);
        M.TriC(Petal, EaveB, RimB, C.Light, C.Red, C.Gold);
        if (Rich && I < 5)
        {
            Pendants(M, S, C, T, 1620.f * FMath::Cos(Mid), 1620.f * FMath::Sin(Mid), -1380.f);
        }
    }
    // Two flanking supports with upturned red and gold caps.
    for (float Sign : {-1.f, 1.f})
    {
        const float X = Sign * 1090.f;
        M.QuadC(S.P(X - 137.f, 18.f, -1300.f), S.P(X + 137.f, 18.f, -1300.f),
                S.P(X + 81.f, 18.f, -536.f), S.P(X - 81.f, 18.f, -536.f), C.Wine, C.Red, C.Red, C.Vermilion);
        M.QuadC(S.P(X - 292.f, 96.f, -449.f), S.P(X, 95.f, -578.f), S.P(X + 292.f, 96.f, -449.f),
                S.P(X, 65.f, -315.f), C.Gold, C.Red, C.Gold, C.Light);
    }
}

static void Observatory(FFoldMesh& M, float T, float D, float Side, float Palette, bool Rich)
{
    const float P = (D - 119500.f) / 52700.f;
    if (P <= 0.f || P >= 1.f) return;
    const float Rise = Ease((Palette - .145f) / .61f) * Ease(P / .247f);
    const float Scale = Rise * Ease((1.f - P) / .14f);
    if (Scale < .005f) return;
    const float X = 18900.f * (1.f - .31f * P - .43f * P * P);
    const float Y = Side * (11780.f - 2530.f * P);
    const float H = -4310.f + 3920.f * Rise - FMath::Max(0.f, 15800.f - X) * .108f + 105.f * FMath::Sin(T * 1.54f);
    const FStage Site(X, Y, H, Scale * .94f, Side, -.30f + P * .67f, 0.f);
    const FWash C(Palette, .085f + .21f * (1.f - Rise));
    Lotus(M, Site, C, T, Rich);
    const float TurnA = T * .83f;
    const FVector Axis = Site.A * FMath::Cos(TurnA) + Site.B * FMath::Sin(TurnA);
    const FVector Tilt = Site.Z * .386f + Site.B * .922f;
    Orbit(M, Site, C, Site.A, Site.Z, 1310.f, 117.f, true, Rich ? 36 : 24);
    Orbit(M, Site, C, Axis, Site.Z, 1126.f, 37.f, false, Rich ? 28 : 20);
    Orbit(M, Site, C, Site.A, Tilt, 1612.f, 32.f, false, Rich ? 32 : 20);
    const FVector Zenith = Site.P(0.f, 31.f, 782.f);
    const FVector Nadir = Site.P(0.f, 31.f, -767.f);
    for (int32 I = 0; I < 6; ++I)
    {
        const float A = T * 1.26f + Turn * I / 6.f;
        const float B = A + Turn / 6.f;
        const FVector U = Site.P(484.f * FMath::Cos(A), 484.f * FMath::Sin(A), 0.f);
        const FVector V = Site.P(484.f * FMath::Cos(B), 484.f * FMath::Sin(B), 0.f);
        M.TriC(Zenith, U, V, C.Milk, I % 2 ? C.Jade : C.Gold, C.Light);
        M.TriC(U, Nadir, V, C.Jade, C.Glaze, I % 2 ? C.Blue : C.Jade);
    }
    if (Rich)
    {
        for (int32 I = 0; I < 4; ++I)
        {
            const float A = T * .42f + Turn * I / 4.f;
            const FVector Mid = Site.O + Site.K * 1612.f * (Site.A * FMath::Cos(A) + Tilt * FMath::Sin(A));
            const FVector U = Site.A * (Scale * 98.f);
            const FVector V = Site.Z * (Scale * 168.f);
            M.QuadC(Mid - U, Mid + V, Mid + U, Mid - V, C.Gold, C.Light, C.Gold, C.Vermilion);
        }
    }
}

// Warm paper lamps, each rising independently. Shells taper toward the wick
// and have a bright underside so even a passing lamp reads from below.
static void Lamp(FFoldMesh& M, const FStage& S, const FWash& C, float T, int32 Lobe, bool Rich)
{
    const int32 Sides = Rich ? 8 : 5;
    const FColor Hot = Mix(C.Light, C.Milk, .41f + .27f * FMath::Sin(7.24f * T));
    const FColor Silk = Mix(C.Gold, C.Vermilion, .29f);
    for (int32 I = 0; I < Sides; ++I)
    {
        const float A = Turn * I / float(Sides) + .193f;
        const float B = A + Turn / float(Sides);
        auto Point = [&S](float Angle, float Radius, float H)
        {
            return S.P(Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle), H);
        };
        const FVector FootA = Point(A, .552f, -1.05f);
        const FVector FootB = Point(B, .552f, -1.05f);
        const FVector TopA = Point(A, 1.f, .81f);
        const FVector TopB = Point(B, 1.f, .81f);
        const FColor Sun = I % 2 ? C.Gold : Silk;
        if (Rich)
        {
            const FVector ShoulderA = Point(A, .905f, -.344f);
            const FVector ShoulderB = Point(B, .905f, -.344f);
            M.QuadC(FootA, FootB, ShoulderB, ShoulderA, Hot, Hot, Sun, C.Gold);
            M.QuadC(ShoulderA, ShoulderB, TopB, TopA, C.Gold, Sun, C.Red, C.Vermilion);
            M.QuadC(TopA, TopB, Point(B, .822f, 1.24f), Point(A, .822f, 1.24f), C.Vermilion, C.Red, C.Red, C.Wine);
            M.Tri(Point(A, .822f, 1.24f), Point(B, .822f, 1.24f), S.P(0.f, 0.f, 1.34f), C.Vermilion);
            M.QuadC(Point(A, .94f, 1.018f), Point(B, .94f, 1.018f), Point(B, .905f, 1.095f),
                    Point(A, .905f, 1.095f), C.Gold, C.Gold, C.Light, C.Gold);
        }
        else
        {
            M.QuadC(FootA, FootB, TopB, TopA, Hot, C.Light, C.Red, C.Vermilion);
            M.TriC(TopA, TopB, S.P(0.f, 0.f, 1.26f), C.Red, C.Vermilion, C.Gold);
        }
        M.TriC(FootA, FootB, S.P(0.f, 0.f, -1.29f), C.Gold, Hot, C.Milk);
    }
    if (Rich)
    {
        const float Sway = FMath::Sin(T * 2.14f);
        M.QuadC(S.P(0.f, 1.001f, .688f), S.P(.376f, 1.001f, .245f),
                S.P(0.f, 1.001f, -.26f), S.P(-.376f, 1.001f, .245f), C.Gold, Hot, C.Light, Hot);
        M.Quad(S.P(.0f, 1.024f, .516f), S.P(.135f, 1.024f, .245f),
               S.P(.0f, 1.024f, -.085f), S.P(-.135f, 1.024f, .245f), C.Vermilion);
        M.TriC(S.P(-.12f, 0.f, -1.18f), S.P(.12f, 0.f, -1.18f),
               S.P(.412f * Sway, 0.f, -2.37f), C.Gold, C.Red, C.Vermilion);
    }
    if (Lobe < 2)
    {
        const float P = Loop(.59f * T, 1.f);
        const float A = .31f * FMath::Sin(P * 4.69f + T);
        const float H = -1.03f - 2.86f * P;
        const float R = .107f * FMath::Sin(3.14159f * P);
        M.Quad(S.P(A - R, 0.f, H), S.P(A, 0.f, H + 1.71f * R),
               S.P(A + R, 0.f, H), S.P(A, 0.f, H - 1.71f * R), C.Gold);
    }
}

static void Festival(FFoldMesh& M, float T, float Phase, float Side, float Palette, bool Rich)
{
    const float Night = Ease((Palette - 1.12f) / .64f);
    if (Night < .003f || Phase <= 0.f || Phase >= 1.f) return;
    constexpr float Leaders[] = {.035f, .114f, .198f, .266f, .35f, .435f};
    constexpr float Times[] = {.505f, .499f, .545f, .527f, .496f, .544f};
    constexpr float Angles[] = {.606f, .776f, .55f, .695f, .811f, .569f};
    const int32 Count = Rich ? 33 : 19;
    for (int32 I = 0; I < Count; ++I)
    {
        const int32 Layer = I < 6 ? 0 : (I < 16 ? 1 : 2);
        const float Behind = Layer == 1 ? (I - 6 + .46f * Grain(I + 602)) * .047f : Grain(I + 602) * .461f;
        const float Launch = Layer == 0 ? Leaders[I] : Behind;
        const float Duration = Layer == 0 ? Times[I] : .409f + .125f * Grain(I + 915);
        const float F = (Phase - Launch) / Duration;
        if (F <= 0.f || F >= 1.f) continue;
        const float Grow = Night * Ease(F / .163f) * Ease((1.f - F) / .129f);
        if (Grow <= .005f) continue;
        const float Clock = T + 2.53f * I;
        const float Base = 10300.f + 7300.f * Layer + 3220.f * Grain(135 + I);
        const float Azimuth = Layer == 1 ? Loop(I * .618034f + .13f, 1.f) : Grain(I + 17);
        const float U = Layer == 0 ? Angles[I] : .556f + .343f * Azimuth;
        const float X = Base * (1.f - F * .275f);
        const float Y = Side * (U * Base + 170.f * FMath::Sin(Clock * .79f));
        const float H = 350.f + Base * (-.301f + F * .684f) + 83.f * FMath::Sin(Clock * 1.28f);
        const float Radius = Grow * (364.f - Layer * 91.f) * (.73f + .328f * Grain(423 + I));
        const FStage Lantern(X, Y, H, Radius, Side, .17f * FMath::Sin(Clock), .156f * FMath::Sin(Clock * 1.67f));
        const FWash C(Palette, .115f * Layer);
        Lamp(M, Lantern, C, Clock, Layer, Layer == 0 && Rich);
    }
}
}

void DrawFoldIsles(FFoldMesh& M, float Time, float TravelCm, float Palette, float Detail)
{
    using namespace FoldIslesArt;
    if (Palette <= .025f || TravelCm <= 0.f) return;
    const bool Rich = Detail >= .5f;
    const float D = Loop(TravelCm, Passage);
    const float Origin = TravelCm - D;
    if (D < 54100.f)
    {
        // Reverse voyages open at night. Keep the normal finish clear when
        // the wrapping distance crosses the first 2650-metre boundary.
        if (Origin < 1.f) Festival(M, Time, (D - 6600.f) / 47400.f, EmptySky(31500.f), Palette, Rich);
    }
    else if (D < 116000.f)
    {
        Fleet(M, Time, D, EmptySky(Origin + 86300.f), Palette, Rich);
    }
    else if (D < 174000.f)
    {
        const float Side = Origin < 1.f ? 1.f : EmptySky(Origin + 145000.f);
        Observatory(M, Time, D, Side, Palette, Rich);
    }
    else
    {
        Festival(M, Time, (D - 186000.f) / 77800.f, EmptySky(Origin + 228500.f), Palette, Rich);
    }
}
