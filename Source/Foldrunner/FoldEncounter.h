#pragma once
struct FFoldMesh;
struct FFoldPlay;

// The dragon and reflected paper bird share an exact crossing point.
void DrawFoldEncounter(FFoldMesh& M, const FFoldPlay& L,float T,float Sky,bool Title);
