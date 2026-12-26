#pragma once

#include "FoldMesh.h"

// Local course coordinates. The caller positions each piece on its gravity plane.
void DrawFoldRoad(FFoldMesh& M, float Length, int32 Seed, int32 Side, int32 Lod, bool Start, bool End);
void DrawFoldProp(FFoldMesh& M, EFoldProp Type, float Time, int32 Side, int32 Lod);
