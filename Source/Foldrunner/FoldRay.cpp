#include "FoldRay.h"
#include "FoldMesh.h"

namespace FoldRayArt
{
using Fold::Ink;
using Fold::Mix;

constexpr float Turn = 6.28318530718f;
constexpr int32 Rows = 10;
constexpr int32 Cols = 7;

static float Unit(float X) { return FMath::Clamp(X, 0.f, 1.f); }
static float Smooth(float X)
{
    const float V = Unit(X);
    return V * V * (3.f - 2.f * V);
}

static FVector Between(const FVector& A, const FVector& B, float F) { return A + F * (B - A); }

struct FFoldLeaf
{
    const FColor Pearl = Ink(0xFFFEDE);
    const FColor Glow = Ink(0xFFF39B);
    const FColor Gold = Ink(0xFFD13B);
    const FColor Saffron = Ink(0xFFA61B);
    const FColor Amber = Ink(0xEF6A15);
    const FColor Bronze = Ink(0x9B3D24);
    const FColor Coral = Ink(0xFC4823);
    const FColor Shadow = Ink(0x421F29);
    const FColor InkBlue = Ink(0x10243D);
    const FColor Ocean = Ink(0x15536C);
    const FColor Gem = Ink(0x56F3E9);
};

// The half-planform is defined from the spine outwards. Seven longitudinal
// creases on each panel let the broad sweep read at a shallow chase angle.
struct FRib
{
    float Span, Leading, Trailing, Crown, FrontDrop, RearDrop;
};

static constexpr FRib Bones[Rows] = {
    {   0.f, 208.f, -180.f,   0.f, 31.f, 29.f},
    {  42.f, 205.f, -170.f,  -2.f, 30.f, 34.f},
    {  85.f, 197.f, -151.f,  -9.f, 24.f, 36.f},
    { 136.f, 170.f, -131.f, -12.f, 23.f, 39.f},
    { 200.f, 126.f, -116.f, -14.f, 18.f, 38.f},
    { 267.f,  79.f, -123.f, -13.f, 15.f, 33.f},
    { 329.f,  28.f, -141.f, -11.f, 12.f, 27.f},
    { 384.f, -27.f, -161.f,  -7.f, 10.f, 19.f},
    { 420.f, -86.f, -181.f,  -3.f,  7.f, 12.f},
    { 445.f,-186.f, -190.f,   3.f,  1.f,  1.f}
};

struct FFan
{
    FVector Skin[Rows][Cols];
    FVector Belly[Rows];
    float Side, Time, Scale, Open;

    FFan(float Sign, float T, float Amount)
        : Side(Sign), Time(T), Scale(FMath::Sqrt(Amount) * (.44f + .56f * Amount)), Open(Smooth(Amount))
    {
        float Y = 0.f;
        float Z = 0.f;
        for (int32 I = 0; I < Rows; ++I)
        {
            const FRib& Rib = Bones[I];
            const float U = Rib.Span / 445.f;
            const float Phase = T * 3.98f - 2.46f * U + .12f * Sign;
            const float Spread = Smooth((Amount - U * .16f) / .82f);
            if (I > 0)
            {
                const float Length = Rib.Span - Bones[I - 1].Span;
                // The accordion opens from the root. During flight a sine
                // travels outwards along the hinges without stretching them.
                const float Hinge = (I % 2 ? -1.32f : 1.32f) * (1.f - Spread);
                const float Flap = Smooth((U - .09f) / .71f) * (.14f + .56f * FMath::Sin(Phase));
                const float Angle = Hinge + Spread * Flap;
                Y += Length * FMath::Cos(Angle);
                Z += Length * FMath::Sin(Angle);
            }
            const float Ridge = Rib.Crown + Z;
            const float Twist = Spread * 12.f * U * Unit((1.f - U) * 9.f) * FMath::Cos(Phase);
            const float XOffset = -(1.f - Spread) * U * 137.f;
            const float X0 = Rib.Leading + XOffset;
            const float X1 = Rib.Trailing + XOffset;
            const float Fore = Ridge - Rib.FrontDrop + Twist;
            const float Aft = Ridge - Rib.RearDrop - Twist;
            auto At = [this, X0, X1, Y](float F, float H)
            {
                return Scale * FVector(FMath::Lerp(X0, X1, F), Y * Side, H);
            };
            Skin[I][0] = At(0.f, Fore);
            Skin[I][1] = At(.081f, FMath::Lerp(Fore, Ridge, .42f));
            Skin[I][2] = At(.316f, FMath::Lerp(Fore, Ridge, .82f));
            Skin[I][3] = At(.481f, Ridge);
            Skin[I][4] = At(.74f, FMath::Lerp(Ridge, Aft, I < 2 ? .19f : .39f));
            Skin[I][5] = At(.91f, FMath::Lerp(Ridge, Aft, .75f));
            Skin[I][6] = At(1.f, Aft);
            Belly[I] = At(.43f, Ridge - (1.f - U) * 57.f - 4.f);
        }
    }

    // Sample the actual pair of triangles instead of a smoothed patch. Gold
    // inlays and markings then stay glued to sharply folded wing panels.
    FVector On(float Across, float Chord, float Lift) const
    {
        const int32 I = FMath::Clamp(FMath::FloorToInt(Across), 0, Rows - 2);
        const int32 J = FMath::Clamp(FMath::FloorToInt(Chord), 0, Cols - 2);
        const float U = Unit(Across - float(I));
        const float V = Unit(Chord - float(J));
        const FVector& A = Skin[I][J];
        const FVector& B = Skin[I + 1][J];
        const FVector& C = Skin[I + 1][J + 1];
        const FVector& D = Skin[I][J + 1];
        const FVector P = U > V ? A + U * (B - A) + V * (C - B) : A + V * (D - A) + U * (C - D);
        return P + FVector::UpVector * (Lift * Scale);
    }
};

static void Plates(FFoldMesh& M, const FFan& W, const FFoldLeaf& C)
{
    for (int32 I = 0; I < Rows - 1; ++I)
    {
        const float Wave = FMath::Sin(W.Time * 6.36f - float(I) * .782f);
        const float Flash = .49f * Smooth((Wave - .26f) * 1.46f);
        const FColor Sun = Mix(C.Gold, C.Pearl, Flash);
        const FColor Edge = Mix(C.Saffron, C.Glow, Flash);
        const FColor Foil = Mix(I % 2 ? C.Amber : C.Saffron, C.Gold, Flash);
        const FVector* A = W.Skin[I];
        const FVector* B = W.Skin[I + 1];
        M.QuadC(A[0], B[0], B[1], A[1], C.Pearl, C.Pearl, Sun, C.Glow);
        M.TriC(A[1], B[1], B[2], Edge, Sun, C.Glow);
        M.TriC(A[1], B[2], A[2], Foil, Sun, Edge);
        M.TriC(A[2], B[2], B[3], C.Glow, Sun, C.Pearl);
        M.TriC(A[2], B[3], A[3], Edge, C.Glow, Sun);
        M.TriC(A[3], B[3], B[4], Sun, C.Glow, Edge);
        M.TriC(A[3], B[4], A[4], Foil, Edge, C.Amber);
        M.TriC(A[4], B[4], B[5], Edge, Foil, C.Amber);
        M.TriC(A[4], B[5], A[5], C.Amber, C.Bronze, Foil);
        M.QuadC(A[5], B[5], B[6], A[6], C.Gold, C.Glow, C.Pearl, C.Glow);
        M.QuadC(A[0], B[0], W.Belly[I + 1], W.Belly[I], C.Saffron, C.Glow, C.Amber, C.Bronze);
        M.QuadC(W.Belly[I], W.Belly[I + 1], B[6], A[6], C.Shadow, C.Bronze, C.Amber, C.Saffron);

        // The joint flashes like a strip of polished metal when it turns.
        if (I > 0)
        {
            M.TriC(W.On(float(I), 3.f, 1.2f), W.On(float(I), 3.17f, 1.2f),
                   W.On(float(I + 1), 3.f, 1.2f), C.Pearl, C.Glow, Sun);
        }
    }
    for (int32 J = 0; J < Cols - 1; ++J)
    {
        M.Tri(W.Skin[Rows - 1][J], W.Skin[Rows - 1][J + 1], W.Belly[Rows - 1], C.Glow);
    }
}

static void Inlay(FFoldMesh& M, const FFan& W, const FFoldLeaf& C)
{
    // Black enamel strokes framing an eight-point navigational star.
    for (int32 I = 1; I < 8; ++I)
    {
        const float U = float(I);
        const float V = U + 1.f;
        const float A = .63f * Unit((8.f - U) / 2.f);
        const float B = .63f * Unit((8.f - V) / 2.f);
        M.QuadC(W.On(U, 4.f - A, 2.1f), W.On(V, 4.f - B, 2.1f),
                W.On(V, 4.f, 2.1f), W.On(U, 4.f, 2.1f),
                C.InkBlue, C.InkBlue, C.Ocean, C.InkBlue);
        M.QuadC(W.On(U, 4.f, 2.1f), W.On(V, 4.f, 2.1f),
                W.On(V, 4.f + B, 2.1f), W.On(U, 4.f + A, 2.1f),
                C.InkBlue, C.Ocean, C.InkBlue, C.InkBlue);
        M.Quad(W.On(U, 4.98f, 1.4f), W.On(V, 4.98f, 1.4f),
               W.On(V, 5.14f, 1.4f), W.On(U, 5.14f, 1.4f), C.Bronze);
        if (I == 1 || I == 2 || I == 5 || I == 6)
        {
            M.QuadC(W.On(U + .15f, 4.f, 6.f), W.On(U + .48f, 3.78f, 6.f),
                    W.On(U + .9f, 4.f, 6.f), W.On(U + .48f, 4.22f, 6.f), C.Gold, C.Pearl, C.Gold, C.Glow);
        }
    }

    auto Seal = [&W](float R, float A, float Lift)
    {
        return W.On(4.06f + .81f * R * FMath::Cos(A), 3.91f + 1.57f * R * FMath::Sin(A), Lift);
    };
    const FVector Centre = Seal(0.f, 0.f, 10.f);
    constexpr int32 Count = 20;
    for (int32 I = 0; I < Count; ++I)
    {
        const float A = Turn * float(I) / Count;
        const float B = Turn * float(I + 1) / Count;
        M.TriC(Centre, Seal(1.f, A, 5.4f), Seal(1.f, B, 5.4f), C.Ocean, C.InkBlue, C.InkBlue);
        M.QuadC(Seal(1.04f, A, 5.7f), Seal(1.04f, B, 5.7f), Seal(.92f, B, 6.6f), Seal(.92f, A, 6.6f),
                C.Gold, C.Gold, C.Pearl, C.Pearl);
    }
    for (int32 I = 0; I < 8; ++I)
    {
        const float A = Turn * float(I) / 8.f;
        const FVector Tip = Seal(I % 2 ? .50f : .868f, A, 11.f);
        M.TriC(Centre, Seal(.262f, A - .3927f, 11.f), Tip, C.Pearl, C.Gold, C.Gold);
        M.TriC(Centre, Tip, Seal(.262f, A + .3927f, 11.f), C.Pearl, C.Pearl, C.Glow);
    }
}

static void Horn(FFoldMesh& M, const FFan& W, const FFoldLeaf& C)
{
    // The two curled cephalic lobes distinguish the manta from a glider.
    const FVector Root = W.On(1.62f, .88f, 1.f);
    FVector L = Root, R = Root, Spine = Root;
    for (int32 I = 0; I <= 8; ++I)
    {
        const float F = float(I) / 8.f;
        const float Curl = FMath::Sin(F * 2.86f);
        const FVector P = Root + W.Scale * FVector(79.f * F, W.Side * (35.f * Curl - 9.f * F),
                                                    51.f * F * F + 7.f * F * FMath::Sin(4.f * W.Time));
        const FVector Width = FVector(0.f, W.Side * W.Scale * 19.f * (1.f - F * F), 0.f);
        const FVector Peak = P + FVector::UpVector * (W.Scale * 13.f * (1.f - F));
        if (I > 0)
        {
            M.QuadC(L, P - Width, Peak, Spine, C.Amber, C.Gold, C.Glow, C.Saffron);
            M.QuadC(Spine, Peak, P + Width, R, C.Gold, C.Pearl, C.Glow, C.Saffron);
            M.QuadC(R, P + Width, P - Width, L, C.Bronze, C.Amber, C.Coral, C.Bronze);
        }
        L = P - Width;
        R = P + Width;
        Spine = Peak;
    }
    M.QuadC(W.On(1.94f, 1.2f, 3.f), W.On(2.48f, .74f, 3.f), W.On(2.83f, 1.15f, 3.f),
            W.On(2.39f, 2.16f, 3.f), C.InkBlue, C.Ocean, C.InkBlue, C.Bronze);
    M.Quad(W.On(2.19f, 1.22f, 5.f), W.On(2.42f, .98f, 5.f), W.On(2.62f, 1.22f, 5.f),
           W.On(2.42f, 1.73f, 5.f), C.Gem);
}

static void Gills(FFoldMesh& M, const FFan& W, const FFoldLeaf& C)
{
    for (int32 I = 0; I < 3; ++I)
    {
        const float Across = 2.04f + 1.24f * I;
        const FVector Root = W.On(Across, 5.72f, -1.6f);
        const float Length = (253.f - 36.f * I) * W.Scale * W.Open;
        FVector L = Root, R = Root;
        for (int32 J = 0; J <= 13; ++J)
        {
            const float F = float(J) / 13.f;
            const float Wave = W.Time * 5.8f - F * 7.2f + I * .83f;
            const float Y = W.Side * W.Scale * F * (19.f + 13.f * I + 23.f * FMath::Sin(Wave));
            const float H = W.Scale * F * (-35.f + 19.f * FMath::Cos(Wave + W.Side));
            const FVector P = Root + FVector(-Length * F, Y, H);
            const float Width = W.Scale * (9.6f - 1.38f * I) * (1.f - F * F);
            const FVector Cross = FVector(0.f, W.Side * Width, Width * .74f * FMath::Sin(Wave));
            if (J > 0)
            {
                const FColor Colour = I == 1 ? C.Coral : C.Saffron;
                const FColor Silk = Mix(Colour, C.Pearl, F);
                const FColor LastSilk = Mix(Colour, C.Pearl, F - 1.f / 13.f);
                M.QuadC(L, P - Cross, P + Cross, R, LastSilk, Silk, C.Glow, C.Glow);
            }
            L = P - Cross;
            R = P + Cross;
        }
    }
}

static void Rudder(FFoldMesh& M, const FFan& W, const FFoldLeaf& C)
{
    const FVector Root = W.On(0.f, 4.55f, -4.f);
    FVector L = Root, R = Root, Crest = Root, Keel = Root;
    for (int32 I = 0; I <= 16; ++I)
    {
        const float F = float(I) / 16.f;
        const float Wave = W.Time * 4.3f - F * 6.13f;
        const float Length = W.Scale * (440.f * W.Open);
        const float Y = W.Scale * 29.f * F * F * FMath::Sin(Wave);
        const float Z = W.Scale * F * (-37.f + 29.f * FMath::Sin(.8f * Wave + .8f));
        const FVector P = Root + FVector(-Length * F, Y, Z);
        const float Barb = 18.f * Unit(1.f - FMath::Abs(F - .837f) * 7.f);
        const float Width = W.Scale * (31.f * FMath::Square(1.f - F) + Barb + 1.4f);
        const FVector Cross = FVector(0.f, Width, .22f * Width * FMath::Sin(Wave));
        const FVector Ridge = P + FVector::UpVector * (.5f * Width);
        const FVector Bottom = P - FVector::UpVector * (.44f * Width);
        if (I > 0)
        {
            M.QuadC(L, P - Cross, Ridge, Crest, C.Amber, C.Amber, C.Glow, C.Glow);
            M.QuadC(Crest, Ridge, P + Cross, R, C.Pearl, C.Pearl, C.Coral, C.Coral);
            M.QuadC(R, P + Cross, Bottom, Keel, C.Gold, C.Amber, C.Bronze, C.Bronze);
            M.QuadC(Keel, Bottom, P - Cross, L, C.Bronze, C.Amber, C.Coral, C.Amber);
            const FVector Lift = FVector::UpVector * (.082f * Width + .72f * W.Scale);
            if (I < 13)
            {
                M.QuadC(Between(Crest, L, .13f) + Lift, Between(Ridge, P - Cross, .13f) + Lift,
                        Between(Ridge, P + Cross, .13f) + Lift, Between(Crest, R, .13f) + Lift,
                        C.InkBlue, C.InkBlue, C.InkBlue, C.InkBlue);
            }
        }
        L = P - Cross;
        R = P + Cross;
        Crest = Ridge;
        Keel = Bottom;
    }
}

static void Saddle(FFoldMesh& M, const FFan& W, const FFoldLeaf& C)
{
    for (int32 J = 1; J < 6; ++J)
    {
        const float U = float(J);
        const float A = (J == 1 ? .11f : .91f);
        const float B = (J == 5 ? .03f : .91f);
        M.QuadC(W.On(0.f, U, .78f), W.On(A, U, .78f), W.On(B, U + 1.f, .78f), W.On(0.f, U + 1.f, .78f),
                C.InkBlue, C.Ocean, C.InkBlue, C.InkBlue);
        M.QuadC(W.On(A, U, 1.2f), W.On(A + .13f, U, 1.2f), W.On(B + .13f, U + 1.f, 1.2f),
                W.On(B, U + 1.f, 1.2f), C.Pearl, C.Gold, C.Gold, C.Glow);
        if (J > 1 && J < 5)
        {
            M.Tri(W.On(.62f, U + .14f, 1.7f), W.On(.79f, U + .44f, 1.7f), W.On(.62f, U + .77f, 1.7f), C.Gold);
        }
    }
}

static void Glints(FFoldMesh& M, const FFan& W, const FFoldLeaf& C)
{
    for (int32 I = 0; I < 3; ++I)
    {
        const float Size = W.Scale * 14.f * FMath::Square(Unit(FMath::Sin(6.6f * W.Time + 2.12f * I)));
        if (Size < .45f) continue;
        const FVector P = W.On(4.1f + 2.31f * I, I == 0 ? 3.86f : 2.91f, I == 0 ? 13.f : 5.f);
        const FVector A = FVector::UpVector * Size;
        const FVector B = FVector(0.f, Size * 1.28f, 0.f);
        M.Quad(P - A, P - .12f * B, P + A, P + .12f * B, C.Pearl);
        M.Quad(P - B, P - .13f * A, P + B, P + .13f * A, C.Glow);
    }
}
}

void DrawFoldRay(FFoldMesh& Mesh, float Time, float Amount)
{
    using namespace FoldRayArt;
    if (Amount < .005f) return;
    const FFoldLeaf Leaf;
    for (float Sign : {-1.f, 1.f})
    {
        const FFan Wing(Sign, Time, Unit(Amount));
        Plates(Mesh, Wing, Leaf);
        Inlay(Mesh, Wing, Leaf);
        Horn(Mesh, Wing, Leaf);
        Gills(Mesh, Wing, Leaf);
        Saddle(Mesh, Wing, Leaf);
        Glints(Mesh, Wing, Leaf);
        if (Sign > 0.f) Rudder(Mesh, Wing, Leaf);
    }
}
