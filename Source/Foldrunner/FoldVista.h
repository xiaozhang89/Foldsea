#pragma once

struct FFoldMesh;

// Everything beyond the course. Distance drives parallax, time drives the
// animals and the wind. At rest the landscape stays put and keeps breathing.
void DrawFoldVista(FFoldMesh& Mesh, float Time, float DistanceCm, float Palette, float Portrait=0.f, bool Whale=true);
