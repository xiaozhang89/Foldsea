#pragma once
#include "CoreMinimal.h"
#include "FoldTypes.h"
#include "ProceduralMeshComponent.h"

namespace Fold
{
    FORCEINLINE FColor Ink(uint32 Rgb)
    {
        return FColor(uint8(Rgb >> 16), uint8(Rgb >> 8), uint8(Rgb), 255);
    }
    FORCEINLINE FColor Mix(FColor A, FColor B, float T)
    {
        T = FMath::Clamp(T, 0.f, 1.f);
        return FColor(uint8(A.R+(B.R-A.R)*T+.5f),uint8(A.G+(B.G-A.G)*T+.5f),
                      uint8(A.B+(B.B-A.B)*T+.5f),255);
    }
}

// Flat, unlit paper faces. The vertex stream is intentionally sRGB. Each sheet
// can carry a separate pose, depth wash and ink treatment within one draw call.
struct FFoldMesh
{
    FProcMeshSection Section;
    FVector O = FVector::ZeroVector;
    FVector X = FVector::ForwardVector;
    FVector Y = FVector::RightVector;
    FVector Z = FVector::UpVector;
    FColor Wash = FColor::White;
    float Haze = 0.f;
    float FogFactor = 0.f;
    float FogStart = 0.f;
    float Desaturate = 0.f;

    void Reset(int32 Faces = 0)
    {
        Section.ProcVertexBuffer.Reset();
        Section.ProcIndexBuffer.Reset();
        Section.SectionLocalBox.Init();
        Section.bEnableCollision = false;
        Section.bSectionVisible = true;
        if (Faces>0)
        {
            Section.ProcVertexBuffer.Reserve(Faces*3);
            Section.ProcIndexBuffer.Reserve(Faces*3);
        }
        Identity();
    }
    void Identity()
    {
        O = FVector::ZeroVector; X = FVector::ForwardVector;
        Y = FVector::RightVector; Z = FVector::UpVector;
        Haze = FogFactor = FogStart = Desaturate = 0.f;
    }
    FORCEINLINE FVector Point(const FVector& P) const { return O+X*P.X+Y*P.Y+Z*P.Z; }
    FORCEINLINE void Vertex(const FVector& P, FColor C)
    {
        FProcMeshVertex& V = Section.ProcVertexBuffer.AddDefaulted_GetRef();
        V.Position = Point(P);
        Section.SectionLocalBox += V.Position;
        const float Fade = Haze + FMath::Max(0.f,float(V.Position.X) - FogStart)*FogFactor;
        if (Desaturate>0.f)
        {
            uint8 L = (int32(C.R)*70 + int32(C.G)*156 + int32(C.B)*30) >> 8;
            C = Fold::Mix(C,FColor(L,L,L),Desaturate);
        }
        V.Color = Fade > 0.f ? Fold::Mix(C,Wash,Fade) : C;
    }
    FORCEINLINE void TriC(const FVector& A,const FVector& B,const FVector& C,FColor U,FColor V,FColor W)
    {
        const uint32 I = Section.ProcVertexBuffer.Num();
        Vertex(A,U); Vertex(B,V); Vertex(C,W);
        auto& Index = Section.ProcIndexBuffer;
        Index.Add(I); Index.Add(I+1); Index.Add(I+2);
    }
    FORCEINLINE void QuadC(const FVector& A,const FVector& B,const FVector& C,const FVector& D,FColor U,FColor V,FColor W,FColor T)
    {
        const uint32 I = Section.ProcVertexBuffer.Num();
        Vertex(A,U); Vertex(B,V); Vertex(C,W); Vertex(D,T);
        auto& Index = Section.ProcIndexBuffer;
        Index.Add(I);Index.Add(I+1);Index.Add(I+2);
        Index.Add(I);Index.Add(I+2);Index.Add(I+3);
    }
    FORCEINLINE void Tri(const FVector& A,const FVector& B,const FVector& C,FColor Col)
    {
        TriC(A,B,C,Col,Col,Col);
    }
    FORCEINLINE void Quad(const FVector& A,const FVector& B,const FVector& C,const FVector& D,FColor Col)
    {
        QuadC(A,B,C,D,Col,Col,Col,Col);
    }
    void Box(FVector Center,FVector HalfExtent,FColor Col);
    void Beam(FVector A,FVector B,float Radius,FColor Col,int32 Sides=5);
    int32 Count() const { return Section.ProcIndexBuffer.Num()/3; }
};