#include "FoldDragon.h"

// A cut-paper river dragon. All parts are shaped in 3D around a moving
// spine and a separate, articulated skull. No textures or random streams.
namespace FoldDragonArt
{
using V = FVector;
using Fold::Ink;
using Fold::Mix;

constexpr float Turn = 6.28318530718f;
static float Unit(float X) { return FMath::Clamp(X, 0.f, 1.f); }
static float Ease(float X)
{
    const float U = Unit(X);
    return U * U * (3.f - 2.f * U);
}
static float Sin(float X) { return FMath::Sin(X); }
static float Cos(float X) { return FMath::Cos(X); }
static V Cross(const V& A, const V& B) { return V::CrossProduct(A, B); }
static V Between(const V& A, const V& B, float F) { return A + F * (B - A); }

struct FDragon
{
    FFoldMesh& M;
    float T, Side, Charge, Flash, Free, Night, Breath;
    bool Fine;
    V Centre, Face, Right, Up;
    FColor InkBlue, Shadow, Deep, Teal, Jade, Mint, Ice, Honey, Gold, Silk, Bronze;
    FColor Red, Wine, Flame, Ember, Mouth, Tongue, Iron, Steel, Edge;

    FDragon(FFoldMesh& Mesh, float Time, float Sky, float InSide, float Attack, float Hit, float Freedom, float Detail)
        : M(Mesh), T(Time), Side(FMath::Clamp(InSide, -1.f, 1.f)), Charge(Unit(Attack)),
          Flash(Unit(Hit)), Free(Unit(Freedom)), Night(Unit(Sky - 1.f)), Breath(Sin(T * 2.78f)),
          Fine(Detail >= .5f)
    {
        const float Dawn = .46f * Free + .54f * Ease((Free - .78f) / .22f);
        const float Glow = Unit(Dawn + .16f * Night);
        auto Dye = [this](uint32 Dark, uint32 Bright, float F)
        {
            return Mix(Mix(Ink(Dark), Ink(Bright), F), Ink(0xFFF1C5), Flash * .59f);
        };
        InkBlue = Mix(Ink(0x061325), Ink(0x421B36), Flash * .71f);
        Shadow = Dye(0x0A2638, 0x12505B, Glow);
        Deep = Dye(0x105062, 0x188886, Glow);
        Teal = Dye(0x0C898C, 0x22BCA6, Glow);
        Jade = Dye(0x28B4A7, 0x63ECC3, Glow);
        Mint = Dye(0x7FDFC0, 0xC9FFE0, Glow);
        Ice = Dye(0xC5FBDD, 0xF9FFDA, Glow);
        Honey = Dye(0xF58C20, 0xFFBC39, Glow);
        Gold = Dye(0xFFCF52, 0xFFE687, Glow);
        Silk = Dye(0xFFF0B1, 0xFFFED9, Glow);
        Bronze = Dye(0xA0441E, 0xE56D29, Glow);
        Wine = Dye(0x741833, 0xB2242B, Dawn);
        Red = Dye(0xD92628, 0xFE5630, Glow);
        Flame = Dye(0xFF591A, 0xFF941F, Glow);
        Ember = Dye(0xFF9F28, 0xFFE353, Glow);
        Mouth = Mix(Ink(0x2B0B22), Ink(0x931D24), Charge);
        Tongue = Mix(Ink(0xCD2A35), Ink(0xFD7032), Charge);
        Iron = Dye(0x191F35, 0x2A3156, Night);
        Steel = Dye(0x485371, 0x697392, Night);
        Edge = Dye(0xA5AAC3, 0xD5DCED, Night);

        const float Sway = 82.f * Sin(1.53f * T) + 85.f * Flash * Sin(43.f * T);
        const float Drive = 234.f * Charge - 298.f * Flash + 89.f * Breath;
        const float Lift = 56.f * Sin(2.19f * T + .5f) + Charge * 57.f - Flash * 72.f + Free * 29.f;
        Centre = V(6000.f - Drive, 2420.f * Side + Sway, 1132.f + Lift - 51.f * FMath::Abs(Side));
        const V Gaze = V(-Centre.X, -Centre.Y, 0.f).GetSafeNormal();
        const V Across(Gaze.Y, -Gaze.X, 0.f);
        const float Yaw = -.462f * Side * (1.f - .32f * Charge) + .084f * Sin(1.87f * T);
        const float Pitch = -.105f - .033f * Charge + .048f * Sin(2.03f * T);
        const float Roll = -.091f * Side + .037f * Sin(T * 1.74f) + Flash * .142f * Sin(T * 37.f);
        const V Bearing = Gaze * Cos(Yaw) + Across * Sin(Yaw);
        const V Lateral = Across * Cos(Yaw) - Gaze * Sin(Yaw);
        const V Elevation = V::UpVector * Cos(Pitch) - Bearing * Sin(Pitch);
        Face = Bearing * Cos(Pitch) + V::UpVector * Sin(Pitch);
        Right = Lateral * Cos(Roll) + Elevation * Sin(Roll);
        Up = Elevation * Cos(Roll) - Lateral * Sin(Roll);
    }

    V P(float F, float Y, float Z) const
    {
        return Centre + Face * F + Right * Y + Up * Z;
    }

    V Jaw(float F, float Y, float H) const
    {
        const float A = .042f + .032f * Breath + .491f * Charge;
        const float L = F - 278.f;
        return P(278.f + L * Cos(A) + H * Sin(A), Y, -222.f + H * Cos(A) - L * Sin(A));
    }

    V Pearl() const
    {
        return Between(P(1024.f, 0.f, -148.f), Jaw(973.f, 0.f, 0.f), .5f)
             + Face * (36.f + 153.f * Charge);
    }
};

// Tapered facets used for antlers, toes, tusks and chains.
static void Taper(FDragon& D, const V& A, const V& B, float Ra, float Rb, FColor Dark, FColor Light, int32 N)
{
    const V Axis = (B - A).GetSafeNormal();
    const V Side = Cross(Axis, FMath::Abs(float(Axis.Z)) < .84f ? V::UpVector : V::RightVector).GetSafeNormal();
    const V Top = Cross(Side, Axis);
    V Last = Side;
    for (int32 I = 1; I <= N; ++I)
    {
        const float Angle = Turn * float(I) / float(N);
        const V U = Side * Cos(Angle) + Top * Sin(Angle);
        const float Lit = Unit(.41f + float(U.Z) * .46f - float(U.X) * .22f);
        const FColor Base = Mix(Dark, Light, .79f * Lit);
        const FColor Tip = Mix(Dark, Light, .59f + .41f * Lit);
        if (Rb < .01f) D.M.TriC(A + Last * Ra, A + U * Ra, B, Base, Base, Light);
        else D.M.QuadC(A + Last * Ra, A + U * Ra, B + U * Rb, B + Last * Rb, Base, Base, Tip, Tip);
        Last = U;
    }
}

// A pointed, asymmetrically creased paper lock with a raised central ridge.
static void Blade(FDragon& D, const V& Root, const V& Elbow, const V& Tip, const V& Width,
                  const V& Fold, FColor Low, FColor Base, FColor High)
{
    const V A = Root - .48f * Width;
    const V B = Root + .48f * Width;
    const V L = Elbow - Width;
    const V R = Elbow + Width;
    const V Crest = Elbow + Fold;
    D.M.QuadC(A, L, Crest, B, Low, Base, High, Low);
    D.M.TriC(B, Crest, R, Low, High, Base);
    D.M.TriC(L, Tip, Crest, Base, High, High);
    D.M.TriC(Crest, Tip, R, High, High, Low);
}

struct FProfile
{
    float F, Radius, Top, Bottom;
};

static void Profile(FDragon& D, const FProfile* Contour, int32 Count, bool Muzzle)
{
    const int32 N = D.Fine ? 12 : 8;
    V Last[12];
    FColor Base[12];
    for (int32 I = 0; I < Count; ++I)
    {
        const FProfile& C = Contour[I];
        V Ring[12];
        FColor Dye[12];
        for (int32 J = 0; J < N; ++J)
        {
            const float A = Turn * float(J) / float(N);
            const float H = Cos(A);
            Ring[J] = D.P(C.F, C.Radius * Sin(A), .5f * (C.Top + C.Bottom + H * (C.Top - C.Bottom)));
            FColor Tone = H > .0f ? Mix(D.Teal, D.Jade, H) : Mix(D.Deep, D.Shadow, -H);
            if (Muzzle && I + 2 >= Count) Tone = H > .34f ? D.Teal : D.Shadow;
            Dye[J] = Tone;
        }
        if (I > 0)
        {
            for (int32 J = 0; J < N; ++J)
            {
                const int32 K = (J + 1) % N;
                D.M.QuadC(Last[J], Last[K], Ring[K], Ring[J], Base[J], Base[K], Dye[K], Dye[J]);
            }
        }
        for (int32 J = 0; J < N; ++J)
        {
            Last[J] = Ring[J];
            Base[J] = Dye[J];
        }
    }
}

static void Crown(FDragon& D)
{
    static constexpr FProfile Skull[] = {
        {-594.f, 170.f, 183.f, -234.f}, {-385.f, 517.f, 410.f, -418.f},
        {-76.f, 604.f, 489.f, -451.f}, {164.f, 601.f, 443.f, -403.f},
        {356.f, 472.f, 334.f, -305.f}, {491.f, 302.f, 173.f, -220.f}
    };
    static constexpr FProfile Nose[] = {
        {297.f, 371.f, 157.f, -203.f}, {583.f, 265.f, 118.f, -159.f},
        {760.f, 270.f, 91.f, -149.f}, {908.f, 338.f, 134.f, -161.f},
        {1021.f, 282.f, 68.f, -141.f}, {1060.f, 30.f, -27.f, -39.f}
    };
    Profile(D, Skull, 6, false);
    Profile(D, Nose, 6, true);
    const V Cap = D.P(124.f, 0.f, 526.f);
    const V Brow = D.P(535.f, 0.f, 143.f);
    for (float S : {-1.f, 1.f})
    {
        const V Temple = D.P(240.f, S * 324.f, 324.f);
        const V Ridge = D.P(411.f, S * 153.f, 312.f);
        D.M.TriC(Cap, Temple, Ridge, D.Mint, D.Teal, D.Jade);
        D.M.TriC(Ridge, Brow, Temple, D.Ice, D.Teal, D.Deep);
        D.M.QuadC(Cap, Ridge, Brow, D.P(410.f, 0.f, 367.f), D.Gold, D.Gold, D.Honey, D.Mint);
        D.M.TriC(D.P(276.f, 0.f, 464.f), D.P(433.f, S * 76.f, 329.f), D.P(516.f, 0.f, 223.f),
                 D.InkBlue, D.Deep, D.InkBlue);
        D.M.TriC(D.P(321.f, 0.f, 451.f), D.P(458.f, S * 41.f, 342.f), D.P(504.f, 0.f, 271.f),
                 D.Silk, D.Gold, D.Honey);
        D.M.TriC(D.P(531.f, 0.f, 168.f), D.P(611.f, 149.f * S, 102.f), D.P(838.f, 0.f, 121.f),
                 D.Mint, D.Teal, D.Gold);
    }
}

static void Antlers(FDragon& D, float S)
{
    const int32 N = D.Fine ? 6 : 4;
    const V A = D.P(-84.f, 302.f * S, 307.f);
    const V B = D.P(-188.f, 411.f * S, 564.f);
    const V C = D.P(-501.f, 631.f * S, 635.f);
    const V E = D.P(-793.f, 816.f * S, 656.f);
    const V G = D.P(-1170.f, 1063.f * S, 736.f);
    Taper(D, A, B, 112.f, 81.f, D.Bronze, D.Gold, N);
    Taper(D, B, C, 83.f, 62.f, D.Honey, D.Silk, N);
    Taper(D, C, E, 63.f, 45.f, D.Honey, D.Gold, N);
    Taper(D, E, G, 47.f, 0.f, D.Gold, D.Silk, N);
    Taper(D, B, D.P(82.f, 504.f * S, 760.f), 56.f, 0.f, D.Honey, D.Silk, N);
    Taper(D, C, D.P(-427.f, 692.f * S, 815.f), 61.f, 0.f, D.Gold, D.Silk, N);
    Taper(D, E, D.P(-892.f, 869.f * S, 842.f), 43.f, 0.f, D.Gold, D.Silk, N);
    if (D.Fine)
    {
        const V Start = Between(A, B, .31f);
        const V End = Between(A, B, .54f);
        Taper(D, Start, End, 120.f, 113.f, D.Bronze, D.Gold, N);
        Taper(D, End, Between(A, B, .63f), 117.f, 111.f, D.Gold, D.Silk, N);
    }
    const V Ear = D.P(-174.f, S * 411.f, 125.f);
    const V BladeTip = D.P(-780.f, S * 1083.f, 416.f + 43.f * Sin(3.2f * D.T + S));
    const V Bend = D.P(-330.f, S * 780.f, 225.f);
    Blade(D, Ear, Bend, BladeTip, D.Up * 142.f, D.Face * 76.f, D.Deep, D.Teal, D.Gold);
    D.M.TriC(Ear + D.Face * 61.f, Bend + D.Face * 101.f - D.Up * 76.f,
             BladeTip + 18.f * D.Face, D.Wine, D.Red, D.Honey);
}

static void Eye(FDragon& D, float S)
{
    const float TimeInCycle = FMath::Fmod(D.T + .63f, 5.28f);
    const float Blink = Unit(1.f - FMath::Abs(TimeInCycle - 4.52f) * 9.f);
    const float Open = 1.f - .77f * FMath::Max(Blink * (1.f - D.Charge), D.Flash) + .17f * D.Charge;
    const float Fury = D.Charge * 22.f;
    auto E = [&D, S, Open, Fury](float U, float H, float Forward)
    {
        return D.P(480.f - .487f * U + Forward, S * (321.f + U), 122.f + .277f * U + H * Open - Fury * .32f);
    };
    const V Seat = E(0.f, 0.f, 0.f);
    const V A = E(-188.f, -17.f, 0.f);
    const V B = E(-102.f, 93.f, 0.f);
    const V C = E(97.f, 111.f, 0.f);
    const V Z = E(244.f, 74.f, -21.f);
    const V J = E(126.f, -74.f, 0.f);
    const V L = E(-12.f, -112.f, 0.f);
    D.M.Tri(A, B, Seat, D.InkBlue);
    D.M.Tri(B, C, Seat, D.InkBlue);
    D.M.Tri(C, Z, Seat, D.InkBlue);
    D.M.Tri(Z, J, Seat, D.InkBlue);
    D.M.Tri(J, L, Seat, D.InkBlue);
    D.M.Tri(L, A, Seat, D.InkBlue);
    const FColor Iris = Mix(D.Gold, Ink(0xFF762D), D.Charge);
    D.M.QuadC(E(-151.f, -14.f, 20.f), E(-52.f, 63.f, 20.f), E(170.f, 57.f, 20.f),
              E(81.f, -49.f, 20.f), D.Honey, D.Silk, Iris, Iris);
    D.M.TriC(E(-151.f, -14.f, 20.f), E(13.f, -81.f, 20.f), E(81.f, -49.f, 20.f), D.Gold, D.Silk, Iris);
    const float Aim = -8.f + D.Side * S * 37.f;
    const int32 N = D.Fine ? 10 : 6;
    const FColor Shine = Mix(Ink(0x5AFFEB), Ink(0xFEF791), D.Charge);
    V Last = E(Aim + 67.f, -4.f, 29.f);
    for (int32 I = 1; I <= N; ++I)
    {
        const float Theta = Turn * I / float(N);
        const V Next = E(Aim + 67.f * Cos(Theta), 72.f * Sin(Theta) - 4.f, 29.f);
        D.M.TriC(Last, Next, E(Aim, -4.f, 44.f), Shine, D.Jade, D.Deep);
        Last = Next;
    }
    D.M.Quad(E(Aim, 66.f, 49.f), E(Aim + 23.f, 1.f, 49.f),
             E(Aim, -76.f, 49.f), E(Aim - 23.f, 1.f, 49.f), D.InkBlue);
    D.M.Quad(E(Aim + 8.f, 42.f, 55.f), E(Aim + 43.f, 42.f, 55.f),
             E(Aim + 36.f, 14.f, 55.f), E(Aim + 10.f, 14.f, 55.f), Ink(0xFFFEEA));

    // Long flame-shaped brows, dark lashes and a white-gold ridge.
    const V Brow = D.P(614.f, S * 138.f, 128.f - Fury);
    const V Fold = D.P(489.f, S * 350.f, 279.f - Fury * .41f);
    const V Tip = D.P(89.f, S * 769.f, 389.f + 31.f * Sin(3.7f * D.T + S));
    Blade(D, Brow, Fold, Tip, D.Up * 69.f, D.Face * 64.f, D.Wine, D.Flame, D.Gold);
    D.M.TriC(Brow, Fold + D.Face * 76.f, Tip, D.Gold, D.Silk, D.Gold);
    D.M.TriC(D.P(447.f, S * 414.f, 176.f), Tip, D.P(342.f, S * 566.f, 225.f), D.Red, D.Gold, D.Wine);
    const V Lower = D.P(406.f, S * 477.f, .0f);
    D.M.TriC(D.P(491.f, S * 271.f, 0.f), Lower, D.P(188.f, S * 623.f, 174.f), D.Mint, D.Gold, D.Jade);
    D.M.TriC(Lower, D.P(191.f, S * 664.f, 69.f), D.P(281.f, S * 558.f, -101.f), D.Deep, D.Jade, D.Teal);
    D.M.TriC(D.P(234.f, S * 561.f, -98.f), D.P(-57.f, S * 715.f, -51.f),
             D.P(136.f, S * 529.f, -245.f), D.Deep, D.Gold, D.Teal);
}

static void Mane(FDragon& D)
{
    const int32 Count = D.Fine ? 8 : 6;
    for (float S : {-1.f, 1.f})
    {
        for (int32 I = 0; I < Count; ++I)
        {
            const float A = .19f + 2.39f * I / float(Count - 1);
            const float Y = S * Sin(A);
            const float Z = Cos(A);
            const float Beat = Sin(D.T * 4.33f - I * 1.27f + S * .45f);
            const float Length = 1110.f + (I % 2 ? 144.f : -68.f) + 82.f * Beat;
            const float H = Z * (Z > 0.f ? 705.f : 778.f);
            const V Base = D.P(-29.f, Y * 424.f, 358.f * Z);
            const V Middle = D.P(-348.f, Y * (766.f + 46.f * Beat), 564.f * Z + 24.f * Beat);
            const V Tip = D.P(-Length, Y * (1110.f + Beat * 89.f) + S * 187.f, H + 106.f * Beat);
            const V Radial = D.Right * Y + D.Up * Z;
            const V Tangent = (D.Right * (S * Z) - D.Up * Sin(A)) * (D.Fine ? 171.f : 213.f);
            Blade(D, Base, Middle, Tip, Tangent, D.Face * 59.f + Radial * 43.f, D.Wine, D.Red, D.Flame);
            if (D.Fine || I % 2)
            {
                const V Flick = D.P(-643.f, Y * (892.f + Beat * 64.f) + S * 98.f, H * .93f + 37.f * Beat);
                Blade(D, Base + D.Face * 83.f, Middle + D.Face * 95.f,
                      Flick + Radial * 81.f, Tangent * .52f, D.Face * 51.f, D.Red, D.Flame, D.Ember);
            }
        }
        // Forward cheek flames stay visible in a three-quarter view.
        const V Root = D.P(258.f, S * 434.f, -88.f);
        const V Tip = D.P(-556.f, S * 942.f, -177.f + 72.f * Sin(5.f * D.T + S));
        Blade(D, Root, D.P(132.f, S * 633.f, -108.f), Tip, D.Up * 99.f,
              D.Face * 77.f, D.Wine, D.Red, D.Flame);
        const V Hook = D.P(-101.f, S * 729.f, -418.f + 62.f * Cos(4.3f * D.T + S));
        Blade(D, Root, D.P(189.f, S * 598.f, -296.f), Hook, D.Right * (S * 96.f),
              D.Face * 65.f, D.Red, D.Flame, D.Gold);
    }
    const V Central = D.P(25.f, 0.f, 388.f);
    Blade(D, Central, D.P(-186.f, 0.f, 627.f), D.P(-690.f, 172.f * Sin(D.T * 2.7f), 774.f),
          D.Right * 173.f, D.Face * 78.f, D.Wine, D.Flame, D.Gold);
}

static void Whisker(FDragon& D, float S)
{
    const int32 N = D.Fine ? 19 : 12;
    V A = D.P(886.f, S * 268.f, -112.f);
    V Crest = A, Low = A;
    for (int32 I = 0; I <= N; ++I)
    {
        const float F = float(I) / float(N);
        const float Wave = D.T * 3.51f - F * 8.83f + S * .69f;
        const float X = 974.f + 258.f * Sin(F * 4.44f) - 1170.f * F * F;
        const float Y = 257.f + 1642.f * Sin(F * 1.83f) + F * 154.f * Cos(Wave);
        const float H = -126.f + 162.f * Sin(F * 7.62f + .27f) - 121.f * F
                      + 168.f * F * F + (78.f * F + 16.f) * Sin(Wave);
        const V P = D.P(X, S * Y, H);
        const float W = 6.f + 33.f * (1.f - F);
        const V Width = D.Up * W + D.Right * (S * .40f * W * Sin(F * 8.f));
        const V Mid = P + D.Face * (.7f * W);
        if (I > 0)
        {
            if (D.Fine)
            {
                D.M.QuadC(A, P + Width, Mid, Crest, D.Gold, D.Gold, D.Silk, D.Silk);
                D.M.QuadC(Crest, Mid, P - Width, Low, D.Silk, D.Silk, D.Honey, D.Honey);
            }
            else D.M.QuadC(A, P + Width, P - Width, Low, D.Silk, D.Silk, D.Honey, D.Honey);
        }
        A = P + Width;
        Crest = Mid;
        Low = P - Width;
    }
}

static void Snout(FDragon& D, float S)
{
    const V Nose = D.P(1059.f, S * 86.f, -19.f);
    const V Edge = D.P(1006.f, S * 313.f, -11.f);
    const V Top = D.P(1003.f, S * 162.f, 86.f);
    const V Base = D.P(1026.f, S * 195.f, -87.f);
    D.M.QuadC(Nose, Top, Edge, Base, D.Deep, D.Mint, D.Jade, D.Teal);
    D.M.Quad(D.P(1064.f, S * 98.f, 2.f), D.P(1043.f, S * 185.f, 51.f),
             D.P(1033.f, S * 258.f, 11.f), D.P(1053.f, S * 185.f, -43.f), D.InkBlue);
    D.M.TriC(D.P(1062.f, S * 96.f, -25.f), D.P(1043.f, S * 200.f, -57.f),
             D.P(1047.f, S * 123.f, -43.f), D.Honey, D.Bronze, D.Gold);
    const V Front = D.P(1053.f, 0.f, -115.f);
    const V Lip = D.P(1017.f, S * 285.f, -84.f);
    const V Cheek = D.P(484.f, S * 413.f, -151.f);
    D.M.QuadC(Front, Lip, D.P(1001.f, S * 242.f, -153.f), D.P(1015.f, 0.f, -169.f),
              D.Silk, D.Gold, D.Honey, D.Gold);
    D.M.QuadC(Lip, Cheek, D.P(492.f, S * 373.f, -205.f), D.P(1001.f, S * 242.f, -153.f),
              D.Gold, D.Silk, D.Bronze, D.Honey);
    Blade(D, Lip, D.P(852.f, S * 438.f, -92.f), D.P(542.f, S * 657.f, -22.f),
          D.Up * 57.f, D.Face * 36.f, D.Bronze, D.Honey, D.Silk);
    Whisker(D, S);
}

static void Bite(FDragon& D)
{
    constexpr float Stations[] = {288.f, 528.f, 821.f, 960.f, 989.f};
    constexpr float Widths[] = {360.f, 341.f, 294.f, 235.f, 0.f};
    for (int32 I = 1; I < 5; ++I)
    {
        const float F0 = Stations[I - 1], F1 = Stations[I];
        const float W0 = Widths[I - 1], W1 = Widths[I];
        D.M.QuadC(D.Jaw(F0, -W0, 0.f), D.Jaw(F0, W0, 0.f), D.Jaw(F1, W1, 0.f), D.Jaw(F1, -W1, 0.f),
                  D.Mouth, D.Mouth, D.Tongue, D.Tongue);
        D.M.Quad(D.P(F0, -W0, -170.f), D.P(F0, W0, -170.f), D.P(F1, W1, -151.f), D.P(F1, -W1, -151.f), D.Mouth);
        for (float S : {-1.f, 1.f})
        {
            D.M.QuadC(D.Jaw(F0, W0 * S, 0.f), D.Jaw(F1, W1 * S, 0.f),
                      D.Jaw(F1, W1 * S, -43.f), D.Jaw(F0, W0 * S, -43.f), D.Silk, D.Gold, D.Honey, D.Gold);
            D.M.QuadC(D.Jaw(F0, W0 * S, -43.f), D.Jaw(F1, W1 * S, -43.f), D.Jaw(F1, W1 * .79f * S, -161.f),
                      D.Jaw(F0, W0 * .79f * S, -161.f), D.Jade, D.Mint, D.Deep, D.Teal);
            D.M.QuadC(D.Jaw(F0, W0 * .79f * S, -161.f), D.Jaw(F1, W1 * .79f * S, -161.f),
                      D.Jaw(F1, 0.f, -182.f), D.Jaw(F0, 0.f, -182.f), D.Gold, D.Honey, D.Bronze, D.Wine);
        }
    }
    D.M.QuadC(D.P(448.f, -328.f, -154.f), D.P(448.f, 328.f, -154.f),
              D.Jaw(488.f, 339.f, -11.f), D.Jaw(488.f, -339.f, -11.f), D.InkBlue, D.InkBlue, D.Mouth, D.Mouth);
    D.M.QuadC(D.Jaw(536.f, -125.f, 12.f), D.Jaw(536.f, 125.f, 12.f), D.Jaw(917.f, 169.f, 28.f),
              D.Jaw(917.f, -169.f, 28.f), D.Mouth, D.Mouth, D.Red, D.Tongue);
    for (float S : {-1.f, 1.f})
    {
        const int32 N = D.Fine ? 6 : 4;
        const V Fang = D.P(928.f, S * 278.f, -127.f);
        const V Knee = D.P(937.f, S * 282.f, -244.f);
        const V Tip = D.P(860.f, S * 258.f, -348.f);
        Taper(D, Fang, Knee, 63.f, 41.f, D.Honey, D.Silk, N);
        Taper(D, Knee, Tip, 42.f, 0.f, D.Gold, D.Silk, N);
        Taper(D, D.Jaw(760.f, S * 302.f, -25.f), D.Jaw(807.f, S * 332.f, 128.f), 44.f, 0.f, D.Honey, D.Silk, N);
        Taper(D, D.P(1008.f, S * 118.f, -139.f), D.P(998.f, S * 120.f, -216.f), 44.f, 0.f, D.Honey, D.Silk, N);
        if (D.Fine)
        {
            Taper(D, D.P(668.f, S * 311.f, -139.f), D.P(676.f, S * 312.f, -260.f), 55.f, 0.f, D.Honey, D.Silk, N);
            Taper(D, D.Jaw(926.f, S * 193.f, -4.f), D.Jaw(957.f, S * 198.f, 76.f), 33.f, 0.f, D.Honey, D.Silk, N);
        }
        Blade(D, D.Jaw(813.f, 136.f * S, -119.f), D.Jaw(751.f, 210.f * S, -229.f),
              D.Jaw(468.f + 43.f * Sin(D.T * 5.13f), 301.f * S, -385.f), D.Right * (97.f * S),
              D.Face * 79.f, D.Bronze, D.Honey, D.Gold);
    }
    Blade(D, D.Jaw(932.f, 0.f, -128.f), D.Jaw(830.f, 0.f, -286.f),
          D.Jaw(451.f, 102.f * Sin(4.7f * D.T), -497.f), D.Right * 129.f, D.Face * 87.f, D.Red, D.Flame, D.Gold);
}

static void Fire(FDragon& D)
{
    if (D.Charge <= .017f) return;
    const V P = D.Pearl();
    const float R = D.Charge * (166.f + 11.f * Sin(23.f * D.T));
    const V A = D.Face * R, B = D.Right * R, C = D.Up * R;
    const FColor Hot = Ink(0xFFFED0);
    const int32 N = D.Fine ? 16 : 10;
    for (int32 I = 0; I < N; ++I)
    {
        const float Angle = Turn * I / N;
        const float Next = Angle + Turn / N;
        const V V0 = B * Cos(Angle) + C * Sin(Angle);
        const V V1 = B * Cos(Next) + C * Sin(Next);
        const V Q = P + V0;
        const V L = P + V1;
        D.M.TriC(Q, L, P - A * .76f, D.Red, D.Flame, D.Wine);
        D.M.QuadC(Q, L, P + V1 * .74f + .71f * A, P + V0 * .74f + .71f * A, D.Red, D.Red, D.Gold, D.Gold);
        D.M.TriC(P + V0 * .74f + .71f * A, P + V1 * .74f + .71f * A, P + A, D.Gold, D.Gold, Hot);
        if (D.Fine && I % 2 == 0)
        {
            const float Flick = 1.36f + .31f * Sin(D.T * 19.3f + I);
            D.M.TriC(Q, L, P + V1 * Flick - A, D.Flame, D.Honey, D.Red);
        }
    }
}

static void Head(FDragon& D)
{
    Mane(D);
    Crown(D);
    Bite(D);
    for (float S : {-1.f, 1.f})
    {
        Antlers(D, S);
        Eye(D, S);
        Snout(D, S);
    }
    Fire(D);
}

struct FJoint
{
    V C, Along, Across, Up;
    float R;
    V At(float A, float Radius = 1.f) const
    {
        return C + (Up * Cos(A) + Across * Sin(A)) * (Radius * R);
    }
};

// Advance the entire spine through one continuous S-curve. Its lateral
// amplitude never depends on Side. Consequently it remains fully extended
// when the head sweeps across the centre line or the player pauses at zero.
static V Centreline(const FDragon& D, float F)
{
    const float Start = FMath::Asin(D.Side * .508f);
    const float Angle = Start + F * (4.425f + .078f * Sin(.766f * D.T) - Start);
    const float U = (.724f + .026f * Sin(D.T * .97f + F * 5.15f)) * Sin(Angle)
                  + .031f * Sin(D.T * .88f + Angle * 2.27f);
    const float Wave = 4.465f * Angle - 1.76f * D.T + .22f * Sin(2.f * Angle + D.T);
    const float Bend = Ease(1.f - FMath::Abs(Cos(Angle)) / .674f);
    const float Height = FMath::Lerp(.129f - .023f * Cos(Angle) + .094f * Sin(Wave),
                                      .129f - .248f * Cos(Angle) + .018f * Sin(.86f * D.T + Angle), Bend);
    const float Depth = float(D.Centre.X) + 404.f + F * (11900.f + 1530.f * F);
    const V Neck = D.P(-333.f - 4700.f * F, 0.f, -65.f - 98.f * Sin(13.f * F));
    const V Spine(Depth, Depth * U, 360.f + Height * Depth);
    return Between(Neck, Spine, Ease(F / .191f));
}

static FJoint Joint(const FDragon& D, float F)
{
    const V C = Centreline(D, F);
    const V Axis = (Centreline(D, F + .003f) - Centreline(D, F - .003f)).GetSafeNormal();
    const V Lateral = Cross(V::UpVector, Axis).GetSafeNormal();
    const V Up = Cross(Axis, Lateral);
    const float R = (368.f + 23.f * Sin(4.91f * F) + 11.f * Sin(28.f * F - 4.7f * D.T))
                  * (1.f - .706f * Ease((F - .754f) / .256f));
    return {C, Axis, Lateral, Up, R};
}

static FColor Scute(const FDragon& D, float H, float Shine, bool Rear)
{
    if (H < -.32f)
    {
        if (Rear) return H < -.85f ? D.Silk : D.Gold;
        return H < -.85f ? D.Gold : D.Honey;
    }
    if (H > .59f) return Mix(Rear ? D.Jade : D.Teal, D.Mint, Shine * .85f);
    return Mix(Rear ? D.Teal : D.Deep, D.Jade, Shine * .78f);
}

static void Body(FDragon& D)
{
    const int32 N = D.Fine ? 58 : 39;
    const int32 Sides = D.Fine ? 8 : 6;
    FJoint Last = Joint(D, 0.f);
    V Ring[8];
    float Height[8];
    for (int32 I = 0; I < Sides; ++I)
    {
        const float A = Turn * I / float(Sides);
        Ring[I] = Last.At(A);
        Height[I] = Cos(A);
    }
    for (int32 I = 1; I <= N; ++I)
    {
        const float F = float(I) / float(N);
        const FJoint Q = Joint(D, F);
        const float Shimmer = Ease((Sin(F * 37.6f - D.T * 5.65f) - .13f) * 1.15f);
        V Next[8];
        for (int32 J = 0; J < Sides; ++J) Next[J] = Q.At(Turn * J / float(Sides));
        for (int32 J = 0; J < Sides; ++J)
        {
            const int32 K = (J + 1) % Sides;
            D.M.QuadC(Ring[J], Ring[K], Next[K], Next[J],
                      Scute(D, Height[J], Shimmer, false), Scute(D, Height[K], Shimmer, false),
                      Scute(D, Height[K], Shimmer, true), Scute(D, Height[J], Shimmer, true));
        }
        if (D.Fine || I % 2)
        {
            for (float S : {-1.f, 1.f})
            {
                const V A = Last.At(.61f * S, 1.02f);
                const V B = Last.At(1.67f * S, 1.035f);
                const V Tip = Q.At(1.097f * S, 1.084f);
                const FColor Edge = Mix(D.Mint, D.Gold, Shimmer * .93f);
                D.M.TriC(A, Tip, B, D.Jade, Edge, D.Teal);
                if (D.Fine)
                {
                    D.M.TriC(B, Tip, Q.At(1.86f * S, 1.029f), D.Deep, D.Teal, D.Shadow);
                    D.M.TriC(Last.At(1.94f * S, .988f), Q.At(2.12f * S, 1.012f), Q.At(1.84f * S, 1.052f),
                             D.Honey, D.Gold, D.Mint);
                }
            }
        }
        for (float S : {-1.f, 1.f})
        {
            D.M.QuadC(Last.At(1.773f * S, 1.039f), Last.At(1.874f * S, 1.039f),
                      Q.At(1.874f * S, 1.039f), Q.At(1.773f * S, 1.039f),
                      D.Gold, D.Honey, D.Gold, D.Silk);
        }
        if (F > .068f)
        {
            const V A = Last.At(0.f, .89f);
            const V B = Q.At(0.f, .9f);
            const float Length = 1.52f + .177f * Sin(31.f * F - D.T * 4.16f);
            const V Tip = Q.At(.12f * Sin(D.T * 3.83f - F * 27.f), Length) + Q.Along * (.37f * Q.R);
            const V Rim = Between(Last.At(0.f, 1.15f), Q.At(0.f, 1.28f), .45f);
            D.M.TriC(A, Tip, B, D.Wine, D.Red, D.Wine);
            D.M.TriC(A, Rim, Tip, D.Red, D.Ember, D.Flame);
            if (D.Fine)
            {
                D.M.TriC(A + Last.Across * (.14f * Last.R), Rim, B, D.Bronze, D.Gold, D.Red);
                D.M.TriC(A - Last.Across * (.14f * Last.R), Rim, B, D.Bronze, D.Gold, D.Red);
            }
        }
        for (int32 J = 0; J < Sides; ++J) Ring[J] = Next[J];
        Last = Q;
    }

    // The tail opens like a brush dipped in cinnabar. Each ribbon has a
    // different wake and a taper, rather than sharing a triangular fan.
    const V Origin = Last.C;
    const V Sight = (-Origin).GetSafeNormal();
    const V Left = V(Origin.Y, -Origin.X, 0.f).GetSafeNormal();
    const V Trail = Last.Along - Sight * V::DotProduct(Sight, Last.Along);
    const V Flow = (Left * .72f + Trail * .60f + V::UpVector * (.214f * Sin(1.61f * D.T + .4f))).GetSafeNormal();
    const V Normal = Cross(Sight, Flow).GetSafeNormal();
    const int32 Count = D.Fine ? 5 : 3;
    const int32 Cuts = D.Fine ? 6 : 4;
    for (int32 I = 0; I < Count; ++I)
    {
        const float S = 2.f * float(I) / float(Count - 1) - 1.f;
        const float Size = 2160.f - 860.f * FMath::Abs(S) + 179.f * Sin(D.T * 2.6f + 4.12f * S);
        const FColor Dye = S == 0.f ? D.Gold : D.Flame;
        V A = Centreline(D, .969f), B = A, Crest = A;
        for (int32 J = 0; J <= Cuts; ++J)
        {
            const float U = float(J) / float(Cuts);
            const float Wave = 3.92f * D.T - 5.37f * U + 1.36f * S;
            const float Plume = .48f * Sin(U * 3.14159265f) + .52f * U;
            const float Y = S * 633.f * Plume + Sin(Wave) * U * 236.f;
            const V Mid = Origin + Flow * (Size * U) + Normal * Y + Sight * (S * 156.f + 177.f * Sin(Wave) * U);
            const V Width = Normal * ((62.f + 173.f * Sin(U * 3.14f)) * (1.f - U * U));
            const V Raised = Mid + Sight * (148.f * (1.f - U));
            D.M.QuadC(A, Mid + Width, Raised, Crest, D.Red, D.Red, Dye, D.Ember);
            D.M.QuadC(Crest, Raised, Mid - Width, B, D.Flame, Dye, D.Wine, D.Red);
            A = Mid + Width;
            B = Mid - Width;
            Crest = Raised;
        }
    }
}

static void Claw(FDragon& D, const FJoint& Q, float S, bool Back)
{
    const V Near = V(-Q.C.X, -Q.C.Y, 0.f).GetSafeNormal();
    const V Out = V(Near.Y, -Near.X, 0.f) * S;
    const V Palm = Near * (Back ? -.69f : 1.f);
    const V Down = -V::UpVector;
    const float R = Q.R * 1.078f;
    const float Beat = Sin(2.98f * D.T + S + (Back ? 2.f : .0f));
    const V Shoulder = Q.C + R * (Palm * .53f + Down * .15f);
    const V Elbow = Q.C + R * (Palm * 1.19f + Down * (.87f + .27f * Beat) + Out * .72f);
    const V Wrist = Q.C + R * (Palm * 1.51f + Down * (1.62f + .28f * Beat) - Out * (.87f + Beat * .43f));
    const int32 N = D.Fine ? 6 : 4;
    Taper(D, Shoulder, Elbow, R * .48f, R * .34f, D.Deep, D.Jade, N);
    Taper(D, Elbow, Wrist, R * .352f, R * .213f, D.Shadow, D.Jade, N);
    Taper(D, Between(Elbow, Wrist, .71f), Between(Elbow, Wrist, .88f), R * .315f, R * .293f,
          D.Honey, D.Silk, N);
    Blade(D, Elbow, Elbow + R * (.39f * Out + .19f * Down), Elbow + Out * (1.32f * R),
          Down * (.196f * R), Near * (.183f * R), D.Wine, D.Red, D.Gold);
    for (int32 I = -1; I <= 1; ++I)
    {
        const float F = float(I);
        const V Root = Wrist + Out * (R * F * .157f);
        const V Bend = Root + R * (Out * (F * .29f - .14f) + Down * (.49f - .068f * F * F) + .19f * Palm);
        const V Tip = Bend + R * (Out * (-.26f - F * .083f) + Down * (.274f - .099f * F) + Palm * .18f);
        Taper(D, Root, Bend, R * .178f, R * .121f, D.Teal, D.Mint, N - 1);
        Taper(D, Bend, Tip, R * .142f, 0.f, D.Honey, D.Silk, N - 1);
    }
}

static void Limbs(FDragon& D)
{
    Claw(D, Joint(D, .236f), 1.f, false);
    Claw(D, Joint(D, .825f), -1.f, false);
    if (D.Fine)
    {
        Claw(D, Joint(D, .301f), 1.f, true);
        Claw(D, Joint(D, .759f), -1.f, true);
    }
}

// Four paired fetters. Each reflected pearl releases one of the eight hoops.
// The freed hoop becomes a thin gilt inlay following the now luminous scales.
static void Fetters(FDragon& D)
{
    constexpr float At[] = {.152f, .442f, .668f, .854f};
    const int32 Sides = D.Fine ? 11 : 7;
    for (int32 I = 0; I < 4; ++I)
    {
        const FJoint Q = Joint(D, At[I]);
        const float Progress = D.Free * 8.f - 2.f * I;
        const float R = Q.R;
        for (int32 J = 0; J < 2; ++J)
        {
            const float Broken = Unit(Progress - float(J));
            const float Sign = J == 0 ? -1.f : 1.f;
            const V Mid = Q.C + Q.Along * (Sign * R * .187f);
            const V Half = Q.Along * (R * (.176f - .113f * Broken));
            const float Radius = R * (1.26f - .147f * Broken);
            const FColor Low = Mix(D.Iron, D.Teal, Broken);
            const FColor Main = Mix(D.Steel, D.Gold, Broken);
            const FColor Bright = Mix(D.Edge, D.Silk, Broken);
            V Last = Q.Up;
            for (int32 K = 1; K <= Sides; ++K)
            {
                const float Angle = Turn * K / float(Sides);
                const V Normal = Q.Up * Cos(Angle) + Q.Across * Sin(Angle);
                const V A = Mid + Last * Radius;
                const V B = Mid + Normal * Radius;
                const V L = Half * Sign;
                const FColor Tone = Mix(Main, Bright, Unit(float(Normal.Z) * .84f));
                D.M.QuadC(A - L, B - L, B + L, A + L, Low, Low, Tone, Bright);
                D.M.QuadC(A + L, B + L, Mid + Normal * (R * .93f) + L, Mid + Last * (R * .93f) + L,
                          Tone, Main, Low, Low);
                if (D.Fine)
                {
                    D.M.QuadC(A - L, B - L, Mid + Normal * (.997f * R) - L, Mid + Last * (.997f * R) - L,
                              Main, Low, Low, Low);
                }
                Last = Normal;
            }
        }
        // Only the newly struck hoop sheds metal. The causal state is the
        // hit envelope plus the number of pearls, so retries leave no debris.
        if (Progress >= 1.f && Progress <= 2.f && D.Flash > .015f)
        {
            const float Phase = 1.f - D.Flash;
            const float Along = Progress >= 2.f ? .19f : -.19f;
            const float Size = R * D.Flash;
            const int32 Chips = D.Fine ? 11 : 7;
            for (int32 K = 0; K < Chips; ++K)
            {
                const float A = Turn * K / float(Chips) + Phase * .41f;
                const V Radial = Q.Across * Cos(A) + Q.Up * Sin(A);
                const V Swirl = Cross(Radial, Q.Along);
                const V Arc = Swirl * Cos(Phase * 5.3f) + Q.Along * Sin(Phase * 5.3f);
                const V P = Q.C + Radial * (R * (1.32f + Phase * 1.53f))
                          + Q.Along * (R * (Along + .47f * Phase * Sin(3.f * A)));
                D.M.QuadC(P - .27f * Size * Arc, P + .13f * Size * Radial, P + .29f * Size * Arc,
                          P - .15f * Size * Radial, D.Gold, D.Silk, D.Mint, D.Steel);
            }
        }
        if (Progress >= 2.f) continue;
        const V Sight = (-Q.C).GetSafeNormal();
        const V Front = (Sight - Q.Along * V::DotProduct(Q.Along, Sight)).GetSafeNormal();
        const V Across = Cross(Front, Q.Along);
        const V U = Q.Along * R, W = Across * R;
        const V Rim = Q.C + Front * (1.314f * R);
        const V Stud = Rim + Front * (.053f * R);
        D.M.QuadC(Rim - U * .56f, Rim + W * .59f, Rim + U * .56f, Rim - W * .59f,
                  D.Steel, D.Edge, D.Iron, D.Steel);
        D.M.Quad(Stud - U * .44f, Stud + W * .47f, Stud + U * .44f, Stud - W * .47f, D.InkBlue);
        const FColor Flame = Mix(D.Red, D.Ember, .53f + .44f * Sin(D.T * 4.16f));
        const V Gem = Stud + Front * (.039f * R);
        D.M.TriC(Gem - U * .339f, Gem + W * .341f, Gem - W * .341f,
                 Progress >= 1.f ? D.Mint : Flame, Progress >= 1.f ? D.Ice : D.Red, D.Gold);
        D.M.TriC(Gem + U * .339f, Gem + W * .341f, Gem - W * .341f, D.Red, Flame, D.Gold);
        if (D.Fine)
        {
            const V Begin = Q.C - Q.Up * (R * 1.056f);
            for (int32 Link = 0; Link < (Progress >= 1.f ? 1 : 2); ++Link)
            {
                const V Gravity = V::UpVector * (-R * .31f);
                const V Crossbar = (Q.Along * .75f + Q.Across * .38f) * (R * .213f);
                const V O = Begin + Gravity * (1.33f + 1.64f * Link)
                    + Q.Along * (R * (.17f + .094f * Link) * Sin(3.8f * D.T + I * 1.13f));
                for (float S : {-1.f, 1.f})
                {
                    D.M.QuadC(O - Gravity, O + Crossbar * S, O + Crossbar * (.48f * S), O - Gravity * .54f,
                              D.Steel, D.Edge, D.Iron, D.Iron);
                    D.M.QuadC(O + Crossbar * S, O + Gravity, O + Gravity * .54f, O + Crossbar * (.48f * S),
                              D.Edge, D.Steel, D.Iron, D.Iron);
                }
            }
        }
    }
}
}

FVector DrawFoldDragon(FFoldMesh& M, float Time, float Sky, float Side,
                       float Attack, float Hit, float Freedom, float Detail)
{
    M.Identity();
    FoldDragonArt::FDragon Dragon(M, Time, Sky, Side, Attack, Hit, Freedom, Detail);
    FoldDragonArt::Body(Dragon);
    FoldDragonArt::Limbs(Dragon);
    FoldDragonArt::Fetters(Dragon);
    FoldDragonArt::Head(Dragon);
    M.Identity();
    return Dragon.Pearl();
}
