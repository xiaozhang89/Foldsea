#include "FoldMesh.h"

void FFoldMesh::Box(FVector Center, FVector HalfExtent, FColor Col)
{
    FVector L = Center-HalfExtent, H = Center+HalfExtent;
    FVector A(L.X,L.Y,L.Z), B(H.X,L.Y,L.Z), C(H.X,H.Y,L.Z), D(L.X,H.Y,L.Z);
    FVector U(0,0,2*HalfExtent.Z);
    Quad(A+U,B+U,C+U,D+U,Col);
    FColor Sh = Fold::Mix(Col,FColor::Black,0.16f);
    Quad(A,B,C,D,Sh);
    Quad(A,B,B+U,A+U,Sh);
    Quad(C,D,D+U,C+U,Sh);
    Sh = Fold::Mix(Col,FColor::Black,0.07f);
    Quad(B,C,C+U,B+U,Sh);
    Quad(D,A,A+U,D+U,Sh);
}
void FFoldMesh::Beam(FVector A,FVector B,float Radius,FColor Col,int32 Sides)
{
    FVector D=(B-A).GetSafeNormal();
    if (D.IsNearlyZero()) return;
    FVector U,V; D.FindBestAxisVectors(U,V);
    U*=Radius;V*=Radius;
    FVector Prev=U;
    Sides=FMath::Max(3,Sides);
    for (int32 I=1;I<=Sides;++I)
    {
        float Sn,Cs; FMath::SinCos(&Sn,&Cs,2.f*PI*I/Sides);
        FVector Next=U*Cs+V*Sn;
        Quad(A+Prev,A+Next,B+Next,B+Prev,Fold::Mix(Col,FColor::Black,0.09f*(1.f-Cs)));
        Tri(A,A+Prev,A+Next,Col); Tri(B,B+Next,B+Prev,Col);
        Prev=Next;
    }
}