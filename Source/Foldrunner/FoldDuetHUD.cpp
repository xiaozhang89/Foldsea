#include "FoldPrint.h"

namespace Print
{
void Sheet::Duet()
{
    if(L.Cinematic)return;
    const auto& Sim=L.Sim;
    const auto& D=Sim.Pair;
    const auto& R=Sim.R;
    const auto* Beat=Sim.NextBeat();
    const float Eta=Sim.BeatETA();
    const float Edge=800-W*.5f,Top=450-H*.5f;
    const float T=L.Age;
    const C Warm=Paint(0xFF9969),Blue=Paint(0x76D6FE);
    if(L.Flash>0 && L.User.Motion)Fill(A(White,L.Flash*.52f));
    Gradient(Edge,Top,W,163-Top,A(Dark,.36f),A(Dark,0),true);
    Gradient(Edge,682,W,450+H*.5f-682,A(Dark,0),A(Dark,.62f),true);
    Slash(39,36,270,75,A(Dark,.93f),19);Slash(32,36,5,75,Warm,19);
    Label(FString::Printf(TEXT("%06d"),R.Total()),67,68,50,White,Fast);
    Gem(266,72,25,Gold);
    Center(TEXT("x")+Number(R.Multiplier()),266,70,23,Black,Fast);
    Slash(34,114,220,44,A(Dark,.89f),12);
    for(int I=0;I<FoldSim::DuoHearts;++I)
    {
        const C Dye=I<R.Hearts?Paint(0xFF745B):Steel;
        const float X=62.f+40*I;
        // The silhouette is cut from two folded half-hearts.
        Tri({X,131},{X-14,134},{X,148},Dye);
        Tri({X,131},{X-9,125},{X-14,134},Dye);
        Tri({X,131},{X,148},{X+14,134},Dye);
        Tri({X,131},{X+14,134},{X+9,125},Dye);
        if(I<R.Hearts)Line(X-8,129,X-11,134,2,Paper);
    }
    Slash(1302,36,195,75,A(Dark,.93f),19);
    End(Number(D.Sync),1411,68,52+6*Sat(D.Pulse/.58f),Gold,Fast);
    Label(TEXT("合拍"),1427,71,19,Paper);
    Slash(1507,36,64,75,A(Black,.88f),17);
    Rect(1530,54,5,19,White);Rect(1542,54,5,19,White);
    Center(Keys(L.Pad,TEXT("ESC"),TEXT("MENU")),1536,91,16,White,Tall);
    Slash(1320,114,228,42,A(Black,.85f),10);
    Label(TEXT("连续合拍"),1340,134,17,White);
    for(int I=0;I<3;++I)
    {
        const bool Lit=I<(D.Chain%3) || (D.Pulse>.12f && D.Chain>0 && D.Chain%3==0);
        Gem(1447+I*32,135,Lit?10:7,Lit?Gold:Steel);
    }
    const float Start=578,Span=444,Progress=Sat(R.X/Sim.Map.FinishX);
    Slash(546,36,508,54,A(Dark,.87f),14);
    Rect(Start,61,Span,3,A(White,.43f));Rect(Start,60,Progress*Span,5,Jade);
    for(const auto& Stage:Sim.Map.Stages)
        Gem(Start+Span*(Stage.End/Sim.Map.FinishX),63,6,R.X>=Stage.End?Jade:White);
    Gem(Start+Progress*Span,63,10,Gold);
    Gem(Start+Progress*Span,63,5,Dark);
    Slash(673,86,254,37,A(Dark,.89f),9);
    Center(FString::Printf(TEXT("%d / 48     /     %s"),D.Index,*Time(R.Clock)),800,103,21,White,Tall);
    if(L.Demo)
    {
        Slash(590,802,420,49,A(Black,.87f),13);
        Center(Keys(L.Pad,TEXT("观摩中    /    空格返回"),TEXT("观摩中    /    A 返回")),800,826,20,White);
    }
    if(D.Pulse>.014f || D.Fault>.014f)
    {
        const bool Miss=D.Fault>.0f;
        const float Alpha=Sat((Miss?D.Fault:D.Pulse)*4.f);
        FString Tag=Miss?TEXT("失  拍"):L.Toast>0.f && D.Chain%3==0 && D.Chain>0 && L.Notice.Contains(TEXT("补"))?
            TEXT("合拍补心"):D.Launch>0.f?TEXT("比翼齐飞"):TEXT("双人合拍");
        Center(Tag,800,367+18*Alpha,34,A(Miss?Paint(0xFF795B):Gold,Alpha),Text,true);
    }
    else if(!L.Demo && L.User.Tips && R.Time>.35f && R.Time<2.11f)
    {
        const float Alpha=Sat((R.Time-.35f)*5)*Sat((2.11f-R.Time)*5);
        Slash(560,256,480,57,A(Black,Alpha*.90f),13);
        Center(TEXT("看左右提示    ·    按键亮起再按"),800,283,23,A(White,Alpha));
    }
    if(!Beat && !L.Demo)
    {
        Center(TEXT("终点在望"),800,739,42,Gold,Brush,true);
        return;
    }
    if(!L.User.Tips && !L.Demo)return;
    const float Position=L.Demo?720.f:786.f;
    const float Pulse=1.f-Sat(FMath::Fmod(R.Time,.4f)/.235f);
    Gem(800,Position,14+4*Pulse,Gold);
    Gem(800,Position,8+3*Pulse,Black);
    for(int I=0;I<2;++I)
    {
        const auto& Fox=D.Fox[I];
        const float X=I?1091.f:509.f, Y=Position;
        const float Width=338.f,L0=X-Width*.5f;
        const bool Opening=R.Time<=2.23f;
        const int Move=Beat && Eta<=1.21f?Beat->Move[I]:0;
        const bool Cleared=Move && Fox.Moved==Move && (Beat->Tick-Fox.Last)*FoldSim::Step<=FoldSim::DuoEarly && (Beat->Tick-Fox.Last)*FoldSim::Step>=FoldSim::DuoLate;
        const bool Good=Move && Eta<=FoldSim::DuoEarly && Eta>=FoldSim::DuoLate;
        const C Tint=Cleared?Jade:Move>0?Gold:Move<0?Blue:I?Blue:Warm;
        const bool Flash=Fox.Flash>0.f;
        const float Active=L.User.Motion && Good && !Cleared?2.1f+2*Sin(T*18.f):0.f;
        Slash(L0,Y-34-Active,Width,68+Active*2,Flash?A(Crimson,.89f):A(Black,.925f),14);
        Slash(L0-7,Y-34-Active,5,68+Active*2,I?Blue:Warm,14);
        Label(I?TEXT("右"):TEXT("左"),L0+24,Y,21,I?Blue:Warm);
        if(Move)
        {
            const FString Code=I?(L.Pad?(Move>0?TEXT("Y"):TEXT("A")):(Move>0?TEXT("UP"):TEXT("DOWN"))):
                (L.Pad?(Move>0?TEXT("D-UP"):TEXT("D-DOWN")):(Move>0?TEXT("W"):TEXT("S")));
            Key(Code,L0+111,Y,89,39,Good || Cleared?Tint:Steel,Good||Cleared?Black:White);
            const FString Verb=Cleared?TEXT("已按"):Beat->Turn?TEXT("齐跳"):Move>0?TEXT("跳跃"):TEXT("滑铲");
            Label(Verb,L0+173,Y-2,23,Good||Cleared?Tint:White);
            if(Cleared)Gem(L0+286,Y,8,Tint);
            else if(Good)Gem(L0+286,Y,8+Pulse*4.f,Tint);
            else End(Eta>FoldSim::DuoLate?TEXT("准备"):TEXT("收拍"),L0+309,Y,17,Ivory);
            const float W0=Width-29;
            Rect(L0+7,Y+29,W0,4,Steel);
            Rect(L0+7+W0*(1-FoldSim::DuoEarly/1.21f),Y+29,W0*((FoldSim::DuoEarly-FoldSim::DuoLate)/1.21f),4,Tint);
            Gem(L0+7+W0*Sat(1.f-Eta/1.21f),Y+31,7,White);
        }
        else
        {
            const FString Up=I?(L.Pad?TEXT("Y"):TEXT("UP")):(L.Pad?TEXT("D-UP"):TEXT("W"));
            const FString Low=I?(L.Pad?TEXT("A"):TEXT("DOWN")):(L.Pad?TEXT("D-DOWN"):TEXT("S"));
            Key(Up,L0+102,Y,76,32,Opening?Paper:Steel,Opening?Black:Paper);
            Key(Low,L0+191,Y,84,32,Opening?Paper:Steel,Opening?Black:Paper);
            Label(Opening?TEXT("跳 / 滑"):TEXT("休拍"),L0+247,Y,17,Paper);
        }
    }
}
}
