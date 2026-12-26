#pragma once

#include "FoldMesh.h"

// All geometry is expressed in the supplied local frame. None of these
// routines changes the transform, fog, wash or desaturation on the mesh.
// Time is in seconds. Charge and the two independent phases run from 0 to 1.
void DrawFoldPearl(FFoldMesh& M, float Time, float Size, float Charge);
void DrawFoldGuard(FFoldMesh& M, float Time, float Phase, bool Perfect);
void DrawFoldPhoenix(FFoldMesh& M, float Time, float Phase, bool Perfect);
