#include "FoldPearl.h"

namespace FoldPearlArt
{
using V = FVector;
using H = uint32;
constexpr float Turn = 6.28318530718f, Phi = 2.39996323f;
constexpr H
    Coal = 0x45152C, Lacquer = 0x74142B, Wine = 0xA01727, Red = 0xD82320,
    Poppy = 0xFF3720, Fire = 0xFF621B, Orange = 0xFF8D1F, Ochre = 0xD04818,
    Amber = 0xFFB831, Leaf = 0xFFDB52, Light = 0xFFEC8F, Cream = 0xFFF6CB,
    White = 0xFFFFF0, Night = 0x193A50, Sea = 0x2F828C, Glass = 0x91E0D5;

static float Sin(float X) { return FMath::Sin(X); }
static float Cos(float X) { return FMath::Cos(X); }
static float Unit(float X) { return FMath::Clamp(X, 0.f, 1.f); }
static float Smooth(float A, float B, float X)
{
    const float T = Unit((X - A) / (B - A));
    return T * T * (3.f - 2.f * T);
}
static float Mix(float A, float B, float T) { return A + (B - A) * T; }
static V Along(const V& A, const V& B, float T) { return A + (B - A) * T; }
static V Radial(float Angle) { return V(0, Cos(Angle), Sin(Angle)); }
static V Polar(float X, float Radius, float Angle) { return V(X, Radius * Cos(Angle), Radius * Sin(Angle)); }
static H Tint(H A, H B, float Amount)
{
    const auto C = Fold::Mix(Fold::Ink(A), Fold::Ink(B), Amount);
    return (H(C.R) << 16) | (H(C.G) << 8) | H(C.B);
}

// Every effect works directly in local coordinates. In particular, resizing
// a bird here cannot rescale a road, character or particle drawn after it.
struct Sheet
{
    FFoldMesh& Mesh;
    float Scale;
    void T(const V& A, const V& B, const V& C, H Color) const
    {
        Mesh.Tri(A * Scale, B * Scale, C * Scale, Fold::Ink(Color));
    }
    void Q(const V& A, const V& B, const V& C, const V& D, H Color) const
    {
        Mesh.Quad(A * Scale, B * Scale, C * Scale, D * Scale, Fold::Ink(Color));
    }
    void Kite(const V& A, const V& B, const V& C, const V& D, H Upper, H Under) const
    {
        T(A, B, C, Upper);
        T(A, C, D, Under);
    }
    void Foil(const V& P, const V& Ax, const V& Across, H Lit, H Shadow) const
    {
        Kite(P - Ax, P + Across, P + Ax, P - Across, Lit, Shadow);
    }
};

// A molten core, split into curved orange wedges. The darkest red sits on
// the horizon of the ball, leaving the centre white-hot even against fog.
static void Sun(const Sheet& G, float Time, float Heat)
{
    constexpr int Count = 14;
    constexpr float Step = Turn / Count;
    const float Clock = Time * .93f;
    const H Dark = Tint(Lacquer, Red, Heat);
    const H Mid = Tint(Red, Fire, Heat);
    const H Bright = Tint(Fire, Amber, Heat);
    const H Yellow = Tint(Orange, Leaf, Heat);
    const H Glow = Tint(Leaf, Cream, Heat);
    const H Hot = Tint(Light, White, Heat);
    const V Face(-1.035, 0, 0), Rear(1.14, 0, 0);
    const auto Stack = [&](int I, V* P)
    {
        const float A = Clock + (I % Count) * Step;
        const float Odd = float(I & 1);
        const float Flicker = Sin(Time * 5.3f + (I % Count) * Phi);
        P[0] = Polar(-.995f, .167f + Odd * .064f, A - .37f);
        P[1] = Polar(-.863f, .41f + Odd * .13f + .035f * Flicker, A - .14f);
        P[2] = Polar(-.618f, .737f + Odd * .071f, A + .145f);
        P[3] = Polar(-.314f, .937f + .022f * Flicker, A + .31f);
        P[4] = Polar(.035f, 1.f + .018f * Flicker, A + .45f);
        P[5] = Polar(.615f, .814f, A + .66f);
    };
    V Line[2][6];
    Stack(0, Line[0]);
    for (int I = 0; I < Count; ++I)
    {
        V* A = Line[I & 1];
        V* B = Line[(I + 1) & 1];
        Stack(I + 1, B);
        const bool Odd = (I & 1) != 0;
        G.T(Face, A[0], B[0], Odd ? White : Hot);
        G.Kite(A[0], B[0], B[1], A[1], Odd ? Hot : Glow, Odd ? Glow : Yellow);
        G.Kite(A[1], B[1], B[2], A[2], Odd ? Yellow : Bright, Odd ? Bright : Mid);
        G.Kite(A[2], B[2], B[3], A[3], Odd ? Yellow : Mid, Odd ? Mid : Dark);
        G.Kite(A[3], B[3], B[4], A[4], Odd ? Dark : Mid, Odd ? Lacquer : Dark);
        G.Kite(A[4], B[4], B[5], A[5], Odd ? Mid : Dark, Odd ? Bright : Wine);
        G.T(A[5], B[5], Rear, Odd ? Fire : Red);
        if (Odd)
        {
            // A thin fissure forks over two folds toward the rim.
            const V Lip(-.027, 0, 0);
            const V K0 = Along(A[1], B[1], .24f) + Lip;
            const V K1 = Along(A[2], B[2], .64f) + Lip;
            const V K2 = Along(A[2], B[2], .84f) + Lip;
            G.T(K0, K1, K2, Hot);
            G.T(K1, K2, Along(A[3], B[3], .35f) + Lip, Glow);
            G.T(K1, Along(K1, K2, .48f), Along(B[2], B[3], .42f) + Lip, Yellow);
        }
    }
    // Split paper flames peel away from the shoulder of the fireball. The
    // longest points stream in +X, away from the incoming player's camera.
    for (int I = 0; I < 11; ++I)
    {
        const float A = Turn * I / 11.f - Time * 1.38f;
        const float W = Sin(7.1f * Time + I * Phi);
        const float Ht = .12f * Sin(I * 4.3f + 4.2f * Time);
        const V Root = Polar(.05f, .905f, A - .19f);
        const V Back = Polar(.37f, .87f, A + .31f);
        const V Bow = Polar(.47f, 1.115f + Ht, A - .055f);
        const V Peak = Polar(.86f, 1.32f + .16f * W, A + .38f);
        const V Fold = Polar(.38f, 1.058f, A + .173f);
        const V Tip = Polar(2.65f + .77f * W, .795f - Ht, A + .85f);
        G.T(Root, Bow, Fold, Bright);
        G.T(Root, Fold, Back, Red);
        G.T(Bow, Peak, Fold, I % 2 ? Mid : Orange);
        G.T(Fold, Peak, Tip, I % 2 ? Red : Fire);
        G.T(Back, Fold, Tip, Dark);
        G.T(Back, Tip, Polar(1.31f, .5f, A + .68f), Ochre);
    }
    for (int I = 0; I < 7; ++I)
    {
        const float A = Turn * I / 7.f + Time * .59f;
        const float Flow = Sin(I * 2.1f + Time * 6.2f);
        const V Root = Polar(.51f, .73f, A);
        const V Edge = Polar(1.45f, .91f + .12f * Flow, A + .27f);
        const V Spine = Polar(1.08f, .53f, A + .57f);
        const V Tip = Polar(3.85f + .92f * Flow, .315f + .19f * Flow, A + .91f);
        G.Kite(Root, Edge, Tip, Spine, I % 2 ? Fire : Bright, I % 2 ? Amber : Mid);
        G.Kite(Spine, Edge, Tip, V(2, 0, 0), I % 2 ? Glow : Mid, Red);
    }
}

// Two cut brass hoops orbit in different planes. A true conic projection
// keeps the core clear instead of laying opaque lines over the incoming cue.
static void Orrery(const Sheet& G, float Time, float Heat)
{
    for (int Band = 0; Band < 2; ++Band)
    {
        const float Azimuth = Time * (Band ? -.8f : 1.09f) + Band * 1.43f;
        const float Tilt = Band ? .58f : .43f;
        const V U = Radial(Azimuth), W = Radial(Azimuth + 1.5707963f) * Cos(Tilt) + V(Sin(Tilt), 0, 0);
        const float Angle = Time * (Band ? -1.16f : 1.82f);
        const float Radius = (Band ? 1.365f : 1.183f) + .017f * Sin(Time * 5.1f);
        const float Breadth = Band ? .028f : .047f;
        const auto At = [&](float A, float R) { return (U * Cos(A) + W * Sin(A)) * R; };
        for (int Arm = 0; Arm < 4; ++Arm)
        {
            const float A = Angle + Arm * Turn / 4.f;
            for (int K = 0; K < 6; ++K)
            {
                const float A0 = A + .2075f * K, A1 = A0 + .2075f;
                const float D = Breadth * (1.f - K * .131f);
                G.Q(At(A0, Radius - D), At(A1, Radius - D * .85f),
                    At(A1, Radius + D * .85f), At(A0, Radius + D),
                    (K < 2 || !Band) ? Tint(Leaf, White, Heat) : Orange);
            }
            const V Centre = At(A - .125f, Radius);
            const V Axis = At(A - .125f, Band ? .075f : .106f);
            const V Tangent = At(A + 1.4458f, .055f);
            G.Foil(Centre, Axis, Tangent, White, Amber);
        }
    }
    for (int K = 0; K < 21; ++K)
    {
        const float U = FMath::Frac(FMath::Abs(Time * .95f + K * .618034f));
        const float A = K * Phi + Time * .7f + U * 1.15f;
        const float D = .036f + .058f * Sin(U * 3.14159265f);
        const V P = Polar(.41f + U * 4.1f, 1.24f + .49f * U + .12f * Sin(A * 5.f), A);
        G.Foil(P, V(2.6 * D, 0, 0) + Radial(A + .44f) * D,
               Radial(A + 1.57f) * (D * .48f), K % 3 ? Leaf : White, Orange);
    }
}


// Eight mirrors of folded brass and blue enamel. The annulus opens outwards,
// exposing the player and the next obstacle through its empty centre.
static void Reflect(const Sheet& G, float Time, float T, bool Perfect)
{
    const float R = (Perfect ? 263.f : 233.f) * (1.f - .78f * (1.f - T) * (1.f - T) * (1.f - T));
    const float Stay = 1.f - Smooth(.45f, 1.f, T);
    const float Weight = (.55f + .45f * Smooth(0.f, .15f, T)) * Stay;
    const float Twist = Time * .38f + .68f * (1.f - (1.f - T) * (1.f - T));
    const float Arc = .387f * (.06f + .94f * Stay);
    const H Shine = Perfect ? White : Light;
    const H Lip = Perfect ? Leaf : Amber;
    const H Field = Perfect ? Cream : Glass;
    if (Weight > .007f)
    {
        for (int K = 0; K < 8; ++K)
        {
            const float A = Twist + K * Turn / 8.f;
            const float Width = R * .035f * Weight;
            for (int J = 0; J < 4; ++J)
            {
                const float A0 = A + Arc * (.5f * J - 1.f), A1 = A0 + .5f * Arc;
                G.Q(Polar(0, R - Width, A0), Polar(0, R - Width, A1),
                    Polar(0, R + Width, A1), Polar(0, R + Width, A0), J < 2 ? Shine : Lip);
                const float Inner = R * .785f;
                G.Q(Polar(22, Inner, A0), Polar(22, Inner, A1),
                    Polar(22, Inner + .68f * Width, A1), Polar(22, Inner + .68f * Width, A0),
                    Perfect ? Light : Glass);
                if (Perfect)
                {
                    const float Orbit = R * 1.115f;
                    const float B = A0 - 2 * Twist;
                    G.Q(Polar(12, Orbit, B), Polar(12, Orbit, B + Arc * .5f),
                        Polar(12, Orbit + Width * .55f, B + Arc * .5f),
                        Polar(12, Orbit + Width * .55f, B), J & 1 ? Leaf : Cream);
                }
            }
            const V N = Radial(A), Tan = Radial(A + 1.5707963f);
            const V C = N * R - V(8, 0, 0);
            const float Big = (K & 1) ? .72f : 1.f;
            const float Size = R * Weight * Big;
            const V Apex = C + N * (.305f * Size), Foot = C - N * (.27f * Size);
            const V L = C - Tan * (.137f * Size), D = C + Tan * (.137f * Size);
            const V Ridge = C - V(.105f * Size, 0, 0);
            G.T(L, Apex, Ridge, Shine);
            G.T(Ridge, Apex, D, Lip);
            G.T(D, Foot, Ridge, Orange);
            G.T(Foot, L, Ridge, Perfect ? Red : Sea);
            const V Top = C + N * (.215f * Size) - V(.070f * Size, 0, 0);
            const V Bottom = C - N * (.19f * Size) - V(.070f * Size, 0, 0);
            const V Centre = C - V(.136f * Size, 0, 0);
            const V M1 = Centre - Tan * (.084f * Size), M2 = Centre + Tan * (.084f * Size);
            G.T(Top, M1, Centre, Perfect ? Light : Sea);
            G.T(Top, M2, Centre, Field);
            G.T(Bottom, M1, Centre, Perfect ? Fire : Night);
            G.T(Bottom, M2, Centre, Perfect ? Amber : Sea);
            G.T(Top, Centre - V(.01f * Size, 0, 0), Along(M1, M2, .77f) - V(.01f * Size, 0, 0), White);
            const V Front = Centre - V(.025f * Size, 0, 0);
            G.Foil(Front, N * (.067f * Size), Tan * (.039f * Size),
                   Perfect ? Red : Light, Perfect ? Fire : White);
            for (int S : {-1, 1})
            {
                const V Peak = C + (N * .14 + Tan * (S * .268)) * Size;
                const V Side = S < 0 ? L : D;
                G.T(Peak, Side, Along(Side, Apex, .34f), Shine);
                G.T(Peak, Side, Along(Side, Foot, .24f), Lip);
            }
            const float Gap = A + .392699f;
            const V BigStar = Polar(11, R * .871f, Gap);
            G.Foil(BigStar, Radial(Gap) * (.092f * Size), Radial(Gap + 1.57f) * (.032f * Size), White, Lip);
            if (Perfect)
            {
                const V Point = Polar(-8, R * 1.12f, Gap);
                G.Foil(Point, Radial(Gap) * (.138f * Size), Radial(Gap + 1.57f) * (.019f * Size), White, Leaf);
                G.Foil(Point, Radial(Gap) * (.017f * Size), Radial(Gap + 1.57f) * (.071f * Size), Leaf, White);
            }
        }
    }
    const int Count = Perfect ? 42 : 27;
    for (int K = 0; K < Count; ++K)
    {
        const float Seed = FMath::Frac(K * .32471795f);
        const float U = Unit((T - .115f * Seed) / (1.f - .115f * Seed));
        const float Spread = 1.f - (1.f - U) * (1.f - U);
        const float Size = (4.f + 12.f * Seed) * Sin(U * 3.14159265f);
        if (Size < .32f) continue;
        const float A = K * Phi + (.16f + .42f * Seed) * U;
        const float D = Mix(51.f, 236.f + 79.f * Seed, Spread) * (Perfect ? 1.f : .92f);
        const V P = Polar((Seed * 290 - 67) * U, D, A) - V(0, 0, U * U * 24);
        const float Spin = Time * (7.f + Seed * 5.f) + K;
        G.Foil(P, Radial(A + .43f * Sin(Spin)) * (1.34 * Size),
               V(.35 * Sin(Spin), -.46 * Sin(A), .46 * Cos(A)) * Size,
               K % 3 ? Shine : Orange, K & 1 ? Lip : Fire);
    }
}


struct Firebird
{
    const Sheet& G;
    float Time, Phase;
    bool Perfect;
    float Stroke;
    H Glow, Honey, Blaze;

    Firebird(const Sheet& Ink, float Clock, float T, bool Special)
        : G(Ink), Time(Clock), Phase(T), Perfect(Special),
          Stroke(1.81f * Turn * T + .36f), Glow(Special ? White : Light),
          Honey(Special ? Light : Leaf), Blaze(Special ? Amber : Orange) {}

    // The elbow leads the wrist, then the long primary feathers flex.
    // Each section uses the same continuous bend at its shared vertices.
    V WingPoint(const V& A, int Side) const
    {
        const float U = float(A.Y / 700.);
        const float Lag = U * .93f - .00078f * float(A.X);
        const float Beat = Cos(Stroke - Lag);
        const float Rotate = Sin(Stroke - Lag);
        const float Bank = Side * .042f * Sin(Phase * Turn);
        return V(A.X - 43 * U * U * Rotate,
                 Side * A.Y * (1. - .032 * Beat * Beat),
                 A.Z + A.Y * (.288f * Beat + Bank) + 22 * U * U * Sin(Stroke * 1.43f - Lag));
    }

    void Wing(int Side) const
    {
        // Upper edge, notches between primary vanes, and lower edge.
        // Shared root points close the entire fan even during the downstroke.
        static const V Roots[] =
        {
            V(62, 378, 132), V(18, 343, 113), V(-7, 311, 91),
            V(-28, 274, 74), V(-36, 225, 60), V(-51, 171, 40),
            V(-62, 122, 25), V(-73, 84, 13), V(-86, 42, -5)
        };
        static const V Cuts[] =
        {
            V(76, 424, 145), V(-12, 551, 151), V(-48, 517, 86),
            V(-93, 452, 33), V(-106, 382, -11), V(-131, 299, -35),
            V(-143, 215, -46), V(-149, 142, -43), V(-153, 64, -32)
        };
        static const V Blades[] =
        {
            V(-88, 714, 293), V(-160, 680, 199), V(-223, 632, 104),
            V(-278, 557, 17), V(-318, 478, -55), V(-345, 379, -111),
            V(-315, 259, -131), V(-273, 155, -121)
        };
        const auto W = [&](const V& Pt) { return WingPoint(Pt, Side); };
        for (int K = 0; K < 8; ++K)
        {
            const V Root = W(Roots[K]), Base = W(Roots[K + 1]);
            const V Shoulder = W(Cuts[K]), Notch = W(Cuts[K + 1]);
            V Tip = W(Blades[K]);
            Tip.Z += (6 + 1.6 * K) * Sin(Time * 14.f - .74f * K + Side * .24f);
            const V Spine = Along(Root, Tip, .52f) + V(-42, -Side * 4, -4);
            const bool Even = (K & 1) == 0;
            G.T(Root, Shoulder, Spine, Even ? Blaze : Fire);
            G.T(Shoulder, Tip, Spine, Even ? Honey : Blaze);
            G.T(Tip, Notch, Spine, Even ? Poppy : Red);
            G.T(Notch, Base, Spine, Even ? Red : Wine);
            G.T(Root, Base, Spine, Even ? Fire : Poppy);
            const V Foil(-3.5, 0, 0);
            const V A = Along(Spine, Notch, .36f) + Foil;
            G.T(Spine + Foil, Tip + Foil, A, Even ? Glow : Honey);
            G.T(Spine + Foil, A, Along(Spine, Base, .73f) + Foil, Even ? Amber : Fire);
            G.T(Shoulder + Foil, Tip + Foil, Along(Shoulder, Spine, .24f) + Foil, Glow);
            // A second cut in the trailing edge leaves an individual fork
            // of fire beneath each of the big flight feathers.
            const V Fork = Along(Notch, Tip, .55f) + V(-66, Side * 27, -28);
            G.T(A, Fork, Notch, Even ? Orange : Fire);
            G.T(Along(Spine, Tip, .43f) + Foil, A, Fork, Even ? Red : Wine);
            if (Perfect)
            {
                G.T(Tip, Tip + V(-29, Side * 16, 14), Along(Tip, Shoulder, .28f), White);
                const V Spark = Along(Fork, Tip, .4f) + V(-63, Side * 39, -16);
                G.Foil(Spark, V(-17, Side * 13, 4), V(1, Side * 2, -5), Cream, Leaf);
            }
        }

        // Armoured shoulder and a second fan of smaller, gold-edged coverts.
        static const V Leading[] =
        {
            V(43, 398, 142), V(49, 351, 160), V(64, 304, 177),
            V(73, 256, 170), V(78, 210, 153), V(70, 168, 124),
            V(65, 123, 99), V(63, 80, 73), V(52, 40, 55)
        };
        for (int K = 0; K < 8; ++K)
        {
            const V A = W(Leading[K]), B = W(Leading[K + 1]);
            const V C = W(Roots[K + 1]), D = W(Roots[K]);
            const V Peak = Along(D, A, .42f) + V(-26, 0, -2);
            const V Next = Along(C, B, .42f) + V(-26, 0, -2);
            G.Kite(A, B, Next, Peak, K < 4 ? Glow : Honey, K < 4 ? Honey : Blaze);
            G.Kite(Peak, Next, C, D, K & 1 ? Red : Poppy, K & 1 ? Wine : Red);
            const V Blade = D + (D - C) * .79 + V(-68, Side * (50 - K * 2), -48);
            const V Spine = Peak + V(-46, Side * 13, -24);
            G.T(Next, Peak, Spine, K & 1 ? Fire : Blaze);
            G.T(Peak, Spine, Blade, K & 1 ? Honey : Glow);
            G.T(Next, Spine, Blade, K & 1 ? Poppy : Red);
            G.T(C, Next, Blade, Wine);
            if (Perfect)
            {
                const V Curl = A + V(-43, Side * (39 + 38 * Sin(Phase * 3.14f)), 34 + K * 2);
                G.T(A, B, Curl, K & 1 ? Amber : Cream);
                G.T(A, Curl, Peak, K & 1 ? Leaf : Orange);
            }
        }
        G.T(W(Leading[0]), W(Roots[0]), W(Cuts[0]), Glow);
        G.T(W(Leading[8]), W(Roots[8]), V(-135, Side * 22, -7), Wine);
        // Long arcing bow from the wrist sweeps up over the outermost blade.
        const V Shoulder = W(Leading[2]), Hinge = W(Cuts[0]);
        const V Apex = W(V(54, 553, 236)), End = W(Blades[0]);
        G.T(Shoulder, Hinge, Apex, Blaze);
        G.T(Hinge, Apex, End, Fire);
        G.T(Shoulder, Apex, W(V(59, 492, 198)), Honey);
        G.T(Hinge + V(-3, 0, 0), End, Along(Apex, Hinge, .39f) + V(-5, 0, 0), Light);
    }

    void Body() const
    {
        const float Breath = Sin(Stroke);
        // x, height, lateral and vertical radii along the spine.
        const float Bands[][4] =
        {
            {-167, -22, 23, 16}, {-101, -2, 48, 29}, {-35, 21, 66, 51},
            {48, 42, 61, 62}, {102, 78, 43, 44}, {133, 126, 30, 37},
            {161, 159, 43, 45}, {198, 159, 34, 28}
        };
        V Last[8];
        for (int I = 0; I < 8; ++I)
        {
            V Ring[8];
            for (int K = 0; K < 8; ++K)
            {
                const float A = K * Turn / 8.f;
                Ring[K] = V(Bands[I][0], Bands[I][2] * Cos(A),
                            Bands[I][1] + Bands[I][3] * Sin(A) + I * .88f * Breath);
            }
            for (int K = 0; K < 8; ++K)
            {
                const int J = (K + 1) & 7;
                if (I == 0)
                {
                    G.T(Ring[K], Ring[J], V(-192, 0, -27), K < 4 ? Red : Lacquer);
                }
                else
                {
                    const H Upper = (K == 1 || K == 2) ? Honey : Poppy;
                    const H Dark = (K == 5 || K == 6) ? Lacquer : Red;
                    G.Kite(Last[K], Last[J], Ring[J], Ring[K],
                           K < 4 ? Upper : Wine, K < 4 ? (I > 5 ? Blaze : Fire) : Dark);
                }
                if (I == 7)
                {
                    const V Tip(264, 0, 138 + 6 * Breath);
                    G.T(Ring[K], Ring[J], Tip, K < 4 ? (K == 1 ? Glow : Leaf) : Ochre);
                }
            }
            for (int K = 0; K < 8; ++K) Last[K] = Ring[K];
        }

        // Three curled crest feathers give the head a distinct outline from
        // the rear, even when the gold beak is hidden by the turn.
        for (int I = -1; I <= 1; ++I)
        {
            const float S = float(I);
            const V Root(150, 18 * S, 170 + Breath * 6);
            const V A = Root + V(-31, -20 + S * 13, 49);
            const V B = Root + V(-31,  20 + S * 13, 49);
            const V Edge = Root + V(-62, S * 22, 52);
            const V Tip(-5 - 28 * FMath::Abs(S), 81 * S,
                        319 - 46 * FMath::Abs(S) + 14 * Sin(Stroke - S));
            G.Kite(Root, A, Edge, B, Poppy, Red);
            G.Kite(Edge, A, Tip, B, Honey, Fire);
            G.T(Edge + V(-4, 0, 0), Tip, Along(Edge, A, .46f) + V(-3, 0, 0), Glow);
        }
        for (int S : {-1, 1})
        {
            const V Brow(199, 32 * S, 168 + Breath * 6);
            const V Cheek(142, 45 * S, 141 + Breath * 6);
            const V Flare(37, 106 * S, 217 + Breath * 12);
            const V Mask(166, 44 * S, 184 + Breath * 6);
            G.Kite(Brow, Cheek, Flare, Mask, Poppy, Blaze);
            G.T(Brow + V(0, S * 5, -3), Cheek + V(0, S * 6, 12), Mask + V(0, S * 10, -4), Coal);
            G.T(Brow + V(0, S * 9, -2), Cheek + V(14, S * 11, 14),
                Mask + V(0, S * 12, -11), Glow);
            G.T(Cheek, Flare, V(66, 69 * S, 131), Red);
            G.T(Cheek, V(44, 78 * S, 104), V(93, 26 * S, 189), Fire);
            G.T(V(99, 7 * S, 129), V(62, 48 * S, 146), V(-62, 2 * S, 52), Honey);
            G.T(V(62, 48 * S, 146), V(17, 74 * S, 125), V(-62, 2 * S, 52), Blaze);
            const V Tip(-167, 0, -11), High(-46, S * 128, 100);
            G.T(V(-83, 0, 58), High, Tip, Red);
            G.T(V(-105, 0, 48), High, V(-92, S * 65, 39), Glow);
            G.T(V(-105, 0, 48), V(-92, S * 65, 39), Tip, Leaf);
            G.T(V(-160, S * 15, 9), V(-126, S * 62, 29), V(-160, S * 21, -15), Fire);
        }
        const V Jewel(-154, 0, 32);
        G.Foil(Jewel, V(26, 0, 59), V(0, 30, 0), Wine, Red);
        G.Foil(Jewel - V(6, 0, 0), V(16, 0, 41), V(0, 19, 0), Cream, Amber);
        G.Foil(Jewel - V(10, 0, 0), V(9, 0, 23), V(0, 8, 0), White, Glow);
    }

    V TrainPoint(int Side, float U) const
    {
        const bool Middle = Side == 0;
        const float Open = .51f + .49f * Smooth(.015f, .33f, Phase);
        const float Wave = Sin(Time * 10.5f - 7.8f * U + Side * 1.72f);
        const float Tip = Sin(Time * 6.75f - U * 5.2f + Side * .96f);
        const float Splay = (Middle ? 0.f : 312.f) * Sin(U * 1.89f);
        const float Drew = U * (2.f - U);
        const float Curl = Sin(U * 6.2831853f);
        return V(-114 - U * Open * (Middle ? 922 : 761) + 23 * U * Wave,
                 Side * (19 + Splay + 29 * Curl) + Drew * (32 * Wave + 26 * Tip),
                 -14 - U * (Middle ? 427 : 293) - 56 * Sin(U * 3.14159265f)
                     + Drew * (29 * Tip + 19 * Cos(Stroke - U * 6.25f)));
    }

    void Train(int Side) const
    {
        // A narrow gold shaft and two folded barbs form each of the three
        // long plumes. The shaft follows the tangent of the travelling wave,
        // keeping it legible as the bird sails up and away from the player.
        constexpr int Count = 19;
        const bool Middle = Side == 0;
        V Old[5], TraceL, TraceR;
        V Mid = TrainPoint(Side, 0), Prior = Mid;
        for (int K = 0; K <= Count; ++K)
        {
            const float U = K / float(Count);
            const V Next = TrainPoint(Side, (K + 1) / float(Count));
            const V D = Next - Prior;
            const V Cross = V(0, FMath::Max(18., -D.Z - .12 * D.X), .75 * D.Y).GetSafeNormal();
            const float Wave = Sin(Time * 9.6f - U * 9.1f + Side * 1.31f);
            const float Width = (Middle ? 46.f : 38.f)
                              * (.74f + .22f * Wave + .54f * Smooth(.58f, .79f, U))
                              * (1.f - Smooth(.786f, 1.f, U));
            const V Pleat(-.60f * Width, 0, 0);
            const V Row[5] =
            {
                Mid - Cross * Width,
                Mid - Cross * (.29 * Width) + Pleat * .65,
                Mid + Pleat,
                Mid + Cross * (.22 * Width) + Pleat * .72,
                Mid + Cross * Width
            };
            if (K)
            {
                const H Colors[] =
                {
                    K & 2 ? Red : Poppy, K > 12 ? Leaf : Blaze,
                    K < 15 ? Glow : White, Wave > -.24f ? Fire : Red
                };
                for (int J = 0; J < 4; ++J)
                {
                    if (K == Count) G.T(Old[J], Old[J + 1], Mid, J & 1 ? Honey : Fire);
                    else G.Q(Old[J], Old[J + 1], Row[J + 1], Row[J], Colors[J]);
                }
            }
            if (Perfect)
            {
                const float Flip = Side < 0 ? -1.f : 1.f;
                const V Trace = Mid + Cross * (Flip * (Width + 14.f + 9 * Wave));
                const V Edge = Trace + Cross * (Flip * (3.f + 3 * U));
                if (K > 1)
                {
                    G.Q(TraceL, TraceR, Edge, Trace, K % 4 ? Leaf : White);
                }
                TraceL = Trace;
                TraceR = Edge;
            }
            if (K == 14)
            {
                const V Jewel = Mid + Pleat + V(-14, 0, 0);
                const V Axis = D.GetSafeNormal();
                G.Foil(Jewel, Axis * 84, Cross * (Width * .68f), Amber, Honey);
                G.Foil(Jewel - V(5, 0, 0), Axis * 63, Cross * (Width * .45f), Wine, Red);
                G.Foil(Jewel - V(9, 0, 0), Axis * 34, Cross * (Width * .22f), Glow, Leaf);
            }
            for (int J = 0; J < 5; ++J) Old[J] = Row[J];
            Prior = Mid;
            Mid = Next;
        }
    }

    void Corona() const
    {
        // The perfect reflection carries a cut sun disc behind its crown.
        if (Perfect)
        {
            const V Origin(278, 0, 146);
            for (int K = 0; K < 24; ++K)
            {
                const float A = Turn * K / 24.f + Phase * .86f;
                const float B = A + Turn * (K % 3 == 2 ? .72f : 1.f) / 24.f;
                G.Q(Origin + Radial(A) * 171, Origin + Radial(A) * 182,
                    Origin + Radial(B) * 182, Origin + Radial(B) * 171,
                    K & 1 ? Cream : Leaf);
                if (K % 3 == 2)
                {
                    const V Mark = Origin + Radial(B + .027f) * 198;
                    G.Foil(Mark, Radial(B) * 31, Radial(B + 1.57f) * 9, Light, White);
                }
            }
        }
        const int Count = Perfect ? 34 : 18;
        for (int K = 0; K < Count; ++K)
        {
            const float Side = K & 1 ? 1.f : -1.f;
            const float U = FMath::Frac(K * .56984f + Phase * 1.42f);
            const float Across = FMath::Frac(K * .324718f + .18f);
            const float Fade = Sin(U * 3.14159265f);
            if (Fade < .07f) continue;
            const float Size = Fade * (10 + 10 * Across);
            const V P(-165 - 614 * U, Side * (178 + 484 * Across - 89 * U),
                      120 * Across + 76 * Sin(2.3f * K) - U * 390);
            G.Foil(P, V(2, .31 * Side, 1) * Size, V(0, 1, -.4 * Side) * (Size * .52),
                   K % 3 ? Honey : Cream, K % 2 ? Fire : Amber);
            if (Perfect && K % 4 == 0)
            {
                G.Foil(P, V(1, -1, -.18) * Size, V(0, -.1, .19) * Size, White, Leaf);
            }
        }
    }
};

} // namespace FoldPearlArt

void DrawFoldPearl(FFoldMesh& M, float Time, float Size, float Charge)
{
    using namespace FoldPearlArt;
    if (Size <= .01f) return;
    const Sheet G{M, Size};
    Sun(G, Time, Unit(Charge));
    Orrery(G, Time, Unit(Charge));
}

void DrawFoldGuard(FFoldMesh& M, float Time, float Phase, bool Perfect)
{
    using namespace FoldPearlArt;
    if (Phase >= 1.f || Phase < 0.f) return;
    const Sheet G{M, 1.f};
    Reflect(G, Time, Phase, Perfect);
}

void DrawFoldPhoenix(FFoldMesh& M, float Time, float Phase, bool Perfect)
{
    using namespace FoldPearlArt;
    if (Phase >= 1.f || Phase < 0.f) return;
    const float Open = Mix(.386f, 1.f, Smooth(.01f, .43f, Phase));
    const float Scale = Open * (1.f - Smooth(.80f, 1.f, Phase));
    if (Scale < .001f) return;
    const Sheet G{M, Scale};
    const Firebird Bird(G, Time, Phase, Perfect);
    Bird.Body();
    Bird.Wing(-1);
    Bird.Wing(1);
    Bird.Train(-1);
    Bird.Train(0);
    Bird.Train(1);
    Bird.Corona();
}
