#pragma once
#include "FoldMesh.h"

// Boss art in the same world frame as DrawFoldVista. Returns the current
// position of the pearl between the dragon's jaws, in world centimetres.
FVector DrawFoldDragon(FFoldMesh& M, float Time, float Sky, float Side,
                       float Attack, float Hit, float Freedom, float Detail);
