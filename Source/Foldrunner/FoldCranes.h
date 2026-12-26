#pragma once

struct FFoldMesh;

// World-space accompaniment for the two-player course. Portrait blends
// from the chase camera (0) to the book's front page (1).
void DrawFoldCranes(FFoldMesh& M, float Time, float DistanceCm, float Sky, float Portrait, float Detail);
