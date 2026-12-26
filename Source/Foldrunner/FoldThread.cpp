#include "FoldThread.h"

namespace FoldPairArt
{
using V = FVector;
using H = uint32;
constexpr H Garnet = 0x891C2E, Rouge = 0xDA3029, Red = 0xFF4924, Peach = 0xFF9660;
constexpr H Navy = 0x163957, Indigo = 0x235EB7, Sea = 0x168B9E, Azure = 0x239DDD;
constexpr H Jade = 0x34CDBD, Mint = 0x96ECD3, Pearl = 0xE8FFEC;
constexpr H Bronze = 0x9E481E, Copper = 0xCC6826, Saffron = 0xF69A24, Gold = 0xFFD356;
constexpr H Honey = 0xFFEB94, Ivory = 0xFFF4C9, White = 0xFFFFF0;
constexpr float HalfTurn = 3.14159265f, Circle = 6.28318531f;

static float Sn(float X) { return FMath::Sin(X); }
static float Cs(float X) { return FMath::Cos(X); }
static float One(float X) { return FMath::Clamp(X, 0.f, 1.f); }

static V Line(const V& A, const V& B, float T) { return A + (B - A) * T; }
static float Ease(float A, float B, float U)
{
    const float T = One((U - A) / (B - A));
    return T * T * (3.f - 2.f * T);
}
static H Dye(H A, H B, float T)
{
    const auto C = Fold::Mix(Fold::Ink(A), Fold::Ink(B), T);
    return (H(C.R) << 16) | (H(C.G) << 8) | H(C.B);
}

struct Paper
{
    FFoldMesh& M;
    void T(const V& A, const V& B, const V& C, H Color) const
    {
        M.Tri(A, B, C, Fold::Ink(Color));
    }
    void Q(const V& A, const V& B, const V& C, const V& D, H Color) const
    {
        M.Quad(A, B, C, D, Fold::Ink(Color));
    }
    void Gradient(const V& A, const V& B, const V& C, const V& D, H Start, H End) const
    {
        M.QuadC(A, B, C, D, Fold::Ink(Start), Fold::Ink(Start), Fold::Ink(End), Fold::Ink(End));
    }
    void Kite(const V& A, const V& B, const V& C, const V& D, H Top, H Under) const
    {
        T(A, B, C, Top);
        T(A, C, D, Under);
    }
    void Gem(const V& P, const V& Axis, const V& Side, H Top, H Under) const
    {
        Kite(P - Axis, P + Side, P + Axis, P - Side, Top, Under);
    }
    void Star(const V& P, float Size, H Bright, H Shadow) const
    {
        Gem(P, V(0, 0, Size), V(0, .24 * Size, 0), Bright, Shadow);
        Gem(P - V(.55, 0, 0), V(0, Size * .73, 0), V(0, 0, Size * .16), Shadow, Bright);
    }
};

struct Bond
{
    Paper G;
    V L, R;
    float Time, Strength, Pulse, Open, Fault, Snap, Gather, Wind;
    float Span;
    V Middle, Heart;

    Bond(FFoldMesh& Mesh, float Clock, const V& A, const V& B, float Level, float Beat, float Wings, float Miss)
        : G{Mesh}, L(A), R(B), Time(Clock), Strength(One(Level)),
          Pulse(One(Beat) * (1.f - Ease(.025f, .33f, Miss))), Open(Ease(.025f, .985f, Wings)), Fault(One(Miss))
    {
        Span = FMath::Clamp(float(R.Y - L.Y) * .5f, 155.f, 520.f);
        Middle = (L + R) * .5;
        Snap = Ease(.025f, .76f, Fault) * (1.f - Open);
        Gather = Ease(.05f, .75f, Open);
        Wind = Sn(Time * 3.2f);
        Heart = Path(.5f);
    }

    V Path(float U) const
    {
        // Sag decreases as the team builds rhythm. Offset the ends behind
        // the waist so a twisting sleeve always draws in front of the silk.
        const float Arch = Sn(U * HalfTurn);
        const float Wave = Sn(TurnPhase(U)) * 6.f + Wind * 2.5f;
        const float Sag = 38.f - 19.f * Strength - 10.f * Pulse + Snap * 26.f;
        V P = Line(L, R, U) + V(16 + Arch * (14 + 5 * Cs(Time * 2.3f)),
                                 (1 - 2 * U) * 24,
                                 3 + Arch * (Wave - Sag));
        // Keep the clasp and its torn ends above the road in a double slide.
        const double Clearance = 14. + Arch * (10. + 11. * Snap + 8. * Pulse);
        P.Z = FMath::Max(Clearance, P.Z);
        const V Floor = Line(L, R, U) + V(2., 0, -99 - 14 * Arch);
        // The same knot dives under the two players to become the keel.
        return Line(P, Floor, Gather);
    }
    float TurnPhase(float U) const { return Time * 4.04f - U * 8.17f; }

    void Cord(int Sign) const
    {
        const bool Warm = Sign < 0;
        const float S = float(Sign);
        const float Weight = 1.f - Ease(.18f, .81f, Open);
        if (Weight < .025f) return;
        const float MaxLength = .5f - .050f * Snap;
        const float Width = (2.20f + 1.64f * Strength + 1.39f * Pulse) * Weight;
        const H SideLit = Warm ? Peach : Mint;
        const H SideDark = Warm ? Garnet : Navy;
        const H Thread = Warm ? Red : Azure;
        const H Crest = Dye(SideLit, White, .18f + .38f * Pulse);
        const H Shadow = Dye(SideDark, Thread, .47f + .35f * Strength);
        const float Shine = Ease(.01f, .98f, 1.f - Pulse);
        const float Filigree = Ease(.16f, .41f, Strength + Pulse) * (1.f - Ease(.22f, .60f, Snap));
        V LastHi, LastLow, LastSpine, LastWire, LastWireEdge;
        H LastLight = 0, LastDark = 0;
        constexpr int Steps = 13;
        for (int K = 0; K <= Steps; ++K)
        {
            const float T = K / float(Steps);
            const float U = Warm ? MaxLength * T : 1.f - MaxLength * T;
            const V P = Path(U);
            const V D = Path(U + .015f) - Path(U - .015f);
            const V Across = V(-.45, -D.Z, D.Y).GetSafeNormal();
            const float Spin = Sn(TurnPhase(U) + U * 19.f + .8f);
            const float Glint = 1.f - Ease(0.f, .26f, FMath::Abs(T - Shine));
            const float NearGold = Ease(.45f, 1.f, T);
            const float Pinch = Snap * Ease(.38f, 1.f, T);
            const float W = Width * (.86f + .14f * Spin) * (1.f - .28f * Pinch);
            const V Hi = P + Across * W;
            const V Low = P - Across * W;
            const V Ridge = P + V(-W * .72f, 0, W * .22f * Spin);
            const H Top = Dye(Dye(Dye(Crest, Honey, NearGold), White, Pulse * Glint), Peach, Pinch);
            const H Bottom = Dye(Dye(Dye(Shadow, Saffron, NearGold), Gold, Pulse * Glint), Rouge, Pinch);
            const float Twist = U * 17.7f - Time * 3.75f;
            const V Wire = P + V(-1.5 + 4.2 * Cs(Twist), 0, 0)
                         + Across * ((2.f + 4.3f * Strength + 2.5f * Pulse) * Sn(Twist));
            const V ThreadEdge = Wire + Across * ((1.f + 1.12f * Strength) * Weight * Filigree);
            if (K)
            {
                G.Gradient(LastHi, LastSpine, Ridge, Hi, LastLight, Top);
                G.Gradient(LastSpine, LastLow, Low, Ridge, LastDark, Bottom);
                if (Filigree > .02f)
                {
                    G.Q(LastWire, LastWireEdge, ThreadEdge, Wire, Warm ? Gold : Ivory);
                }
            }
            LastHi = Hi;
            LastLow = Low;
            LastSpine = Ridge;
            LastWire = Wire;
            LastWireEdge = ThreadEdge;
            LastLight = Top;
            LastDark = Bottom;
        }
        const V Anchor = Path(Warm ? .007f : .993f) - V(3, 0, 0);
        G.Gem(Anchor, V(0, S * 13 * Weight, 0), V(0, 0, 5.5 * Weight), Gold, Bronze);
        if (Pulse > .025f)
        {
            // The two bright beads rush towards the central knot together.
            for (int J = 0; J < 3; ++J)
            {
                const float U = .5f + S * (.428f * (1.f - Shine) + J * .041f);
                const float Size = (15 - J * 4.f) * Pulse * Weight;
                G.Star(Path(U) - V(6, 0, 0), Size, White, J ? SideLit : Gold);
            }
        }
        if (Snap > .001f)
        {
            const V Torn = Path(.5f + S * (.5f - MaxLength));
            const float Damage = Snap * Weight;
            const V Tip = Torn + V(-5, -S * 11 * Damage, -16 * Damage);
            G.T(Torn + V(0, S * 12, 0), Tip, Torn + V(0, 0, 5), Red);
            G.T(Torn + V(0, 0, 5), Tip, Torn - V(5, 0, 0), Gold);
        }
    }

    void Clasp() const
    {
        const float Scale = 1.f - Ease(.03f, .55f, Open);
        if (Scale < .015f) return;
        const float Size = (.79f + .28f * Strength + .48f * Pulse) * Scale;
        const V Core = Heart - V(7, 0, 0);
        const float Spread = (3.f + 14.f * Strength + 16 * Pulse) * (1.f - Snap);
        for (int I : {-1, 1})
        {
            const float S = float(I);
            const V C = Core + V(0, S * (32 * Snap), -11 * Snap);
            const V High = C + V(0, 0, 17 * Size);
            const V Low = C - V(0, 0, 18 * Size);
            const V Edge = C + V(-2, S * 11 * Size, 0);
            const V Fold = C - V(6, 0, 0);
            const V Tip = C + V(1, S * (11 + Spread) * Size, (7 + Spread * .50f) * Size);
            const V Base = C + V(-1, S * (10 + .5f * Spread) * Size, -2 * Size);
            G.T(High, Edge, Fold, Snap > .45f ? Red : I < 0 ? White : Honey);
            G.T(Low, Edge, Fold, Snap > .45f ? Garnet : I < 0 ? Saffron : Copper);
            G.T(High, Edge, Tip, I < 0 ? Gold : Honey);
            G.T(Tip, Edge, Base, I < 0 ? Saffron : Gold);
            G.T(Base, Edge, Low, Copper);
        }
        if (Snap < .55f)
        {
            const V Jewel = Core - V(8, 0, 0);
            G.Gem(Jewel, V(0, 0, 10 * Size), V(0, 6.4 * Size, 0), Garnet, Navy);
            G.Gem(Jewel - V(2, 0, 0), V(0, 0, 6.4 * Size), V(0, 3.1 * Size, 0), White, Gold);
        }
        if (Fault > .035f)
        {
            for (int K = 0; K < 8; ++K)
            {
                const float A = 2.399963f * K;
                const V Pos = Core + V(-8, (25 + 28 * Fault) * Cs(A), 24 * Sn(A) - 64 * (1 - Fault));
                if (Pos.Z < 12 * Scale * Fault) continue;
                G.Gem(Pos, V(0, 6 * Cs(A), 11 * Sn(A)) * (Scale * Fault),
                      V(0, -4 * Sn(A), 4 * Cs(A)) * (Scale * Fault), K & 1 ? Red : Peach, Garnet);
            }
        }
        else if (Pulse > .025f)
        {
            const float Radius = 20.f + 57.f * (1.f - Pulse);
            const float Height = FMath::Clamp(float(Core.Z) - 13.f * Pulse - 2.f, 5.f, Radius);
            for (int K = 0; K < 10; ++K)
            {
                const float A = K * Circle / 10.f + (1.f - Pulse) * .56f;
                const V Pos = Core + V(-11, Cs(A) * Radius, Sn(A) * Height);
                G.Star(Pos, (K & 1 ? 9.f : 13.f) * Pulse * Scale, White, Gold);
            }
        }
    }

    V Fly(const V& A) const
    {
        // Map the two saddles to the actual players, keeping the wing tips
        // free to flex instead of amplifying a small difference in jump height.
        const float Y = float(FMath::Abs(A.Y));
        const float Side = A.Y < 0 ? -1.f : 1.f;
        const float Seat = One(Y / 326.f);
        const float Outer = Ease(330.f, 775.f, Y);
        const float Width = Span * Seat + (775.f - Span) * One((Y - 326.f) / 449.f);
        const float Beat = Sn(Time * 5.8f - Y * .0031f + float(A.X) * .0015f);
        const float Bend = 4.f * Open * (1.f - Open);
        const float Drop = .52f + .48f * One(float((Middle.Z - 210.) / 174.));
        const double Z = A.Z < 0 ? A.Z * Drop : A.Z * (.35 + .65 * Open);
        const V Relative = (R - L) * (.5f * Side * Seat * Open);
        return Heart + V(A.X * Open - Y * .14f * Bend + 12.f * Beat * Outer * Open + Relative.X,
                         Side * Width * Open,
                         Relative.Z + Open * (Z + 30 * Outer * Beat) - Bend * (18 + 33 * Outer));
    }

    void Crane() const
    {
        const auto P = [&](double X, double Y, double Z) { return Fly(V(X, Y, Z)); };
        const V Tail = P(-268, 0, -101), Crest = P(-32, 0, 70);
        const V Prow = P(173, 0, 15), Spine = P(-123, 0, 10);
        const V High = P(-100, 0, 44), Low = P(-159, 0, -42);
        for (int Side : {-1, 1})
        {
            const bool Warm = Side < 0;
            const float S = float(Side);
            const V Bow = P(132, S * 48, 28), Joint = P(-89, S * 38, -6);
            const V Flank = P(-140, S * 93, -36), Pin = P(-139, S * 32, 2);
            G.T(Prow, Bow, Crest, Warm ? Ivory : Pearl);
            G.T(Crest, Bow, Joint, Warm ? White : Mint);
            G.T(Crest, Joint, Spine, Warm ? Honey : Ivory);
            G.T(Spine, Joint, Flank, Warm ? Saffron : Sea);
            G.T(Spine, Flank, Tail, Warm ? Ivory : Pearl);
            G.T(Flank, P(-145, S * 49, -68), Tail, Warm ? Gold : Jade);
            G.T(Flank, P(-208, S * 117, -103), P(-145, S * 49, -68), Warm ? Peach : Azure);
            G.T(Flank, P(-208, S * 117, -103), Joint, Warm ? Rouge : Sea);
            G.T(High, Pin, Low, Warm ? Gold : Ivory);
            G.T(Pin, P(-132, S * 54, 10), High, Warm ? Red : Indigo);
            G.T(Pin, P(-132, S * 54, 10), Low, Warm ? Garnet : Navy);
            G.T(P(-134, S * 11, -10), P(-167, S * 33, -29), P(-243, S * 2, -79), Gold);
        }
        const V Jewel = P(-161, 0, 6);
        G.Gem(Jewel, P(-140, 0, 41) - Jewel, P(-161, 24, 6) - Jewel, Garnet, Navy);
        G.Gem(Jewel - V(4 * Open, 0, 0), P(-151, 0, 28) - Jewel, P(-161, 12, 6) - Jewel, White, Gold);

        // A red-crowned crane turns its head into profile. The bent neck and
        // folded, pointed beak remain legible from directly behind the pair.
        const V A = P(67, -28, 20), B = P(111, 15, 34), C = P(52, -7, 43);
        const V Nape = P(126, -62, 110), Throat = P(137, -27, 100);
        const V Chin = P(163, 4, 115), Eye = P(127, -7, 132);
        const V Crown = P(157, -28, 148), Beak = P(206, 67, 106);
        const V Bend = P(99, -45, 96);
        G.Kite(A, Nape, Bend, C, Honey, Saffron);
        G.T(Nape, Throat, Bend, Ivory);
        G.T(C, Bend, Throat, Ivory);
        G.T(C, Throat, B, White);
        G.T(B, Throat, A, Mint);
        G.Kite(Nape, Crown, Eye, Bend, White, Honey);
        G.Kite(Bend, Eye, Chin, Throat, White, Ivory);
        G.T(Nape, Crown, P(133, -46, 147), Red);
        G.T(Crown, Eye, P(133, -46, 147), Rouge);
        G.T(Crown, Eye, P(159, 9, 130), White);
        G.T(Eye, P(159, 9, 130), Beak, Gold);
        G.T(Eye, Chin, Beak, Bronze);
        G.T(P(123, -28, 130), P(121, -4, 133), P(119, -10, 124), Navy);
        G.T(P(119, -18, 131), P(118, -10, 131), P(118, -13, 127), Gold);
        G.T(P(70, -22, 24), P(110, -17, 70), P(95, 23, 27), White);
    }

    void Plume(int Side, int Which) const
    {
        // Three long outer quills on each side curve through the wake of
        // the wing. A narrow gilded ridge runs the length of each quill.
        static const V Roots[] = {V(-53, 478, -4), V(-102, 301, -34), V(-78, 116, -16)};
        static const V Bows[] = {V(-166, 686, -85), V(-204, 535, -102), V(-200, 204, -79)};
        static const V Tips[] = {V(-164, 614, -166), V(-262, 399, -205), V(-292, 104, -179)};
        const bool Warm = Side < 0;
        const float S = float(Side);
        const H Lit = Warm ? Peach : Mint;
        const H Dark = Warm ? Rouge : Sea;
        constexpr int Count = 10;
        V OldA, OldB, OldC, OldD;
        for (int K = 0; K <= Count; ++K)
        {
            const float U = K / float(Count);
            const float Wave = Sn(Time * 7.3f - U * 5.6f + Which * 1.73f + S * .48f);
            const V Start = Line(Roots[Which], Bows[Which], U);
            const V Finish = Line(Bows[Which], Tips[Which], U);
            const V Tangent = Finish - Start;
            V Mid = Line(Start, Finish, U);
            Mid.Y += 16 * Wave * U;
            Mid.Z += 12 * U * Wave;
            const float Width = (Which == 1 ? 25.f : 19.f) * (.60f + .45f * Sn(U * HalfTurn))
                              * (1.f - Ease(.62f, 1.f, U));
            const V Cross = V(0, -Tangent.Z, Tangent.Y).GetSafeNormal() * Width;
            const auto P = [&](const V& Pt) { return Fly(V(Pt.X, S * Pt.Y, Pt.Z)); };
            const V A = P(Mid - Cross);
            const V B = P(Mid - Cross * .1 + V(-.58 * Width, 0, 0));
            const V C = P(Mid + Cross * .19 + V(-.54 * Width, 0, 0));
            const V D = P(Mid + Cross);
            if (K == Count)
            {
                G.T(OldA, OldB, A, Dark);
                G.T(OldB, OldC, A, White);
                G.T(OldC, OldD, A, Gold);
            }
            else if (K)
            {
                G.Q(OldA, OldB, B, A, K < 5 ? Dark : Lit);
                G.Q(OldB, OldC, C, B, K < 5 ? Honey : White);
                G.Q(OldC, OldD, D, C, K & 2 ? Gold : Saffron);
            }
            OldA = A; OldB = B; OldC = C; OldD = D;
        }
    }

    void Fan(int Side) const
    {
        // The supporting panel is almost level between the two feet.
        // The outer six vanes rise above it and the long ends drop away.
        static const V Rail[] =
        {
            V(128, 641, 118), V(157, 580, 86), V(162, 524, 55), V(145, 470, 35),
            V(120, 403, 18), V(109, 326, 13), V(113, 253, 14), V(126, 185, 16),
            V(135, 113, 24), V(132, 48, 28)
        };
        static const V Ribs[] =
        {
            V(12, 557, 56), V(3, 502, 31), V(-11, 446, 16), V(-16, 392, 7),
            V(-23, 326, 7), V(-21, 263, 5), V(-30, 207, 2), V(-36, 155, 4),
            V(-48, 99, 1), V(-89, 38, -6)
        };
        static const V Cuts[] =
        {
            V(74, 666, 108), V(-8, 614, 62), V(-51, 544, 16), V(-82, 481, -23),
            V(-107, 411, -47), V(-137, 346, -61), V(-139, 278, -65),
            V(-141, 202, -63), V(-132, 139, -55), V(-137, 61, -46)
        };
        static const V Tips[] =
        {
            V(94, 775, 182), V(-27, 737, 114), V(-76, 684, 57), V(-109, 632, -8),
            V(-149, 556, -63), V(-181, 480, -109), V(-202, 390, -142),
            V(-224, 289, -154), V(-227, 189, -132)
        };
        const bool Warm = Side < 0;
        const float S = float(Side);
        const H Under = Warm ? Garnet : Navy;
        const H Dark = Warm ? Rouge : Sea;
        const H Lit = Warm ? Red : Jade;
        const H Silk = Warm ? Ivory : Pearl;
        const H Edge = Warm ? Peach : Mint;
        const auto P = [&](const V& Pt) { return Fly(V(Pt.X, Pt.Y * S, Pt.Z)); };
        V PriorRail = P(Rail[0]), PriorRib = P(Ribs[0]), PriorCut = P(Cuts[0]);
        V PriorFold = P(Line(Rail[0], Ribs[0], .55f) + V(-11, 0, 7));
        for (int K = 0; K < 9; ++K)
        {
            const bool Alternate = (K & 1) != 0;
            const V NextRail = P(Rail[K + 1]), NextRib = P(Ribs[K + 1]), NextCut = P(Cuts[K + 1]);
            const V Fold = P(Line(Rail[K + 1], Ribs[K + 1], .55f) + V(-11, 0, 7));
            const V Lip(-2.6f * Open, 0, 1.6f * Open);
            V Tip = P(Tips[K]);
            if (K) Tip.Z += Open * (5 + K) * Sn(7.2f * Time + Side * .19f - K * .61f);
            const V Ridge = Line(PriorRib, Tip, .51f) + V(-41 * Open, 0, 2.6 * Open);
            // The ivory leading edge is continuous across the whole bird.
            G.Kite(PriorRail, NextRail, Fold, PriorFold, Alternate ? Silk : White, Alternate ? Honey : Silk);
            G.Kite(PriorFold, Fold, NextRib, PriorRib, Alternate ? Gold : Edge, Alternate ? Edge : Silk);
            G.T(PriorRail + Lip, NextRail + Lip, Line(NextRail, Fold, .22f) + Lip, Gold);

            // Each primary has its own cutout. The facets share a raised
            // spine, so the paper remains three-dimensional at shallow pitch.
            G.T(PriorRib, PriorCut, Ridge, Alternate ? Silk : Edge);
            G.T(PriorCut, Tip, Ridge, Alternate ? White : Silk);
            G.T(Tip, NextCut, Ridge, Alternate ? Edge : Lit);
            G.T(NextCut, NextRib, Ridge, Alternate ? Lit : Dark);
            G.T(NextRib, PriorRib, Ridge, Alternate ? Dark : Under);
            const V Foil = Line(Ridge, NextCut, .34f) + Lip;
            G.T(Ridge + Lip, Tip + Lip, Foil, Alternate ? Honey : Gold);
            G.T(Ridge + Lip, Foil, Line(Ridge, NextRib, .74f) + Lip, Alternate ? Gold : Saffron);
            G.T(Tip + Lip, NextCut + Lip, Line(NextCut, Ridge, .26f) + Lip, Dark);

            const V Barb = Line(Tip, NextCut, .59f) + V(-29 * Open, S * 14 * Open, -25 * Open);
            G.T(NextCut, Barb, Foil, Dark);
            G.T(Foil, Barb, Line(Ridge, Tip, .52f) + Lip, Lit);
            const V Cusp = Line(PriorRib, Tip, .41f) + V(-39 * Open, S * Open * 3, -14 * Open);
            G.T(PriorFold, Fold, Cusp, Alternate ? Gold : Silk);
            G.T(Fold, Cusp, NextRib, Alternate ? Lit : Gold);
            G.T(PriorRib, PriorFold, Cusp, White);
            G.T(PriorRib, NextRib, Cusp, Under);

            PriorRail = NextRail; PriorRib = NextRib; PriorFold = Fold; PriorCut = NextCut;
        }
        G.T(P(Rail[0]), P(Ribs[0]), P(Cuts[0]), Honey);
        G.T(P(Rail[0]), P(Cuts[0]), P(Tips[0]), Gold);
        G.T(P(Rail[0]), P(Rail[1]), P(Tips[0]), Silk);
        G.T(P(Ribs[9]), P(Cuts[9]), P(V(-140, 93, -36)), Dark);
        for (int K = 0; K < 3; ++K) Plume(Side, K);
        // A few folded sparks trail the paper tips without filling the gaps.
        for (int K = 0; K < 12; ++K)
        {
            const float U = FMath::Frac(FMath::Abs(K * .6180339f + .94f * Time));
            const float T = FMath::Frac(K * .314159f + .13f);
            const float Radius = Open * (5.f + 7.f * T) * Sn(HalfTurn * U);
            if (Radius < .2f) continue;
            const V Speck = P(V(-136 - U * 126, 153 + T * 490,
                                   -58 - U * 123 + T * T * 78 + 24 * Sn(2.3f * K)));
            G.Gem(Speck, V(1.3, S * .11, .86) * Radius, V(.17, S * -.48, .12) * Radius,
                  K % 3 ? White : Edge, K % 2 ? Gold : Lit);
        }
    }

    void Draw() const
    {
        Cord(-1);
        Cord(1);
        Clasp();
        if (Open > .008f)
        {
            Crane();
            Fan(-1);
            Fan(1);
        }
    }
};
} // namespace FoldPairArt

void DrawFoldThread(FFoldMesh& M, float Time, FVector Left, FVector Right,
                    float Strength, float Pulse, float Wings, float Fault)
{
    const FoldPairArt::Bond Pair(M, Time, Left, Right, Strength, Pulse, Wings, Fault);
    Pair.Draw();
}
