#pragma once

#include "FoldMesh.h"

// Both endpoints are waist positions in the caller's identity frame.
// Strength builds with co-operation. Pulse and Fault decay from 1 to 0.
// Wings unfolds from 0 to 1 and back again through a shared bridge jump.
void DrawFoldThread(FFoldMesh& M, float Time, FVector Left, FVector Right,
                    float Strength, float Pulse, float Wings, float Fault);
