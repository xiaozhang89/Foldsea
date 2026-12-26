#pragma once

#include "CoreTypes.h"

struct FFoldMesh;

// Local space in centimetres, +X forward, +Y right, feet on Z=0.
// Unit envelopes except Time (seconds), DistanceCm, VerticalSpeed (cm/s),
// and signed Fold and Lean (-1 left, +1 right). Run is ground locomotion.
struct FFoldPose
{
    float Time = 0.f;
    float DistanceCm = 0.f;
    float Run = 0.f;
    float Air = 0.f;
    float VerticalSpeed = 0.f;
    float Slide = 0.f;
    float Dash = 0.f;
    float Fold = 0.f;
    float Lean = 0.f;
    float Land = 0.f;
    float Glide = 0.f;
    int32 Outfit = 0;
    float Ride = 0.f; // 0 on foot, 1 balanced on the golden ray
    // A 1.35 s sprint-to-salute. 0 is normal play, 1 holds the final pose.
    // Animate the world-space jump and yaw over [0.12, 0.70] separately.
    float Finish = 0.f;

    // Right and left heel strikes occur at 0 and half a stride.
    static constexpr float StrideCm = 880.f;
};

void DrawFoldHero(FFoldMesh& M, const FFoldPose& P);
