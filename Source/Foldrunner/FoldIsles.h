#pragma once

struct FFoldMesh;

// Run only, in the same identity frame as DrawFoldVista. Travel is in cm.
// Both detail levels keep the same landmarks and the same encounter timing.
void DrawFoldIsles(FFoldMesh& M, float Time, float TravelCm, float Palette, float Detail);
