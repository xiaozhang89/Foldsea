#include "FoldHero.h"
#include "FoldMesh.h"

namespace FoldHeroArt
{
using V = FVector;
using H = uint32;

static float Unit(float X) { return FMath::Clamp(X, 0.f, 1.f); }
static float Sn(float X) { return FMath::Sin(X); }
static float Cs(float X) { return FMath::Cos(X); }
static V Between(const V& A, const V& B, float T) { return A + (B - A) * T; }
static float Blend(float A, float B, float T) { return A + (B - A) * T; }
static V Cross(const V& A, const V& B) { return V::CrossProduct(A, B); }
static double Dot(const V& A, const V& B) { return V::DotProduct(A, B); }

constexpr H
    Soot = 0x090F1F, BlueBlack = 0x101D32, Deep = 0x192B43, Indigo = 0x284157,
    Dusk = 0x395F70, Lake = 0x618F96, Mint = 0xA6D6CF, Frost = 0xD9EBDB,
    Silk = 0xFFF3D3, Ivory = 0xFFFAE4, Petal = 0xFFDF9E,
    Ochre = 0x994229, Copper = 0xD16628, Amber = 0xFFA52E, Gold = 0xFFE26F,
    Wine = 0x74132D, Rouge = 0xAC1930, Poppy = 0xEB2930, Flame = 0xFF4828,
    Coral = 0xFF7141;

struct Tones
{
    H Shade, Half, Face, Light;
    H Lit(const V& Normal) const
    {
        const double Value = -.34 * Normal.X - .62 * Normal.Y + .70 * Normal.Z;
        return Value < -.38 ? Shade : Value < .13 ? Half : Value < .69 ? Face : Light;
    }
};

constexpr Tones
    InkCloth{Soot, BlueBlack, Deep, Indigo},
    Panel{BlueBlack, Deep, Indigo, Dusk},
    Enamel{Dusk, Lake, Frost, Ivory},
    Lacquer{Wine, Rouge, Poppy, Flame},
    Brass{Ochre, Copper, Amber, Gold};

struct Frame
{
    V O, X, Y, Z;
    V At(double A, double B, double C) const { return O + X * A + Y * B + Z * C; }
};

// Pitch moves the crown forward. Positive bank leans into the right wall.
static Frame Basis(const V& O, float Yaw, float Pitch, float Bank)
{
    const V Fwd(Cs(Yaw), Sn(Yaw), 0);
    const V Side(-Sn(Yaw), Cs(Yaw), 0);
    const V X = Fwd * Cs(Pitch) - V(0, 0, Sn(Pitch));
    const V Z = (Fwd * Sn(Pitch) + V(0, 0, Cs(Pitch))) * Cs(Bank) + Side * Sn(Bank);
    return {O, X, Cross(Z, X), Z};
}

// The complete figure banks about its centre of mass. The feet lift cleanly
// from the old road at the onset and meet the new one on the last frame.
struct Paper
{
    FFoldMesh& M;
    float C, S, Lift;

    int32 Outfit;
    enum class Fabric { Suit, Mask, Cape, Sail };
    Fabric Part = Fabric::Suit;
    explicit Paper(FFoldMesh& Mesh, float Roll, float Rise, int32 Style)
        : M(Mesh), C(Cs(Roll)), S(Sn(Roll)), Lift(Rise), Outfit(Style) {}

    // Keep the eyes, the gold device, and the cape bird legible on every
    // costume by distinguishing enamel, fabric, and the actual gold leaf.
    H Dye(H Col) const
    {
        if (Outfit == 5) // Zhulong: obsidian armour, cinnabar silk, antique gold
        {
            const bool Face = Part == Fabric::Mask;
            const bool Phoenix = Part == Fabric::Sail;
            switch (Col)
            {
                case Soot:      return 0x080611;
                case BlueBlack: return 0x14121F;
                case Deep:      return 0x24202B;
                case Indigo:    return 0x40303A;
                case Dusk:      return Face ? 0x481525 : 0x633E38;
                case Lake:      return Face ? 0x7D141E : Phoenix ? 0xAF1A25 : 0x925025;
                case Mint:      return Face ? 0xB9221B : Phoenix ? 0xD7321E : 0xBD722B;
                case Frost:     return Face ? 0xF04520 : Phoenix ? 0xFE8229 : 0xDB983C;
                case Petal:     return 0xF9A52A;
                case Silk:      return Face ? 0xFF821D : 0xF6C65D;
                case Ivory:     return Face ? 0xFFF1B4 : 0xFFE7A1;
                case Ochre:     return 0x7B351D;
                case Copper:    return 0xC16A24;
                case Amber:     return Face ? 0xFFE155 : 0xF9AC28;
                case Gold:      return 0xFFE786;
                case Wine:      return 0x451021;
                case Rouge:     return 0x8D141C;
                case Poppy:     return 0xD52216;
                case Flame:     return 0xFF4519;
                case Coral:     return 0xFF842D;
                default:        return Col;
            }
        }
        if (Outfit == 4) // kingfisher enamel, pearl lamellae and celadon silk
        {
            const bool Cloak=Part==Fabric::Cape || Part==Fabric::Sail;
            switch(Col)
            {
                case Soot:      return 0x041A26;
                case BlueBlack: return 0x07323C;
                case Deep:      return 0x07505C;
                case Indigo:    return 0x117077;
                case Dusk:      return 0x358780;
                case Lake:      return 0x67BFAD;
                case Mint:      return 0xBCF8DA;
                case Frost:     return 0xD4FFF1;
                case Petal:     return 0xFFF2C7;
                case Silk:      return 0xE8FFF4;
                case Ivory:     return 0xFEFFEB;
                case Ochre:     return 0x954024;
                case Copper:    return 0xE58833;
                case Amber:     return 0xFFB934;
                case Gold:      return 0xFFED91;
                case Wine:      return Cloak?0x0A545A:0x053335;
                case Rouge:     return Cloak?0x0B978A:0x147268;
                case Poppy:     return Cloak?0x1EE3AC:0x17C0A2;
                case Flame:     return Cloak?0x6CFFD0:0x40EABD;
                case Coral:     return 0xA6FFE7;
                default:        return Col;
            }
        }
        if (Outfit == 1) // moonlit enamel, ultramarine silks
        {
            const bool White = Part == Fabric::Suit;
            switch (Col)
            {
                case Soot:      return White ? 0x203458 : 0x071842;
                case BlueBlack: return White ? 0x6886AB : 0x112653;
                case Deep:      return White ? 0xB3CBE3 : 0x163673;
                case Indigo:    return White ? 0xE7F1FF : 0x2253A5;
                case Dusk:      return White ? 0xFFFFFF : 0x396FBC;
                case Lake:      return 0x5798DB;
                case Mint:      return 0x9CD9FA;
                case Frost:     return 0xDBF6FF;
                case Petal:     return 0xD2F9FF;
                case Silk:      return 0xEDF8FF;
                case Ivory:     return 0xFFFFFF;
                case Ochre:     return 0x163DAB;
                case Copper:    return 0x1679DD;
                case Amber:     return 0x38E7FF;
                case Gold:      return 0xA3FFFF;
                case Wine:      return 0x111A66;
                case Rouge:     return 0x1433AA;
                case Poppy:     return 0x1A49EF;
                case Flame:     return 0x246EFF;
                case Coral:     return 0x4DADFF;
                default:        return Col;
            }
        }
        if (Outfit == 2) // blackened iron and festival gold
        {
            const bool OnGold = Part == Fabric::Cape;
            const bool Fox = Part == Fabric::Mask;
            switch (Col)
            {
                case Soot:      return 0x080711;
                case BlueBlack: return 0x12101E;
                case Deep:      return 0x201C2B;
                case Indigo:    return 0x352C3B;
                case Dusk:      return 0x50424B;
                case Lake:      return 0x5E4851;
                case Mint:      return Fox ? 0x2E2739 : 0xA8806E;
                case Frost:     return Fox ? 0x594244 : 0xE1AA62;
                case Petal:     return OnGold ? 0x624031 : 0xFFD772;
                case Silk:      return OnGold ? 0x35233C : Fox ? 0xC47E35 : 0xFFE3A1;
                case Ivory:     return OnGold ? 0x171A2B : Fox ? 0xF5CC69 : 0xFFF6D6;
                case Ochre:     return 0x8B431B;
                case Copper:    return 0xD06D22;
                case Amber:     return OnGold ? 0xFFE896 : 0xFFB734;
                case Gold:      return OnGold ? 0x241C27 : 0xFFF5AE;
                case Wine:      return 0x9A4016;
                case Rouge:     return 0xCF6B16;
                case Poppy:     return 0xFCA419;
                case Flame:     return 0xFFCA31;
                case Coral:     return 0xFFF380;
                default:        return Col;
            }
        }
        if (Outfit == 3) // night violet, hot pink, cyan foil
        {
            switch (Col)
            {
                case Soot:      return 0x0D0A22;
                case BlueBlack: return 0x191131;
                case Deep:      return 0x2C1747;
                case Indigo:    return 0x47256B;
                case Dusk:      return 0x694A99;
                case Lake:      return 0x8369C2;
                case Mint:      return 0xAC97F5;
                case Frost:     return 0xDCC5FF;
                case Petal:     return 0xD6DFFF;
                case Silk:      return 0xF3DFFF;
                case Ivory:     return 0xFFF3FF;
                case Ochre:     return 0x176591;
                case Copper:    return 0x039ECD;
                case Amber:     return 0x0DDBF4;
                case Gold:      return 0x77FFF2;
                case Wine:      return 0x770768;
                case Rouge:     return 0xBC0775;
                case Poppy:     return 0xF50B8C;
                case Flame:     return 0xFF37B2;
                case Coral:     return 0xFF8AE2;
                default:        return Col;
            }
        }
        return Col;
    }
    V Turn(const V& A) const
    {
        return V(A.X, A.Y * C + (A.Z - 93.0) * S, 93.0 + (A.Z - 93.0) * C - A.Y * S + Lift);
    }
    void T(const V& A, const V& B, const V& D, H Col)
    {
        M.Tri(Turn(A), Turn(B), Turn(D), Fold::Ink(Dye(Col)));
    }
    void Q(const V& A, const V& B, const V& D, const V& E, H Col)
    {
        M.Quad(Turn(A), Turn(B), Turn(D), Turn(E), Fold::Ink(Dye(Col)));
    }

    // Bevelled octagonal tailoring keeps the silhouette angular. A centred
    // cap also closes the seams at sharply bent elbows and knees.
    void Sleeve(const V& A, const V& B, const V& X, const V& Y,
                float Ax, float Ay, float Bx, float By, Tones Paint, bool Caps = true)
    {
        constexpr float U[8] = {1, .68f, 0, -.68f, -1, -.68f, 0, .68f};
        constexpr float W[8] = {0, .77f, 1, .77f, 0, -.77f, -1, -.77f};
        const V Axis = (B - A).GetSafeNormal();
        const H First = Paint.Lit(Axis);
        const H Last = Paint.Lit(-Axis);
        V PA = A + X * Ax, PB = B + X * Bx;
        for (int I = 1; I <= 8; ++I)
        {
            const int J = I & 7;
            const V NA = A + X * (Ax * U[J]) + Y * (Ay * W[J]);
            const V NB = B + X * (Bx * U[J]) + Y * (By * W[J]);
            V N = Cross(NA - PA, PB - PA).GetSafeNormal();
            if (Dot(N, PA - A) < 0) N = -N;
            Q(PA, NA, NB, PB, Paint.Lit(N));
            if (Caps)
            {
                T(PA, NA, A, Last);
                T(PB, NB, B, First);
            }
            PA = NA;
            PB = NB;
        }
    }
    void Band(const Frame& F, float A, float B, float Ax, float Ay, float Bx, float By, Tones Paint, bool Caps = true)
    {
        Sleeve(F.At(0, 0, A), F.At(0, 0, B), F.X, F.Y, Ax, Ay, Bx, By, Paint, Caps);
    }
    void Link(const V& A, const V& B, float RA, float RB, Tones Paint, float Width = 1.f)
    {
        const V D = (B - A).GetSafeNormal();
        // Rotate a frame whose axis is -Z onto the segment. Switching
        // reference axes as the arm goes horizontal would pop the facets.
        const double Inv = 1.0 / FMath::Max(1.e-8, 1.0 - D.Z);
        const V X(1.0 - D.X * D.X * Inv, -D.X * D.Y * Inv, D.X);
        Sleeve(A, B, X, Cross(D, X), RA, RA * Width, RB, RB * Width, Paint);
    }
};

// Reconstruct a two-link pose from the planted foot or the wrist.
// The pole defines the direction of the outward knee / rear elbow bend.
static V Hinge(const V& A, const V& B, const V& Pole, float Bone, float Ratio = .50f)
{
    const V Delta = B - A;
    const V Axis = Delta.GetSafeNormal();
    const V Bend = (Pole - Axis * Dot(Pole, Axis)).GetSafeNormal();
    const double D = Delta.Size() * Ratio;
    const double Height = FMath::Sqrt(FMath::Max(0.0, Bone * Bone - D * D));
    return A + Delta * Ratio + Bend * Height;
}

// Local animation only. The actor owns the jump arc and the turn. A short
// counter-twist in the shoulders leads the pelvis into and out of that turn.
struct Salute
{
    float T = 0, Weight = 0, Load = 0, Tuck = 0, Spread = 0, Turn = 0;
    float Catch = 0, Punch = 0, Crest = 0, Wind = 0, Fall = 0, IncomingRate = 0;

    float Ramp(float A, float B) const
    {
        const float U = Unit((T - A) / (B - A));
        return U * U * (3.f - 2.f * U);
    }
    float Pulse(float A, float B, float C) const
    {
        return Ramp(A, B) * (1.f - Ramp(B, C));
    }
    explicit Salute(float Progress) : T(Unit(Progress))
    {
        if (T <= 0) return;
        Weight = Ramp(0, .091f);
        Load = Pulse(0, .07f, .136f);
        Tuck = Ramp(.122f, .309f) * (1.f - Ramp(.477f, .697f));
        Spread = Ramp(.113f, .321f) * (1.f - Ramp(.515f, .749f));
        Turn = Pulse(.082f, .26f, .48f) - .64f * Pulse(.44f, .632f, .783f);
        Catch = Pulse(.674f, .757f, .927f);
        Punch = Ramp(.773f, .947f);
        Crest = Pulse(.867f, .945f, 1.f);
        Wind = Ramp(.464f, .794f);
        Fall = Pulse(.405f, .694f, .897f);
    }
};

struct Motion
{
    Salute End;
    float Time, Stride, Sweep, Run, Flight, Slide, Boost, Bank, Lean, Impact, Wings, Rise, Breath, Ride, Gust, Swell;
    Frame Torso, Waist, Head;

    explicit Motion(const FFoldPose& P) : End(P.Finish)
    {
        Time = P.Time;
        Run = Unit(P.Run);
        Ride = Unit(P.Ride);
        Swell = Sn(Time * 2.45f + .35f);
        Slide = Unit(P.Slide) * (1.f - Ride);
        Boost = Unit(P.Dash) * (1.f - Ride);
        Bank = FMath::Clamp(P.Fold, -1.f, 1.f) * (1.f - Ride);
        Lean = FMath::Clamp(P.Lean, -1.f, 1.f);
        Impact = Unit(P.Land) * (1.f - Slide) * (1.f - Ride);
        Wings = Unit(P.Glide) * (1.f - Slide) * (1.f - Ride);
        Flight = Unit(FMath::Max(FMath::Max(P.Air, FMath::Abs(Bank)), Wings)) * (1.f - Slide) * (1.f - Ride);
        Gust = Unit(1.f - Run - Ride - Flight - Slide - Boost - Impact);
        if (End.Weight > 0)
        {
            // Preserve the old streamer frequency during the handoff.
            // Modulating a frequency against absolute game time here would
            // make a late-game dismount flicker even in slow motion.
            End.IncomingRate = 4.9f + 4.7f * Unit(Run + Flight * .42f + Boost + Ride) + 1.55f * Boost;
            const float Free = 1.f - End.Weight;
            Ride *= Free;
            Slide *= Free;
            Boost *= Free;
            Bank *= Free;
            Lean *= Free;
            Impact *= Free;
            Wings *= Free;
            Flight *= Free;
            Gust = Blend(Gust, End.Wind, End.Weight);
        }
        Rise = Unit(.48f + P.VerticalSpeed * .00055f);
        Breath = Sn(Time * 2.7f);
        // One cycle is a left and a right contact. Feet follow travel, so
        // the pose freezes instantly under pause or photographic slow motion.
        Stride = FMath::Frac(FMath::Abs(P.DistanceCm) / FFoldPose::StrideCm);
        const float T = Stride * 6.2831853f;
        Sweep = Cs(T + .35f) * Run * (1.f - Flight) * (1.f - Ride);
        const float Bob = -4.75f * Cs(T * 2.f - .785398f) * Run * (1.f - Flight);
        float Height = Blend(94.f + Breath * .7f, 91.f, Run) + Bob - 23.f * Impact;
        Height = Blend(Height, 87.f, Boost);
        Height = Blend(Height, 19.f, Slide);
        // Transfer the weight from the trailing right foot to the left as
        // the ray crests. The shoes stay fixed while the pelvis and elbows
        // absorb the wave. Look up the road rather than along the stance.
        const float Heave = Sn(Time * 4.15f);
        V Hip = Between(V(-5.f * Impact, 2.f * Lean, Height),
                              V(-7 + 3.1f * Swell, -4 - 4.6f * Swell + Lean * 6,
                                65 + 3.7f * Heave + 1.5f * Swell), Ride);
        const float Turn = Lean * .26f;
        const float Yaw = Turn + Sweep * .25f - .24f * Flight + .16f * Wings - .25f * Slide;
        const float Bend = Blend(.035f + Run * .26f + Impact * .35f + Boost * .37f
                              + Wings * .38f + Flight * .12f - Rise * Flight * .12f,
                                -1.02f, Slide);
        const float Roll = Lean * .23f + Bank * .12f + .061f * Sweep + .12f * Slide;
        const float Balance = -.125f + Lean * .31f + .105f * Swell;
        float BeltYaw = Blend(Turn - Sweep * .21f, .73f + .04f * Swell, Ride);
        float BeltBend = Blend(Bend * .60f, .17f, Ride);
        float BeltRoll = Blend(Roll * .5f, Balance * .38f, Ride);
        float ChestYaw = Blend(Yaw, .38f + Turn * .45f + .066f * Swell, Ride);
        float ChestBend = Blend(Bend, .355f - .059f * Heave, Ride);
        float ChestRoll = Blend(Roll, Balance, Ride);
        if (End.Weight > 0)
        {
            const float W = End.Weight;
            const float Dip = 20.f * End.Load + 33.f * End.Catch;
            const float Set = End.Punch;
            const V Hips(-.16 * Dip + 1.8 * Set,
                         -4.7 * End.Catch - 3.5 * Set + 3 * End.Turn,
                         91.5 - Dip - 5.5 * End.Tuck + 2.6 * End.Crest + .8 * Set * Breath);
            Hip = Between(Hip, Hips, W);
            BeltYaw = Blend(BeltYaw, .12f * End.Load - .16f * End.Turn + .092f * Set, W);
            BeltBend = Blend(BeltBend, .125f + .005f * Dip - .103f * Set, W);
            BeltRoll = Blend(BeltRoll, .08f * End.Turn - .034f * Set, W);
            ChestYaw = Blend(ChestYaw, -.26f * End.Load + .35f * End.Turn - .17f * Set, W);
            ChestBend = Blend(ChestBend, .16f + .015f * Dip - .024f * End.Tuck
                                      - .208f * Set - .055f * End.Crest, W);
            ChestRoll = Blend(ChestRoll, .11f * End.Turn - .095f * End.Catch
                                      - .13f * Set + .016f * Set * Swell, W);
        }
        Waist = Basis(Hip, BeltYaw, BeltBend, BeltRoll);
        Torso = Basis(Hip, ChestYaw, ChestBend, ChestRoll);
        const V Nape = Torso.At(0, 0, 57.f + .55f * Breath);
        V Gaze = Nape + Between(V(3.2f * Run - 2.f * Slide, 0, 12.f - 2.f * Slide),
                                 V(3, -1, 12), Ride);
        float Look = Blend(Turn * 1.15f - .05f * Sweep + .035f * Cs(Time * 1.4f) * (1.f - Run),
                           Turn + .05f * Swell, Ride);
        float Nod = Blend(.08f * Run + .09f * Impact + .17f * Boost + .035f * Slide + .022f * Breath,
                          .10f - Heave * .04f, Ride);
        float Tilt = Blend(Roll * .54f + .044f * Sn(Time * 1.9f) * (1.f - Run), Balance * .42f, Ride);
        if (End.Weight > 0)
        {
            Gaze = Between(Gaze, Nape + V(1.6, 0, 12), End.Weight);
            Look = Blend(Look, .47f * End.Turn + .074f * End.Punch, End.Weight);
            Nod = Blend(Nod, .115f * End.Load + .203f * End.Catch - .105f * End.Spread
                           - .094f * End.Punch - .086f * End.Crest + .012f * Breath, End.Weight);
            Tilt = Blend(Tilt, ChestRoll * .38f + .075f * End.Punch, End.Weight);
        }
        Head = Basis(Gaze, Look, Nod, Tilt);
    }
};

// The dragon crown sweeps back from the brow. A continuous diamond section
// makes the sunlit and shadowed sides of each fork readable in both views.
static void GildedTine(Paper& G, const Frame& F, const V* Line, const float* Radius, int Count, int Side)
{
    V Last[4];
    for (int K = 0; K + 1 < Count; ++K)
    {
        const V Axis = (Line[K + 1] - Line[K ? K - 1 : K]).GetSafeNormal();
        const V In = Cross(Axis, F.X).GetSafeNormal() * double(Side);
        const V Out = (F.X - Axis * Dot(Axis, F.X)).GetSafeNormal();
        const V R = Out * Radius[K], S = In * Radius[K];
        const V Ring[] = { Line[K] + R, Line[K] + S, Line[K] - R, Line[K] - S };
        if (K > 0)
        {
            G.Q(Last[0], Last[1], Ring[1], Ring[0], 0xFFDB69);
            G.Q(Last[1], Last[2], Ring[2], Ring[1], 0xE7952B);
            G.Q(Last[2], Last[3], Ring[3], Ring[2], 0xFFCF58);
            G.Q(Last[3], Last[0], Ring[0], Ring[3], 0xA1441F);
        }
        for (int J = 0; J < 4; ++J) Last[J] = Ring[J];
    }
    const V End = Line[Count - 1];
    G.T(Last[0], Last[1], End, 0xFFF6C4);
    G.T(Last[1], Last[2], End, 0xF5A225);
    G.T(Last[2], Last[3], End, 0xFFEA8E);
    G.T(Last[3], Last[0], End, 0xCC651F);
}

static void DragonCrown(Paper& G, const Motion& A)
{
    const Frame& F = A.Head;
    const auto P = [&](double X, double Y, double Z)
    {
        // Lay the crown flat against the streamers as the runner slides.
        return F.At(X - Z * A.Slide * .35, Y, Z * (1. - .34 * A.Slide));
    };
    for (int I : {-1, 1})
    {
        const double S = I;
        const V Stem[] = {P(-5, S * 10, 7), P(-12, S * 20, 14), P(-22, S * 31, 20),
                          P(-33, S * 36, 32), P(-43, S * 32, 46)};
        constexpr float Trunk[] = {5.9f, 5.1f, 4.6f, 3.1f};
        GildedTine(G, F, Stem, Trunk, 5, I);
        const V Inner[] = {Stem[1], P(-18, S * 21, 27), P(-25, S * 26, 36)};
        const V Outer[] = {Stem[2], P(-26, S * 43, 23), P(-38, S * 50, 34)};
        constexpr float Limb[] = {3.8f, 2.8f};
        GildedTine(G, F, Inner, Limb, 3, I);
        GildedTine(G, F, Outer, Limb, 3, I);
        const V Fork[] = {Stem[3], P(-38, S * 41, 40)};
        constexpr float Point[] = {2.9f};
        GildedTine(G, F, Fork, Point, 2, I);
        // A pair of cheek fins traces the contour of the lacquer mask.
        const V Peak = P(-15, S * 26, 7), Base = P(9, S * 12, -6);
        G.T(Base, P(9, S * 18, -2), Peak, 0xD54D18);
        G.T(P(9, S * 18, -2), P(-11, S * 17, 5), Peak, 0xFFCF4A);
        G.T(Base, Peak, P(-9, S * 21, -4), 0x8B1620);
        G.T(P(-19, S * 3.5, 3), P(-15, S * 14, 12), P(-23, S * 17, 7), 0xFFBE40);
        G.T(P(-19, S * 3.5, 3), P(-23, S * 17, 7), P(-15, S * 13, -1), 0xA6421C);
    }
    // A candle flame burns in the folded circlet between the two horns.
    const V Top = P(-4, 0, 31 + 1.3 * Sn(A.Time * 5.2f));
    const V L = P(4, -6.6, 18), R = P(4, 6.6, 18);
    const V Front = P(9, 0, 17), Back = P(-10, 0, 18);
    G.T(L, Top, Front, 0xFFDB58);
    G.T(Front, Top, R, 0xFF7F16);
    G.T(L, Top, Back, 0xFF4A16);
    G.T(Back, Top, R, 0xF5B52A);
    G.T(Front, L, P(16.3, 0, 6), 0xFFD657);
    G.T(Front, R, P(16.3, 0, 6), 0xBF601E);
    G.T(P(10.5, -2.4, 16), P(10.5, 2.4, 16), P(7, 0, 22), 0xFFF8AD);
}

static void Mask(Paper& G, const Motion& A)
{
    const Frame& F = A.Head;
    const auto P = [&F](double X, double Y, double Z) { return F.At(X, Y, Z); };
    G.Band(F, -15, -4, 10, 10, 15, 16, InkCloth);
    G.Band(F, -4, 7, 15, 16, 15, 16, Panel);
    const V Crown = P(-3, 0, 17), Fore = P(15, 0, 9), Bridge = P(16.7, 0, 1);
    const V Nape = P(-18, 0, -1), Back = P(-15, 0, 11);
    for (int I : {-1, 1})
    {
        const float S = float(I);
        const bool Sun = I < 0;
        const V Brow = P(10, S * 15, 9), Cheek = P(6, S * 18, -3);
        const V Rear = P(-11, S * 13, 8), Jaw = P(7, S * 9, -13);
        const V WingTip = P(-12, S * 21, -8), Snout = P(20, 0, -7);
        G.T(Crown, Fore, Brow, Sun ? Ivory : Silk);
        G.T(Crown, Brow, Rear, Sun ? Silk : Frost);
        G.T(Crown, Rear, Back, Sun ? Ivory : Frost);
        G.T(Back, Rear, Nape, Sun ? Frost : Mint);
        G.T(Rear, P(-13, S * 11, -6), Nape, Sun ? Mint : Lake);
        G.T(Brow, Cheek, Rear, Sun ? Frost : Mint);
        G.T(Cheek, WingTip, Rear, Sun ? Mint : Lake);
        G.T(Rear, WingTip, P(-13, S * 11, -6), Sun ? Frost : Dusk);
        G.T(Cheek, Jaw, WingTip, Sun ? Lake : Dusk);
        G.T(Fore, Bridge, Brow, Sun ? Silk : Frost);
        G.T(Bridge, Brow, Cheek, Soot);
        G.T(Bridge, Cheek, Snout, Sun ? Ivory : Silk);
        G.T(Snout, Cheek, Jaw, Sun ? Frost : Mint);
        G.T(Snout, Jaw, P(14, 0, -14), Sun ? Lake : Dusk);
        G.T(P(16.6, S * 3, 2), P(12.5, S * 13, 6), P(13.8, S * 8, 1.5), Amber);
        G.T(P(17.5, S * 1.2, 5), P(14.9, S * 6, 10), P(16.8, S * 1.8, 11.5), Poppy);
        G.T(P(21, 0, -6.7), P(18.9, S * 3.6, -7), P(19, 0, -10.5), Soot);
        G.T(P(-14.4, S * 10.9, -2), P(-13.4, S * 20.5, -7), P(-13, S * 12.4, -5.5), Poppy);

        // Tall folded ears. The red inner fold reads from both directions.
        const double Flick = 1.45 * Sn(A.Time * 4.1f + S * 1.8f) * (1.f - A.Run);
        V Tip = P(-11 - 6 * FMath::Max(A.Run, A.Ride) * (1.f - A.End.Wind) - 6 * A.Boost - 3 * A.Slide - Flick,
                         S * (21 + Flick + A.Slide * 4), 36 - A.Slide * 10 + Flick);
        if (G.Outfit == 5)
        {
            Tip = P(-9 - 7 * A.Run, S * (14.8 + .36 * Flick), 23 - A.Slide * 6 + .54 * Flick);
        }
        const V Inside = P(-6, S * 3, 11), Outside = P(-4, S * 17.5, 3);
        const V Front = P(6.6, S * 11.5, 12), Ridge = P(-14, S * 12, 12);
        G.T(Inside, Tip, Ridge, Sun ? Silk : Frost);
        G.T(Outside, Tip, Ridge, Sun ? Mint : Lake);
        G.T(Inside, Tip, Front, Sun ? Ivory : Silk);
        G.T(Outside, Tip, Front, Sun ? Frost : Mint);
        G.T(Inside, Ridge, Outside, Deep);
        const V EarBack = Tip + V(-.55, 0, 0);
        G.T(Between(Inside, Ridge, .54f) - F.X * .7, Ridge - F.X * .65,
            Between(Ridge, EarBack, .78f) - F.X * .45, Sun ? Flame : Rouge);
        G.T(Front + F.X * .65, Between(Front, Outside, .68f) + F.X * .7,
            Between(Front, Tip, .74f) + F.X * .48, Sun ? Flame : Rouge);
        G.T(Between(Ridge, Tip, .82f) - F.X * .42, Between(Inside, Tip, .81f) - F.X * .42, Tip, Gold);
        G.T(Between(Ridge, Tip, .82f) - F.X * .42, Between(Outside, Tip, .82f) - F.X * .4, Tip, Amber);
    }
    // The black diamond at the nape mirrors the device on the cloak.
    G.Q(P(-16.8, 0, 9), P(-18, 5, 3.2), P(-19.2, 0, -4), P(-18, -5, 3.2), Deep);
    G.Q(P(-17.9, 0, 6.8), P(-18.8, 2.7, 3), P(-19.5, 0, -.7), P(-18.8, -2.7, 3), Gold);
}

// Smooth asymmetric running cycle. The first eighth of a stride is contact,
// the next quarter is heel recovery, then the knee leads the foot forward.
// Tuple coordinates are forward, height of ankle, and pitch in radians.
static V Step(float Phase)
{
    static const V Keys[] =
    {
        V(54, 10.8, -.10), V(-1, 10.0, 0), V(-56, 15.5, .35), V(-73, 32, .85),
        V(-79, 45, 1.12), V(-76, 49, 1.25), V(-64, 55, 1.37), V(-51, 58, 1.35),
        V(-39, 60, 1.20), V(-19, 59, 1.05), V(0, 57, 1.01), V(20, 54, .83),
        V(36, 51, .62), V(49, 46, .49), V(60, 37, .32), V(68, 22, .06)
    };
    const float Key = Phase * 16.f;
    const int I = int(Key);
    const float A = Key - float(I);
    const V& Prev = Keys[(I + 15) & 15];
    const V& Start = Keys[I & 15];
    const V& End = Keys[(I + 1) & 15];
    const V& Next = Keys[(I + 2) & 15];
    const V Cubic = Start * 3 - End * 3 + Next - Prev;
    const V Square = Prev * 2 - Start * 5 + End * 4 - Next;
    return Start + (End - Prev + (Square + Cubic * A) * A) * (.5 * A);
}

static void Shoe(Paper& G, const Frame& F, float Ride)
{
    const auto P = [&F, Ride](double X, double Y, double Z)
    {
        V Pt = F.At(X, Y, Z);
        Pt.Z = FMath::Max(Pt.Z, .55 * (1. - Ride));
        return Pt;
    };
    const V A = P(-10.5, 0, -9.5), B = P(19.5, 0, -7.5), C = P(-9, 0, 6);
    const V D = P(6, 0, 8), E = P(19, 0, -.5);
    for (int I : {-1, 1})
    {
        const float S = float(I);
        const V R = P(-8, S * 7, -9), T = P(13, S * 8, -8.5);
        const V J = P(-8.5, S * 7.2, -5), K = P(14, S * 8.2, -4.5);
        const V Heel = P(-11, 0, -5.5), Toe = P(20, 0, -4);
        const V Mid = P(4, S * 8, 4), Top = P(-6, S * 6.5, 6.5);
        G.Q(A, R, T, B, Soot);
        G.Q(A, R, J, Heel, Flame);
        G.Q(R, T, K, J, I < 0 ? Poppy : Rouge);
        G.Q(T, B, Toe, K, Amber);
        G.Q(Heel, J, Top, C, I < 0 ? Indigo : Deep);
        G.Q(J, K, Mid, Top, BlueBlack);
        G.T(K, Mid, E, Deep);
        G.T(K, E, Toe, Indigo);
        G.Q(C, Top, Mid, D, I < 0 ? Deep : Soot);
        G.T(Mid, D, E, Dusk);
        G.T(P(-11.7, 0, -4), P(-9, S * 6.8, 1), P(-9.9, 0, 4.6), Gold);
        G.T(P(-5, S * 7.8, -4), P(13.5, S * 8.5, -3.5), P(3, S * 8.7, .7), Silk);
    }
}

static void Leg(Paper& G, const Motion& A, int Side)
{
    const float S = float(Side);
    const bool Right = Side > 0;
    const V Hip = A.Waist.At(0, S * 10, 0);
    const V Cycle = Step(FMath::Frac(A.Stride + (Right ? 0.f : .50f)));
    V Foot = Between(V(Right ? -6 : 8, S * 16.5, 10), V(Cycle.X, S * 11, Cycle.Y), A.Run);
    float Pitch = float(Cycle.Z) * A.Run;
    const V Leap = Right ? V(2 + A.Rise * 23, 16, 21 + A.Rise * 40)
                          : V(-32 - A.Rise * 36, -18, 16 + A.Rise * 35);
    Foot = Between(Foot, Leap, A.Flight);
    Pitch = Blend(Pitch, (Right ? .4f : .7f) + A.Rise * .34f, A.Flight);
    Foot = Between(Foot, V(Right ? -53 : -77, S * 17, Right ? 37 : 56), A.Wings);
    Pitch = Blend(Pitch, 1.05f, A.Wings);
    Foot = Between(Foot, V(Right ? -17 : -73, S * 11, Right ? 21 : 44), A.Boost);
    Pitch = Blend(Pitch, Right ? .48f : 1.22f, A.Boost);
    Foot = Between(Foot, V(Right ? 91 : 58, S * 18, 9), A.Slide);
    Pitch = Blend(Pitch, Right ? -1.f : -.25f, A.Slide);
    Foot.Y += A.Lean * (-10. + Foot.X * .18);
    // Rotate about the toe at take-off. Do not let the front blade cut the road.
    Foot.Z = FMath::Max(Foot.Z, 9.7 * Cs(Pitch) + (Pitch < 0 ? -10.5 : 19.5) * Sn(Pitch));
    // The ray has a broad central saddle. Both soles fit inside |Y| < 57cm
    // through the full weight shift, even while steering hard.
    Foot = Between(Foot, Right ? V(-36, 36, 8.73) : V(35, -32, 8.73), A.Ride);
    Pitch = Blend(Pitch, .06657f, A.Ride);
    const V BasePole = V(1, S * (.28f + A.Impact * .32f), .1) * (1.f - A.Slide)
                     + V(.25, S * .42, 1.0) * A.Slide;
    V Pole = Between(BasePole, Right ? V(.64, .86, .1) : V(.91, -.39, .1), A.Ride);
    if (A.End.Weight > 0)
    {
        // Keep both feet locked after first contact. Compressing the knees,
        // rather than animating the ankles, absorbs the landing cleanly.
        const Salute& End = A.End;
        const V Plant(Right ? -15 : 18, S * 23, 8.73);
        const V Heel = Right ? V(19, 20, 65) : V(-47, -23, 51);
        Foot = Between(Foot, Between(Plant, Heel, End.Tuck), End.Weight);
        Pitch = Blend(Pitch, Blend(.06657f, Right ? .76f : 1.14f, End.Tuck), End.Weight);
        Pole = Between(Pole, V(1, S * (.39f + .35f * End.Catch), .28), End.Weight);
    }
    const V Knee = Hinge(Hip, Foot, Pole, 48.5f);

    const auto Thigh = [&](float X) { return Between(Hip, Knee, X); };
    const auto Shin = [&](float X) { return Between(Knee, Foot, X); };
    G.Link(Thigh(-.12f), Thigh(.47f), 10.4f, 12.5f, InkCloth, .90f);
    G.Link(Thigh(.47f), Thigh(.95f), 12.5f, 8.5f, InkCloth, .90f);
    G.Link(Thigh(.55f), Thigh(.65f), 12.55f, 11.6f, Right ? Lacquer : Panel, .92f);
    G.Link(Thigh(.84f), Shin(.14f), 9.1f, 8.55f, Panel);
    G.Link(Shin(.10f), Shin(.40f), 8.1f, 9.6f, InkCloth);
    G.Link(Shin(.40f), Shin(.91f), 9.6f, 5.65f, Panel);
    G.Link(Shin(.18f), Shin(.245f), 9.35f, 9.55f, Brass);
    G.Link(Shin(.63f), Shin(.82f), 8.45f, 7.15f, Enamel);
    G.Link(Shin(.82f), Shin(1.06f), 7.5f, 6.8f, InkCloth);
    G.Link(Shin(.85f), Shin(.94f), 7.9f, 7.4f, Lacquer);
    // Shin guard, two contrasting folds and a copper glint.
    const V Along = (Foot - Knee).GetSafeNormal();
    const V RightAxis = Cross(Along, V(1, 0, .1)).GetSafeNormal();
    const V Out = Cross(RightAxis, Along).GetSafeNormal();
    const V Point = Shin(.40f) + Out * 12.25;
    const V Corner = Knee + Out * 11.3;
    for (int I : {-1, 1})
    {
        const V Ridge = Shin(.15f) + RightAxis * (I * 7.3) + Out * 6.5;
        G.T(Corner, Ridge, Point, I < 0 ? Frost : Lake);
        G.T(Corner, Knee + RightAxis * (I * 7.1), Ridge, I < 0 ? Mint : Dusk);
    }
    float Angle = Blend(S * (.11f + .18f * (1.f - A.Run)) + A.Lean * .21f,
                        Right ? 1.06f : .16f, A.Ride);
    const float Plant = FMath::Max(A.Ride, A.End.Weight);
    Angle = Blend(Angle, S * (.29f - .19f * A.End.Tuck), A.End.Weight);
    Shoe(G, Basis(Foot, Angle, Pitch, S * .04f * (1.f - Plant)), Plant);
}

static void Arm(Paper& G, const Motion& A, int Side)
{
    const float S = float(Side);
    const bool Right = Side > 0;
    const Frame& F = A.Torso;
    const V Shoulder = F.At(0, S * 20, 46);
    const float Swing = -A.Sweep * S;
    const V Hang = V(4 + 3 * A.Breath, S * 10.5, -62);
    const V Pump = V(8 + 34 * Swing, S * (9 + 4 * (1 - FMath::Abs(Swing))), -43 + 34 * Swing + 19 * Swing * Swing);
    V Target = Shoulder + Between(Hang, Pump, A.Run);
    Target = Between(Target, Shoulder + (Right ? V(-39, 35, -19) : V(44, -25, 13)), A.Flight);
    Target = Between(Target, Shoulder + V(-16 - S * 15, S * 62, 11 + S * 7), FMath::Abs(A.Bank));
    Target = Between(Target, Shoulder + V(-30, S * 53, -19), A.Wings);
    Target = Between(Target, Shoulder + V(-57, S * 13, -29), A.Boost);
    Target = Between(Target, Shoulder + V(Right ? -23 : 33, S * 17, -54), A.Impact * .80f);
    Target = Between(Target, Right ? V(-62, 43, 12.9) : V(-4, -50, 34), A.Slide);
    const float Trim = 6.f * A.Swell + A.Lean * 11.f;
    const V Reach = V(Right ? -33 : 24, S * 52, (Right ? -31 : 34) - S * Trim + 3 * Sn(A.Time * 3.6f + S));
    Target = Between(Target, Shoulder + Reach.GetSafeNormal() * 61., A.Ride);
    const V BasePole = V(-1, S * .43f, -.44f - .38f * Swing) * (1.f - A.Slide) + V(-.7, S, .45) * A.Slide;
    V Pole = Between(BasePole, V(-.92, S * .1, -.62), A.Ride);
    if (A.End.Weight > 0)
    {
        const Salute& End = A.End;
        // The arms sweep behind on take-off, open like paper wings, then
        // swing down as the lead foot lands. The fist comes up in an arc.
        const V Brace(-9 - 33 * End.Load + 16 * End.Catch, S * (24 + 10 * End.Catch), -44);
        const V Open = V(S * 16, S * 60, 22 + S * (11 - End.Turn * 13)).GetSafeNormal() * 62.;
        const V Victory = Right ? V(8, 26, 56 + 3 * End.Crest + .6 * A.Breath) : V(9, -8, -37);
        const V SwingOut = Right ? V(21, 24, -1) : V(7, -8, -2);
        V Wrist = Between(Between(Brace, Open, End.Spread), Victory, End.Punch);
        Wrist += SwingOut * (4.f * End.Punch * (1.f - End.Punch));
        Target = Between(Target, Shoulder + Wrist, End.Weight);
        const V Guide = Between(V(-.94, S * .44, -.62), Right ? V(-1, .52, .06) : V(-.46, -1, -.36), End.Punch);
        Pole = Between(Pole, Guide, End.Weight);
    }
    const V Elbow = Hinge(Shoulder, Target, Pole, 33.f);
    const V Hand = Target;
    const auto Upper = [&](float X) { return Between(Shoulder, Elbow, X); };
    const auto Lower = [&](float X) { return Between(Elbow, Hand, X); };

    G.Link(Upper(-.18f), Upper(.34f), 9.f, 12.5f, Panel);
    G.Link(Upper(.34f), Upper(.75f), 12.6f, 10.5f, InkCloth);
    G.Link(Upper(.65f), Upper(.76f), 11.7f, 10.95f, Right ? Brass : Lacquer);
    G.Link(Upper(.73f), Upper(1.1f), 8.2f, 6.35f, InkCloth);
    G.Link(Lower(-.14f), Lower(.61f), 6.85f, 6.3f, Panel);
    G.Link(Lower(.16f), Lower(.65f), 7.9f, 6.45f, Right ? Enamel : InkCloth);
    G.Link(Lower(.61f), Lower(.96f), 6.7f, 5.25f, InkCloth);
    G.Link(Lower(.71f), Lower(.84f), 6.85f, 6.15f, Brass);
    const V Axis = (Hand - Elbow).GetSafeNormal();
    const V Fist = Hand + Axis * 6;
    G.Link(Lower(.88f), Fist, 5.f, 6.45f, Panel, .78f);
    G.Link(Fist, Fist + Axis * 5.3, 6.5f, 3.1f, InkCloth, .8f);
    G.Link(Hand - F.Y * (S * 3.9), Fist - F.Y * (S * 4.9), 2.7f, 2.2f, InkCloth);
}

static void Suit(Paper& G, const Motion& A)
{
    const Frame& F = A.Torso;
    G.Band(A.Waist, -9, 3, 9, 17, 14, 21, InkCloth);
    G.Band(A.Waist, 3, 13, 14, 21, 10, 15, Panel);
    G.Band(F, 2, 25, 11, 16, 10, 17, InkCloth);
    G.Band(F, 25, 44, 10, 17, 14, 23, Panel, false);
    G.Band(F, 44, 54, 14, 23, 10, 15, InkCloth);
    G.Band(F, 7, 15, 14, 19, 13, 18, Lacquer);
    G.Band(F, 9, 12.5f, 14.4f, 19.4f, 14, 19.4f, Brass);
    G.Band(F, 49, 60, 10, 12, 10, 10, InkCloth);
    for (int S : {-1, 1})
    {
        const V A1 = F.At(12, S * 1, 20), A2 = F.At(15.5, S * 3.5, 38);
        const V A3 = F.At(10, S * 16, 46), A4 = F.At(12, S * 13, 31);
        G.T(A1, A2, A4, S < 0 ? Indigo : BlueBlack);
        G.T(A3, A2, A4, S < 0 ? Dusk : Indigo);
        G.T(A1, A2, F.At(14, S * .6, 47), Gold);
        if (G.Outfit == 5)
        {
            // Broad cinnabar scales on the breastplate. Their lower edges
            // form a descending row of gold chevrons.
            for (int K = 0; K < 3; ++K)
            {
                const double Ht = 44.5 - K * 6.4;
                const V Top = F.At(17.1 - K * .6, S * 2.2, Ht - 2);
                const V Centre = F.At(17.2 - K * .6, S * 3.2, Ht - 8.8);
                const V Outer = F.At(12.4 - K * .45, S * (16.8 - K * 1.2), Ht + 3);
                const V Corner = F.At(13.6 - K * .5, S * (14.2 - K), Ht - 3);
                G.T(Top, Centre, Outer, K ? 0x7B1821 : 0xDF3017);
                G.T(Centre, Outer, Corner, K ? 0xD29139 : 0xFFE27A);
                G.T(Centre, Corner, F.At(14, S * (13.5 - K), Ht - 7), 0x43313B);
            }
        }
        G.T(F.At(0, S * 18, 12), F.At(-12, S * 28, -12 + 11 * A.Slide), F.At(-9, S * 11, 10), Deep);
    }
    // Wound collar doubles as the root of the two streamers.
    G.Band(F, 48, 54, 14, 22, 15.7f, 19, Lacquer);
    G.Band(F, 54, 62, 15.7f, 19, 14, 16, Lacquer);
    G.Band(F, 54, 56.4f, 16, 20, 15.7f, 19.5f, {Rouge, Poppy, Flame, Coral});
}

static void Cloak(Paper& G, const Motion& A)
{
    const Frame& F = A.Torso;
    const float Flow = Blend(Unit(A.Run + .5f * A.Flight + A.Boost + A.Ride),
                             1.f - A.End.Wind, A.End.Weight);
    const float Flap = Sn(A.Time * 10.3f) * Flow;
    const float Trail = 19.f + 19.f * Flow + 6.f * A.Boost + 13.f * A.Ride;
    const auto P = [&F, &A](double X, double Y, double Z)
    {
        // A crosswind lifts only the hanging part of the mantle at rest.
        // Keeping the collar pinned avoids sliding the cape over the mask.
        const float U = Unit(float((52. - Z) / 75.));
        const float Wind = A.Gust * U * U;
        const float Wave = Sn(A.Time * 3.9f - U * 5.f);
        V Pt = F.At(X - 12 * Wind, Y - (47 + 8 * Wave) * Wind,
                    Z + Wind * (23 + 7 * Wave) + A.Ride * U * U * 8);
        if (A.End.Weight > 0)
        {
            const double Sail = U * U * A.End.Weight;
            Pt += F.Y * (Sail * 29 * A.End.Turn)
                + F.Z * (Sail * (28 * A.End.Fall + 11 * A.End.Crest));
        }
        // The cloth rolls out on either side of the runner in a slide.
        Pt.Z = FMath::Max(Pt.Z, 4.5 + FMath::Abs(Y) * .12 + 2.5 * A.Slide);
        return Pt;
    };
    const V Top = P(-15, 0, 55), Chest = P(-23 - 3 * Flow, 0, 34);
    const V Split = P(-Trail + 1, 0, 13 + 2 * Flap);
    for (int I : {-1, 1})
    {
        const float S = float(I);
        const float Wave = 4.f * Sn(A.Time * 8.6f + S * 1.35f) * (.25f + Flow);
        const V Collar = P(-7, S * 21, 52), Shoulder = P(-15, S * 32, 40);
        const V Pleat = P(-25 - 2 * Flow, S * 16, 32);
        const V Edge = P(-Trail * .7, S * (29 + 5 * Flow), 16 + Wave);
        const V Flag = P(-Trail - 7 - 5 * Flow, S * (23 + 11 * Flow) - 5 * A.Lean, -12 + Wave);
        const V Tail = P(-Trail - 14 - Wave, S * (10 + 4 * Flow) - 9 * A.Lean, -23 + Wave);
        const V Low = P(-Trail - 8, S * 5, 1 + Flap);
        const V Upper = P(-18 - 2 * Flow, S * 12, 48);
        G.T(Top, Collar, Upper, I < 0 ? Coral : Flame);
        G.T(Upper, Collar, Shoulder, I < 0 ? Flame : Poppy);
        G.T(Top, Upper, Chest, I < 0 ? Flame : Poppy);
        G.T(Upper, Pleat, Chest, I < 0 ? Poppy : Rouge);
        G.T(Upper, Shoulder, Pleat, I < 0 ? Flame : Poppy);
        G.T(Pleat, Shoulder, Edge, I < 0 ? Poppy : Rouge);
        G.T(Chest, Pleat, Split, I < 0 ? Poppy : Rouge);
        G.T(Pleat, Edge, Flag, I < 0 ? Rouge : Wine);
        G.T(Pleat, Split, Low, Rouge);
        G.T(Pleat, Low, Tail, I < 0 ? Flame : Poppy);
        G.T(Pleat, Flag, Tail, I < 0 ? Poppy : Rouge);
        const V Lip = -F.X * .9;
        G.T(Shoulder + Lip, Edge + Lip, Between(Shoulder, Pleat, .34f) + Lip, Amber);
        G.T(Flag + Lip, Tail + Lip, Between(Pleat, Tail, .81f) + Lip, Gold);
        G.T(Tail + Lip, Between(Low, Tail, .40f) + Lip, Between(Pleat, Tail, .81f) + Lip, Silk);

        if (G.Outfit == 5)
        {
            // Gold leaf follows the existing cape seams, including their
            // folds in the air and their compressed pose during a slide.
            for (int K = 0; K < 3; ++K)
            {
                const float U = .255f + K * .186f;
                const V L = Between(Pleat, Low, U) + Lip;
                const V R = Between(Pleat, Flag, U) + Lip;
                const V ScalePeak = Between(Pleat, Tail, U - .025f) + Lip;
                const V Fold = Between(Pleat, Tail, U + .063f) + Lip * 1.8;
                const V Lower = Between(Pleat, Tail, U + .127f) + Lip;
                const bool Glint = Cs(A.Time * 5.9f - K * 1.87f + S) > .55f;
                G.T(L, ScalePeak, Fold, 0x5E1321);
                G.T(R, ScalePeak, Fold, 0x931520);
                G.T(L, Fold, Lower, Glint ? 0xFFF2A3 : 0xDE8B27);
                G.T(R, Fold, Lower, Glint ? 0xFFDA60 : 0xF8AD33);
            }
        }

        // A folded tern in flight. The negative-space triangle beneath the
        // wing visually separates the white sail from its golden reflection.
        const V A1 = P(-22 - 2 * Flow, S * 23, 45);
        const V B = P(-26 - 4 * Flow, S * 8.5, 40);
        const V C = P(-29 - 5 * Flow, S * 4.2, 30);
        const V D = P(-27 - 4 * Flow, S * 13.2, 32.5);
        G.T(A1, B, C, Ivory);
        G.T(A1, C, D, I < 0 ? Silk : Petal);
        G.T(P(-29 - 5 * Flow, S * 17, 31), P(-31 - 5 * Flow, S * 6, 28),
            P(-32 - 6 * Flow, S * 4, 21.5), Amber);
    }
    G.Q(P(-25 - 3 * Flow, 0, 44), P(-29 - 4 * Flow, 5, 34), P(-34 - 5 * Flow, 0, 19),
        P(-29 - 4 * Flow, -5, 34), Gold);
    G.T(P(-31 - 3 * Flow, 0, 39), P(-32 - 4 * Flow, 2.3, 33), P(-33 - 6 * Flow, 0, 29), Rouge);
    G.T(P(-31 - 3 * Flow, 0, 39), P(-32 - 4 * Flow, -2.3, 33), P(-33 - 6 * Flow, 0, 29), Poppy);
}

// A travelling pair of sine waves approximates the propagation of a flick
// down a silk streamer. Each keeps its own frequency and phase. Evaluating
// from the pose directly also gives replay and retry the same hanging folds.
static void Streamer(Paper& G, const Motion& A, int I)
{
    const float S = float(I);
    const bool Long = I < 0;
    const float Flow = Unit(A.Run + A.Flight * .42f + A.Boost + A.Ride);
    const float Flutter = A.End.Weight > 0 ? A.End.IncomingRate : 4.9f + 4.7f * Flow + 1.55f * A.Boost;
    const float Time = A.Time * Flutter + S * 1.7f;
    const float Length = (Long ? 166.f : 113.f) + 40.f * A.Boost + 22.f * A.Wings + 46.f * A.Ride;
    const float Bend = -A.Lean * 33.f - A.Bank * 24.f;
    const V Root = A.Torso.At(-12.5, S * 10.5, 56);
    const auto Centre = [&](float U)
    {
        const float Ease = U * (2.f - U);
        const float Wave = Sn(Time - U * 9.4f);
        const float Sway = Sn(Time * .67f - U * 5.2f);
        const double X = -Length * (.35 + .65 * Flow + .18 * A.Boost) * U - 11 * Sn(U * 3.14f);
        const double Y = S * ((Long ? 76.f : 60.f) + 23.f * A.Wings) * (.45 * Ease + .55 * U) * (.68 + .32 * Flow)
                       + Bend * U * U + Sway * Ease * (4.5 + 3 * Flow);
        const double Z = -U * Blend(Long ? 97.f : 76.f, Long ? 26.f : 16.f, Flow)
                       + (10 * Wave + 5.5 * Sn(Time * .4f + U * 5.3f)) * Ease
                       + (8.5 * Flow + 3) * Sn(U * 3.14f) + 14 * A.Boost * U;
        // Leave a window between the high leading hand and the low silk.
        const float Wake = Long ? 8 * U - 15 * Sn(U * 3.14f) : 25 * U;
        V Tail(X, Y + S * 15 * A.Ride * Ease, Z + A.Ride * (Wake + 4 * Wave * Ease));
        if (A.Gust > 0.f)
        {
            // Local -Y points to the right of the title screen. The longer
            // scarf leads, the other silk crosses the wake half a beat later.
            const float Crosswind = Sn(A.Time * 3.65f - U * 8.6f + S * 1.25f);
            const float Lift = Sn(A.Time * 2.32f - U * 5.8f);
            const V Idle(-55 * U - 13 * Sn(U * 3.14f),
                         -(Long ? 132.f : 110.f) * U - 7.f * Lift * Ease,
                         -(Long ? 24.f : 54.f) * U + 12 * Sn(U * 3.14f)
                             + (13.f * Crosswind + 6.f * Lift) * Ease);
            Tail = Between(Tail, Idle, A.Gust);
        }
        if (A.End.Weight > 0)
        {
            // The tail lags the shoulders through the turn. The change of
            // direction on impact sends a ripple up past the raised fist.
            const Salute& End = A.End;
            const float Ripple = Sn(A.Time * 3.65f + S * 1.25f - 8.6f * U);
            const float Eddy = Sn(A.Time * 2.32f - 5.8f * U);
            const float Rise = End.Pulse(.10f, .295f, .512f);
            const float Swirl = End.Pulse(.105f, .39f, .731f);
            const V WakeSpin(-Length * U * (1. - .36 * Swirl) - 10 * Sn(U * 3.14f),
                             S * (Long ? 73. : 53.) * Ease + 47 * U * U * Swirl,
                             -(23 + 31 * Rise) * U + 7 * Sn(U * 3.14f));
            const V Stream(-50 * U - 19 * Sn(U * 3.14f),
                           -(Long ? 133. : 109.) * U - 8 * Eddy * Ease,
                           -(Long ? 13. : 42.) * U + 14 * Sn(U * 3.14f));
            V SilkPath = Between(WakeSpin, Stream, End.Wind);
            SilkPath.Z += Ease * (12 * Ripple + 5 * Eddy + 49 * End.Fall + 22 * End.Crest);
            Tail = Between(Tail, SilkPath, End.Weight);
        }
        V Mid = Root + Tail;
        Mid.Z = FMath::Max(10. + .22 * FMath::Abs(Y) * A.Slide, Mid.Z);
        if (G.Outfit == 5)
        {
            // The extra forked hem needs a little more room when a fold
            // happens halfway through the recovery from a low slide.
            const double Clearance = G.Turn(Mid).Z;
            if (Clearance < 14.) Mid.Z += (14. - Clearance) / G.C;
        }
        return Mid;
    };
    V LastLo, LastHi, LastFold;
    V LastEmber(0, 0, 0);
    constexpr int Count = 22;
    V Mid = Centre(0), Prior = Mid;
    for (int K = 0; K <= Count; ++K)
    {
        const float U = K / float(Count);
        const V Beyond = Centre((K + 1) / float(Count));
        const V Tangent = (Beyond - Prior) * (Count * .5);
        const float Twist = Sn(Time * .67f - U * 7.6f);
        // A ribbon seen edge-on disappears. Roll the cross section along
        // its tangent so it retains width through the crest of each wave.
        const float Facing = Blend(S, -1.f, A.Gust);
        const V Across = V(-7.0 * Facing, -Facing * (Tangent.Z + .14 * Tangent.X) * .68 + 11 * Twist,
                           FMath::Max(22., Facing * Tangent.Y + 12)).GetSafeNormal();
        const double Width = (Long ? 8.3 : 6.4) * (1.06 - .41 * U) * Unit(9.6f * (1.f - U));
        const V Low = Mid - Across * Width;
        const V High = Mid + Across * Width;
        const V Ridge = Mid + V(-1.8, 1.35 * S, .2);
        const V EmberEdge = High + Across * (1.2 + U * 1.35);
        Prior = Mid;
        Mid = Beyond;
        if (K)
        {
            H Light = Twist > -.12f ? Flame : Poppy;
            H Dark = Twist > .32f ? Poppy : Rouge;
            if ((K == 16 || K == 18) && Long) { Light = Silk; Dark = Gold; }
            if (K == 17 && !Long) { Light = Gold; Dark = Amber; }
            if (G.Outfit == 5)
            {
                Light = K < 8 ? Flame : K < 15 ? Coral : K < 19 ? Amber : Gold;
                Dark = K < 8 ? Rouge : K < 16 ? Poppy : Flame;
                if (K == 14 || K == 16) { Light = Gold; Dark = 0x421225; }
                if (K < Count)
                {
                    const V Star = EmberEdge;
                    const V Edge = LastEmber;
                    G.Q(LastHi, Edge, Star, High, K > 17 ? 0xFFF6B5 : 0xFFC749);
                    if (K == 11 || K == 16 || K == 18)
                    {
                        const V Cinder = Star + Tangent.GetSafeNormal() * (9 + K * .49) + Across * (6.8 + Twist * 3);
                        G.T(Edge, Star, Cinder, K > 12 ? 0xFFED95 : 0xFF9930);
                        G.T(Star, Cinder, Beyond + Across * Width, 0xF85B1B);
                    }
                }
            }
            if (K == Count)
            {
                G.T(LastHi, LastFold, High, Gold);
                G.T(LastFold, LastLo, Low, Amber);
            }
            else
            {
                G.Q(LastHi, LastFold, Ridge, High, Light);
                G.Q(LastFold, LastLo, Low, Ridge, Dark);
            }
        }
        LastLo = Low;
        LastHi = High;
        LastFold = Ridge;
        LastEmber = EmberEdge;
    }
}

// A mechanical fan of paper remiges opens from the shoulder blades. All
// leading edges have a warm stripe and each trailing feather is a kite.
static void Sail(Paper& G, const Motion& A, int I)
{
    const float S = float(I);
    const float Open = A.Wings;
    if (Open < .025f) return;
    const V Root = A.Torso.At(-14, 15 * S, 43);
    const float Flex = .085f * Sn(A.Time * 4.5f) + .19f * S * A.Lean;
    const auto W = [&](double X, double Y, double Z)
    {
        return Root + V(X + Y * (Open - 1.f) * .45, Y * S, Z + Flex * Y) * Open;
    };
    const V Hub = W(-6, 2, 0), Elbow = W(18, 73, 38), Cap = W(13, 75, 48);
    const V Tip = W(-63, 186, 60), Spur = W(-34, 89, 24);
    G.T(Hub, Cap, Elbow, Gold);
    G.T(Tip, Cap, Elbow, Amber);
    G.T(Hub, Elbow, Spur, I < 0 ? Ivory : Frost);
    G.T(Elbow, Spur, Tip, Silk);
    G.T(Spur, W(-26, 146, 38), Tip, Mint);
    G.T(Hub, W(-4, 8, 13), Cap, Poppy);
    G.T(Cap, W(-41, 159, 63), Tip, Flame);
    for (int K = 0; K < 5; ++K)
    {
        const float U = K / 5.f, U2 = (K + 1) / 5.f;
        const V Start = Between(Hub, Spur, U), Next = Between(Hub, Spur, U2);
        const V Inner = W(-59 - 10 * U, 24 + 122 * U, -25 + 63 * U);
        const V Outer = W(-59 - 10 * U2, 24 + 122 * U2, -25 + 63 * U2);
        const V Blade = W(-99 + 7 * U, 39 + 143 * U, -45 + 87 * U);
        const V Fold = Between(Blade, Next, .45f) + V(-2, 0, 6 * Open);
        G.T(Start, Next, Fold, K % 2 ? Frost : Ivory);
        G.T(Start, Fold, Inner, K % 2 ? Lake : Mint);
        G.T(Outer, Fold, Next, Silk);
        G.T(Inner, Fold, Blade, K % 2 ? Indigo : Dusk);
        G.T(Outer, Fold, Blade, K % 2 ? Ivory : Frost);
        G.T(Blade, Between(Blade, Outer, .36f) + V(-.45, 0, 0),
            Between(Blade, Fold, .44f) + V(-.45, 0, 0), K % 2 ? Amber : Poppy);
    }
}
} // namespace FoldHeroArt

void DrawFoldHero(FFoldMesh& M, const FFoldPose& P)
{
    using namespace FoldHeroArt;
    const Motion A(P);
    const float Roll = .79f * A.Bank * (1.f - .65f * A.Slide);
    float Lift = 18.f * FMath::Abs(A.Bank) * A.Slide;
    if (A.End.Weight > 0) Lift += 27.f * FMath::Abs(A.Bank) * A.End.Weight;
    Paper G(M, Roll, Lift, P.Outfit);
    Suit(G, A);
    G.Part = Paper::Fabric::Mask;
    Mask(G, A);
    if (P.Outfit == 5) DragonCrown(G, A);
    G.Part = Paper::Fabric::Cape;
    Cloak(G, A);
    for (int I : {-1, 1})
    {
        G.Part = Paper::Fabric::Suit;
        Leg(G, A, I);
        Arm(G, A, I);
        G.Part = Paper::Fabric::Cape;
        Streamer(G, A, I);
        G.Part = Paper::Fabric::Sail;
        Sail(G, A, I);
    }
}
