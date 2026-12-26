#pragma once
#include "FoldPlay.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/Paths.h"
#include "TextureResource.h"

namespace Print
{
using V=FVector2D;
using C=FLinearColor;
using Action=ECmd;
using UI=EFoldScreen;
enum Type { Text, Brush, Tall, Fast, TextSmall, BrushSmall, TallSmall, FastSmall };
inline C Paint(uint32 Hex,float Alpha=1.f)
{
    C R=C::FromSRGBColor(Fold::Ink(Hex));R.A=Alpha;return R;
}
inline C A(C Tint,float Alpha){Tint.A=Alpha;return Tint;}
inline const C Paper=Paint(0xFFF1CD),Black=Paint(0x0B2430),Crimson=Paint(0xDA402D),White=Paint(0xFFFAE9),
    Jade=Paint(0x7BF0CE),Gold=Paint(0xFFCF68),Ivory=Paint(0xF7E9C6),Dark=Paint(0x09202F),Steel=Paint(0x395F63);
inline float Sin(float X){return FMath::Sin(X);}
inline float Cos(float X){return FMath::Cos(X);}
inline float Sat(float X){return FoldSim::Unit(X);}
inline FString Time(float Seconds)
{
    int32 N=FMath::Max(0,FMath::RoundToInt(100.f*Seconds));
    return FString::Printf(TEXT("%02d:%02d.%02d"),N/6000,(N/100)%60,N%100);
}
inline FString Number(int32 Amount)
{
    return FString::FromInt(Amount);
}
inline FString ModeName(int32 I)
{
    const TCHAR* Names[]={TEXT("归潮之旅"),TEXT("风暴竞速"),TEXT("无尽长卷"),TEXT("今日一卷"),TEXT("逐龙解印"),TEXT("比翼双行")};
    return Names[FMath::Clamp(I,0,5)];
}
inline FString Wear(int32 I)
{
    const TCHAR* Names[]={TEXT("朱羽"),TEXT("月白"),TEXT("金乌"),TEXT("霓夜"),TEXT("青鸾"),TEXT("烛龙")};
    return Names[FMath::Clamp(I,0,5)];
}
inline FString EnName(int32 I)
{
    const TCHAR* Names[]={TEXT("VOYAGE"),TEXT("TEMPEST"),TEXT("ENDLESS"),TEXT("DAILY"),TEXT("UNBOUND"),TEXT("TOGETHER")};
    return Names[FMath::Clamp(I,0,5)];
}
inline FString Keys(bool Pad,const TCHAR* Board,const TCHAR* Gamepad)
{
    return Pad?Gamepad:Board;
}
struct FStamp
{
    int32 Code,X,Y,W,H,Em;
    float Left,Top,Advance,Reserved;
};
struct FFontBook
{
    TMap<int32,FStamp> Glyph;
    TStrongObjectPtr<UTexture2D> Texture;
    FVector2D Pixel=FVector2D::ZeroVector;
    FFontBook()
    {
        static_assert(sizeof(FStamp)==40);
        TArray<uint8> Data;
        const FString Name=FPaths::ProjectContentDir()/TEXT("Folio/Fonts/Letters.atlas");
        if(!FFileHelper::LoadFileToArray(Data,*Name) || Data.Num()<12)
        {
            UE_LOG(LogTemp,Error,TEXT("FOLD failed to load lettering %s"),*Name);return;
        }
        int32 Header[3];
        FMemory::Memcpy(Header,Data.GetData(),12);
        const int32 W=Header[0],H=Header[1],N=Header[2];
        if(W<=0 || W>8192 || H<=0 || H>8192 || N<1 || N>10000 || Data.Num()!=12+40*N+W*H)return;
        for(int32 I=0;I<N;++I)
        {
            FStamp K; FMemory::Memcpy(&K,Data.GetData()+12+I*40,40);Glyph.Add(K.Code,K);
        }
        Pixel=V(1./W,1./H);
        Texture.Reset(UTexture2D::CreateTransient(W,H,PF_B8G8R8A8));
        Texture->Filter=TF_Bilinear;
        Texture->SRGB=true;
        Texture->NeverStream=true;
        Texture->LODGroup=TEXTUREGROUP_UI;
        FTexture2DMipMap& M=Texture->GetPlatformData()->Mips[0];
        FColor* Bits=static_cast<FColor*>(M.BulkData.Lock(LOCK_READ_WRITE));
        const uint8* Coverage=Data.GetData()+12+N*40;
        for(int32 I=0;I<W*H;++I) Bits[I]=FColor(255,255,255,Coverage[I]);
        M.BulkData.Unlock();
        Texture->UpdateResource();
        UE_LOG(LogTemp,Display,TEXT("FOLD LETTERS %d glyphs %dx%d"),N,W,H);
    }
    const FStamp* Get(TCHAR Code,Type Face) const
    {
        const FStamp* Stamp=Glyph.Find(int32(Face)*65536+int32(Code));
        if(!Stamp && Face==Brush)Stamp=Glyph.Find(int32(BrushSmall)*65536+int32(Code));
        if(!Stamp && Face!=Text)Stamp=Glyph.Find(int32(Code));
        return Stamp;
    }
};
struct Sheet
{
    UCanvas* Canvas;
    FFoldPlay& L;
    float S=1.f,DX=0.f,DY=0.f,W=1600.f,H=900.f;
    TArray<FCanvasUVTri> Batch;
    FFontBook& Book;
    explicit Sheet(UCanvas* In,FFoldPlay& InPlay,FFontBook& Glyphs): Canvas(In),L(InPlay),Book(Glyphs)
    {
        S=FMath::Min(In->SizeX/1600.f,In->SizeY/900.f);
        if(S<.01f)S=1;
        W=In->SizeX/S;H=In->SizeY/S;
        DX=(In->SizeX-1600*S)*.5f;DY=(In->SizeY-900*S)*.5f;
        L.HudScale=S;L.HudX=DX;L.HudY=DY;
        L.Actions.Reset();
        Batch.Reserve(500);
    }
    ~Sheet(){ Flush(); }
    V At(float X,float Y)const {return V(DX+X*S,DY+Y*S);}
    V At(V P)const{return V(DX+P.X*S,DY+P.Y*S);}
    void Flush()
    {
        if(Batch.Num()==0)return;
        const FTexture* Tex=Book.Texture.IsValid()?Book.Texture->GetResource():nullptr;
        FCanvasTriangleItem F(Batch,Tex?Tex:GWhiteTexture);
        F.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(F);
        Batch.Reset();
    }
    void Tri(V U,V V1,V W1,C P,C Q,C R)
    {
        FCanvasUVTri& T=Batch.AddDefaulted_GetRef();
        T.V0_Pos=At(U); T.V1_Pos=At(V1); T.V2_Pos=At(W1);
        T.V0_UV=T.V1_UV=T.V2_UV=Book.Pixel*4.5;
        T.V0_Color=P;T.V1_Color=Q;T.V2_Color=R;
    }
    void Tri(V U,V V1,V W1,C P){Tri(U,V1,W1,P,P,P);}
    void Quad(V U,V V1,V W1,V D,C P){Tri(U,V1,W1,P);Tri(U,W1,D,P);}
    void Rect(float X,float Y,float Width,float Height,C P)
    {
        Quad({X,Y},{X+Width,Y},{X+Width,Y+Height},{X,Y+Height},P);
    }
    void Gradient(float X,float Y,float Width,float Height,C P,C Q,bool Vertical=false)
    {
        V U(X,Y),V1(X+Width,Y),W1(X+Width,Y+Height),D(X,Y+Height);
        Tri(U,V1,W1,P,Vertical?P:Q,Q);
        Tri(U,W1,D,P,Q,Vertical?Q:P);
    }
    void Fill(C P){Rect(800-W/2-2,450-H/2-2,W+4,H+4,P);}
    void Slash(float X,float Y,float Width,float Height,C P,float Cut=14)
    {
        Quad({X+Cut,Y},{X+Width,Y},{X+Width-Cut,Y+Height},{X,Y+Height},P);
    }
    void Line(float X,float Y,float U,float Z,float Thickness,C Tint)
    {
        V B(X,Y),E(U,Z);
        V Shift=V(Y-Z,U-X).GetSafeNormal()*(Thickness*.5);
        Quad(B-Shift,B+Shift,E+Shift,E-Shift,Tint);
    }
    void Gem(float X,float Y,float R,C P,float Ratio=1.f)
    {
        Quad({X,Y-R},{X+R*Ratio,Y},{X,Y+R},{X-R*Ratio,Y},P);
    }
    void Arrow(float X,float Y,int Side,float R,C P)
    {
        Line(X-Side*R*.47f,Y-R,X+Side*R*.48f,Y,R*.31f,P);
        Line(X-Side*R*.47f,Y+R,X+Side*R*.48f,Y,R*.31f,P);
    }
    void Arc(float X,float Y,float Radius,float Thickness,float Start,float Sweep,C P,int N=48)
    {
        if(FMath::Abs(Sweep)<.0001f || N<1)return;
        auto Point=[&](float R,float T){return V(X+R*Cos(T),Y+R*Sin(T));};
        for(int I=0;I<N;++I)
        {
            float U=Start+I*Sweep/N, Q=Start+(I+1)*Sweep/N;
            if(Thickness>=Radius) Tri({X,Y},Point(Radius,U),Point(Radius,Q),P);
            else Quad(Point(Radius,U),Point(Radius,Q),Point(Radius-Thickness,Q),Point(Radius-Thickness,U),P);
        }
    }
    void Bird(float X,float Y,float R,C Tint)
    {
        Tri({X-R,Y-R*.53f},{X+R*.17f,Y},{X-R*.15f,Y+R*.49f},Tint);
        Tri({X+R*.17f,Y},{X+R,Y-R*.7f},{X+R*.35f,Y+R*.47f},Tint);
        Tri({X-R*.15f,Y+R*.49f},{X+R*.15f,Y+R*.11f},{X+R*.12f,Y+R*.78f},Tint);
    }
    void Seal(float X,float Y,float R,C Tint,C Base)
    {
        auto Pt=[&](float DX1,float DY1){return V(X+DX1*R,Y+DY1*R);};
        for(double Side:{-1.,1.})
        {
            Tri(Pt(.82f*Side,-1.f),Pt(.64f*Side,.21f),Pt(.18f*Side,-.35f),Tint);
            Tri(Pt(.65f*Side,-.64f),Pt(.51f*Side,-.16f),Pt(.34f*Side,-.31f),Base);
            Tri(Pt(0,-.57f),Pt(.89f*Side,.28f),Pt(0,.93f),Tint);
            Tri(Pt(.74f*Side,-.09f),Pt(.24f*Side,.41f),Pt(.19f*Side,.23f),Base);
        }
        Gem(X,Y+.5f*R,.16f*R,Base,1.4f);
        Gem(X,Y-.25f*R,.19f*R,Base,.55f);
    }
    float Label(const FString& Name,float X,float Y,float Size,C Tint,Type Kind=Text,float Align=0,bool Shade=false)
    {
        if(Name.IsEmpty() || Tint.A<=.001f || !Book.Texture.IsValid())return 0;
        const float Pixels=Size*S;
        if((Kind==Text && Pixels<32.f) || (Kind==Brush && Pixels<109.f) ||
           (Kind==Tall && Pixels<42.f) || (Kind==Fast && Pixels<68.f)) Kind=Type(int(Kind)+4);
        float Width=0;
        for(TCHAR Letter:Name)
        {
            if(const FStamp* K=Book.Get(Letter,Kind)) Width+=K->Advance*Size/K->Em;
        }
        auto PrintLine=[&](float Plus,C Dye)
        {
            float Pen=X-Width*Align+Plus*.67f;
            for(TCHAR Letter:Name)
            {
                const FStamp* K=Book.Get(Letter,Kind);
                if(!K)continue;
                float Unit=Size/K->Em;
                if(Letter!=TCHAR(' '))
                {
                    float Left=Pen+K->Left*Unit, Top=Y+Plus+K->Top*Unit;
                    float Right=Left+K->W*Unit, Bottom=Top+K->H*Unit;
                    Tri({Left,Top},{Right,Top},{Right,Bottom},Dye);
                    Tri({Left,Top},{Right,Bottom},{Left,Bottom},Dye);
                    FCanvasUVTri& Q=Batch[Batch.Num()-2];
                    FCanvasUVTri& R=Batch.Last();
                    Q.V0_UV=R.V0_UV=Book.Pixel*V(K->X,K->Y);
                    Q.V1_UV=Book.Pixel*V(K->X+K->W,K->Y);
                    Q.V2_UV=R.V1_UV=Book.Pixel*V(K->X+K->W,K->Y+K->H);
                    R.V2_UV=Book.Pixel*V(K->X,K->Y+K->H);
                }
                Pen+=K->Advance*Unit;
            }
        };
        if(Shade)PrintLine(2.35f,A(Dark,.86f*Tint.A));
        PrintLine(0,Tint);
        return Width;
    }
    void Center(const FString& Name,float X,float Y,float Size,C Tint,Type Kind=Text,bool Sh=false){Label(Name,X,Y,Size,Tint,Kind,.5f,Sh);}
    void End(const FString& Name,float X,float Y,float Size,C Tint,Type Kind=Text,bool Sh=false){Label(Name,X,Y,Size,Tint,Kind,1,Sh);}
    bool Link(Action What,float X,float Y,float Width,float Height)
    {
        FBox2D Area({X,Y},{X+Width,Y+Height});
        L.Actions.Add({Area,What});return !L.Pad && Area.IsInside(L.Mouse);
    }
    void Key(const FString& Name,float X,float Y,float Width=42,float Height=34,C Tint=Paper,C Ink=Black)
    {
        Slash(X-Width*.5f,Y-Height*.5f+3,Width,Height,A(Ink,.26f),6);
        Slash(X-Width*.5f,Y-Height*.5f,Width,Height,Tint,6);
        Center(Name,X,Y-.6f,Height*.68f,Ink,Tall);
    }
    void Button(Action What,float X,float Y,float Width,const FString& Name,const FString& Code,bool Focus=false)
    {
        bool Hover=Link(What,X,Y,Width,64);
        C Base=Hover?Paint(0xEB462B):Focus?Crimson:Black;
        float E=Hover?4.f:0.f;
        Slash(X+4,Y+5,Width,64,A(Black,.19f),16);
        Slash(X-E,Y,Width+E*2,64,Base,16);
        if(Focus) Slash(X-7-E,Y,4,64,Base,16);
        Label(Name,X+31,Y+31,26,White);
        if(!Code.IsEmpty()) Key(Code,X+Width-59,Y+32,Code.Len()>=4?75:49,33,Paper,Base);
    }
    void Home();
    void Album();
    void Panel(const FString& Title,const FString& Roman,float Width=800,float Height=685);
    void Guide();
    void Options();
    void Pause();
    void Exit();
    void Results();
    void Run();
    void Duet();
    void Hints();
};
}