#include "FoldGame.h"
#include "FoldPlay.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "FoldPrint.h"

namespace Print
{
void Sheet::Hints()
{
    using Q=FoldSim::Cue;
    const auto& R=L.Sim.R;
    const auto& Map=L.Sim.Map;
    const bool Pad=L.Pad;
    if(L.Sim.Rewind>0.f)
    {
        float P=L.Sim.Rewind/.82f;
        Gradient(800-W*.5f,450-H*.5f,W*.24f,H,A(Crimson,.56f*P),A(Crimson,0));
        Gradient(800+W*.26f,450-H*.5f,W*.24f,H,A(Crimson,0),A(Crimson,.56f*P));
        Slash(632,295,336,90,A(Black,.91f),24);
        Arrow(699,338,-1,14,Gold);Arrow(678,338,-1,14,Gold);
        Center(TEXT("回 溯"),826,335,52,White,Brush);
        Rect(665,377,265*(1-P),4,Jade);
        return;
    }
    if(!L.User.Tips || R.Flight>0 || R.Fold>0 || L.Demo || L.Cinematic)return;
    const auto* M=Map.Next(R.X,R.Side);
    if(!M) return;
    float Eta=L.Sim.Approach(M->X);
    const bool Turn=M->Kind==Q::Turn;
    const float View=Turn?2.39f:1.58f;
    if(Eta>View || Eta<-.12f || L.Sim.Protected(*M,Eta))return;
    FString Name,Code,Alternative;
    C Tint=Gold;
    float Early=.55f,Late=.28f;
    bool Done=false,Good=false;
    switch(M->Kind)
    {
        case Q::Jump:case Q::Gap:
            Code=Keys(Pad,TEXT("SPACE"),TEXT("A"));
            Name=M->Kind==Q::Jump?TEXT("跃过红栏"):TEXT("跃过断桥");
            Done=!R.Ground && R.Z>67; Tint=Paint(0xFFA453);Early=.67f;Late=.22f;break;
        case Q::Duck:
            Code=Keys(Pad,TEXT("S"),TEXT("B"));Name=TEXT("滑过蓝门");Done=R.Slide>0;Early=.62f;Late=.054f;Tint=Paint(0x73DFFF);break;
        case Q::Dash:
            Code=Keys(Pad,TEXT("SHIFT"),TEXT("X"));Name=TEXT("冲破晶墙");Done=R.Dash>0;Early=.365f;Late=.045f;Tint=Jade;break;
        case Q::Dodge:
        {
            int D=M->Lane-R.Lane;
            if(!D){Done=true;Name=TEXT("保持路线");Code=TEXT("OK");Tint=Jade;}
            else
            {
                Code=Pad?(D<0?TEXT("LEFT"):TEXT("RIGHT")):(D<0?TEXT("A"):TEXT("D"));
                Name=D<0?TEXT("向左换道"):TEXT("向右换道");Early=1.31f;Late=FMath::Abs(D)>1?.425f:.225f;
                if(FMath::Abs(D)>1)Name+=TEXT(" x2");
            }
            break;
        }
        case Q::Pearl:
        {
            Code=Keys(Pad,TEXT("F"),TEXT("Y"));
            Done=R.Mirror>0.f;
            Name=Done?TEXT("镜阵已开"):TEXT("反弹火珠");
            Tint=Eta<=.217f?Jade:Gold;
            Early=R.MirrorCool>0.f?0.f:FoldSim::MirrorWindow;Late=.025f;
            if(!Done && R.MirrorCool>0.f)Name=TEXT("镜阵恢复");
            break;
        }
        case Q::Turn:
        {
            int D=M->Dir;
            Code=Pad?(D<0?TEXT("LB"):TEXT("RB")):(D<0?TEXT("Q"):TEXT("E"));
            Name=D<0?TEXT("向左翻面"):TEXT("向右翻面");
            if(M->Choice)
                Alternative=(Pad?(D<0?TEXT("RB"):TEXT("LB")):(D<0?TEXT("E"):TEXT("Q")))+FString(TEXT("   金边支路  x2"));
            else Alternative=Keys(Pad,TEXT("W   自动选向"),TEXT("D-UP   自动选向"));
            Early=L.Sim.CanFold(D)?View:0; Late=.04f;
            const uint32 Dye[]={0x72F3CB,0xFFBB55,0x83CBFF,0xFF84A7};
            Tint=Paint(Dye[FoldSim::Mod4(R.Side+D)]);
            if(Early>0.f)
            {
                for(int S0:{-1,1})
                {
                    if(S0!=D && !M->Choice)continue;
                    float X=800+S0*(425.f+8*Sin(L.Age*6));
                    for(int J=0;J<3;++J)
                        Arrow(X+S0*J*28,434,S0,32,A(S0==D?Tint:Gold,.92f-J*.21f));
                }
            }
            break;
        }
        case Q::Finish:
            if(Eta<2.f){ Center(TEXT("终点在望"),800,746,38,Gold,Brush,true); }
            return;
        default:return;
    }
    Good=Eta<=Early && Eta>=Late;
    const float Y=Turn?754.f:780.f;
    float Width=Turn?362.f:339.f;
    float Left=800-Width*.5f;
    if(Done && Eta<.49f && !Turn && M->Kind!=Q::Pearl)return;
    C Base=Done?Paint(0x164943):A(Black,.925f);
    Slash(Left,Y-34,Width,69,Base,15);
    Slash(Left-6,Y-34,4,69,Tint,15);
    Key(Code,Left+64,Y,89,39,Good||Done?Tint:Steel,Good||Done?Black:Ivory);
    Label(Name,Left+122,Y-2,22,Good?Tint:White);
    if(Good)Gem(Left+Width-38,Y,8+Sin(11*L.Age)*1.6f,Tint);
    else if(!Done && Eta>Late)End(TEXT("准备"),Left+Width-25,Y,17,Ivory);
    else End(Number(FMath::Max(0,int((M->X-R.X)/100.f)))+TEXT("m"),Left+Width-25,Y,22,Ivory,Tall);
    float W0=Width-28;
    Rect(Left+6,Y+31,W0,4,A(Steel,.86f));
    if(Early>Late)Rect(Left+6+W0*(1-Early/View),Y+31,W0*((Early-Late)/View),4,Tint);
    float U=Sat(1.f-Eta/View);
    Gem(Left+6+W0*U,Y+33,7,White,.79f);
    if(Turn)
    {
        Slash(674,Y+48,252,43,A(Black,.88f),9);
        Center(Alternative,800,Y+68,18,M->Choice?Gold:White);
    }
}
void Sheet::Run()
{
    if(L.Hidden)return;
    if(L.User.Mode==5){Duet();return;}
    const auto& R=L.Sim.R;
    const auto& Map=L.Sim.Map;
    const bool Trial=L.User.Mode==2;
    const float T=L.Age;
    const C Route=Paint(L.CurrentColor());
    if(L.Flash>0 && L.User.Motion)Fill(A(White,L.Flash*.54f));
    if(!L.Cinematic)
    {
        const float F=800-W*.5f,B=450-H*.5f;
        Gradient(F,B,W,143-B,A(Dark,.32f),A(Dark,0),true);
        Gradient(F,746,W,450+H*.5f-746,A(Dark,0),A(Dark,.56f),true);
        Slash(36,36,264,75,A(Dark,.91f),19);
        Slash(30,36,5,75,Route,19);
        Label(FString::Printf(TEXT("%06d"),R.Total()),69,68,52,White,Fast);
        float Gx=262.f;float Gy=71.f;
        Gem(Gx,Gy,26,Route);
        Center(TEXT("x")+Number(R.Multiplier()),Gx,Gy-1,23,Dark,Fast);
        Slash(34,114,162,36,A(Black,.82f),10);
        Bird(62,131,13+L.Ping*1.6f,Gold);
        Label(Number(R.Birds),86,130,24,White,Tall);
        Arc(141,131,9,2.8f,0,2*PI,Gold,20);
        Label(Number(R.Halos),159,130,24,White,Tall);
        const float Start=573,Width=454, Y=61;
        Slash(Start-26,35,Width+52,52,A(Dark,.76f),12);
        float D=Trial?FMath::Fmod(R.X/100000.f,1.f):R.X/Map.FinishX;
        Rect(Start,Y-1.3f,Width,2.6f,A(White,.38f));
        Rect(Start,Y-2,Width*D,4,Route);
        if(!Trial)
        {
            for(const auto& M:Map.Stages)
                Gem(Start+Width*(M.End/Map.FinishX),Y,4.f,M.End<R.X?Route:White);
        }
        else for(int J=0;J<=10;++J) Gem(Start+Width*J*.1f,Y,4.f,White);
        if(!L.Demo && L.Ghost.Num()>2 && !Trial)
        {
            const bool Ahead=R.Clock*15.f<L.Ghost.Num()-1;
            const float Delta=Ahead?L.BestDelta:Map.FinishX-R.X;
            const float Offset=Sat((R.X+Delta)/Map.FinishX);
            const float Mark=Start+Width*Offset;
            Tri({Mark-5,Y-15},{Mark+5,Y-15},{Mark,Y-7},Gold);
            Slash(915,83,155,33,A(Black,.82f),7);
            FString Distance=Ahead?FString::Printf(TEXT("影子   %+.1f m"),(-Delta)*.01f):FString(TEXT("影子已到达"));
            Center(Distance,992,98,16,Delta>100.f?Gold:Jade);
        }
        Gem(Start+D*Width,Y,10.5f,Route);
        Gem(Start+D*Width,Y,5.5f,Dark);
        Slash(692,83,216,33,A(Black,.82f),8);
        Center(Number(int(R.X*.01f))+TEXT(" m     /     ")+Time(R.Clock),800,98,21,White,Tall);
        const float ComboSize=FMath::Min(64.f,49.f+L.Ping*7.f);
        Slash(1305,36,196,75,A(Dark,.9f),19);
        End(Number(R.Combo),1422,68,ComboSize,Gold,Fast);
        Label(TEXT("连击"),1439,72,17,Paper);
        Slash(1507,36,64,75,A(Black,.88f),17);
        Rect(1530,54,5,19,White); Rect(1542,54,5,19,White);
        Center(Keys(L.Pad,TEXT("ESC"),TEXT("MENU")),1536,91,16,White,Tall);
        if(L.User.Mode==0)
        {
            Slash(1367,114,186,36,A(Black,.81f),9);
            Center(R.Rare?TEXT("金边支路   x2"):TEXT("回溯不限次数"),1459,131,16,R.Rare?Gold:White);
        }
        else
        {
            Slash(1367,114,186,36,A(Black,.81f),9);
            Label(TEXT("回溯"),1389,131,16,White);
            for(int J=0;J<3;++J)Gem(1458+J*31,132,9,J<R.Hearts?Route:Steel,.69f);
        }
        float Power=R.Flight>0.f?R.Flight/FoldSim::ChargeDuration:R.Energy*.01f;
        const bool Bound=L.Sim.Duel() || (L.Sim.Map.Type==FoldSim::Mode::Dragon && R.Riposte>0.f);
        if(Bound)Power=R.Returned/float(FoldSim::DragonSeals);
        bool Full=R.Energy>=99.99f;
        float A0=Full?2.9f*Sin(T*8):0.f;
        Arc(99,788,59,59,0,2*PI,A(Dark,.87f),45);
        Arc(99,788,53,4,0,PI*2,A(Paper,.28f));
        Arc(99,788,53+A0,6,-.5f*PI,Power*2.f*PI,Gold);
        Seal(99,788,29,Full?Gold:White,Dark);
        Slash(149,751,191,43,A(Black,.91f),11);
        if(Bound)
        {
            const bool Live=L.Sim.PearlETA()<=FoldSim::MirrorWindow && R.MirrorCool<=0.f;
            Label(TEXT("镜返"),169,771,19,Live?Gold:Paper);
            End(Number(R.Returned)+TEXT(" / 8"),311,771,25,Gold,Tall);
            for(int J=0;J<8;++J)
                Gem(99+53*Sin(J*PI*.25f),788-53*Sin(J*PI*.25f+PI*.5f),J<R.Returned?7:5,J<R.Returned?Gold:Steel);
        }
        else if(Full || R.Flight>0)
        {
            if(Full && !R.Summon)Key(L.Pad?TEXT("Y"):TEXT("F"),185,772,41,29,Gold,Black);
            Label(R.Summon?TEXT("即将起飞"):Full?TEXT("踏鲲就绪"):TEXT("踏鲲飞行"),Full && !R.Summon?215:179,770,20,Gold);
        }
        else
        {
            Label(TEXT("踏鲲"),176,771,19,Paper);
            End(Number(int(R.Energy))+TEXT("%"),311,771,26,Gold,Tall);
        }
        float Ready=1.f-Sat(R.Cool/.84f);
        Slash(145,799,177,35,A(Black,.83f),10);
        Label(Keys(L.Pad,TEXT("SHIFT"),TEXT("X")),165,815,19,Ready>=1?Route:Paper,Tall);
        Rect(221,814,78,5,Steel);Rect(221,814,78*Ready,5,Route);
        End(Number(int(R.Speed*.036f+.5f)),1472,787,69,White,Fast,true);
        Label(TEXT("KM/H"),1484,806,23,Paper,Tall,0,true);
        for(int J=0;J<20;++J)Slash(1323+J*10,834,9,8,J<int(R.Speed/210)?Route:A(Paper,.36f),3);
        if(R.Guard>0.f && !L.Demo && R.Flight<=0 && L.Sim.Rewind<=0.f)
        {
            Slash(707,134,186,37,A(Black,.81f),9);
            Center(FString::Printf(TEXT("护风    %.1f s"),R.Guard),800,151,18,Gold);
        }
        if(L.Demo)
        {
            const float Y0=R.Flight>0.f?815.f:784.f;
            Slash(607,Y0,386,53,A(Black,.85f),13);
            Center(Keys(L.Pad,TEXT("观摩中    /    空格返回"),TEXT("观摩中    /    A 返回")),800,Y0+25,21,White);
        }
        if(L.Tip>0 && R.Rare && (R.Guard<=0.f || L.Demo))
        {
            Slash(670,132,260,43,A(Black,.79f),11);
            Center(TEXT("金边支路    x2"),800,152,21,Gold);
        }
        if(L.Toast>0)
        {
            float Alpha=Sat(L.Toast*5.f);
            float Y0=341+25*L.Perfect;
            if(L.Perfect>.08f)
                Label(TEXT("PERFECT"),1017,Y0-42,43,A(Gold,Alpha),Fast,0,true);
            Label(L.Notice,1017,Y0,26,A(C::FromSRGBColor(L.Tag),Alpha),Text,0,true);
        }
        if(R.Flight>0)
        {
            Slash(618,746,364,61,A(Dark,.90f));
            Label(FString::Printf(TEXT("踏鲲   %.1f s"),R.Flight),656,774,23,Gold);
            for(int32 I=0;I<3;++I)
            {
                float X=843+I*39.f;
                Arc(X,776,12,3.5f,0,2*PI,I<R.SkyWins?Gold:Jade,18);
                if(I<R.SkyWins)Gem(X,776,6,Gold);
            }
            if(!L.Demo && L.User.Tips && R.GateIndex<3)
            {
                Slash(653,811,294,43,A(Dark,.88f),11);
                Center(Keys(L.Pad,TEXT("A / D    驾鲲穿环"),TEXT("左右方向键    驾鲲穿环")),800,833,18,White);
            }
        }
        if(L.Sim.Map.Type==FoldSim::Mode::Dragon)
        {
            if(Bound)
            {
                Slash(31,154,208,36,A(Black,.88f),9);
                const int Needed=FoldSim::DragonSeals-R.Returned;
                const int Left=FoldSim::DragonShots-R.Touched;
                Center(FString::Printf(TEXT("待解 %d    /    余 %d 珠"),Needed,Left),134,171,17,Left<=Needed?Paint(0xFF8D65):Gold);
            }
            else if(R.Released<2.24f)
            {
                Slash(668,179,264,45,A(Black,.86f),10);
                Center(TEXT("八重龙锁已解"),800,201,22,Gold);
            }
            if(!L.Demo && L.User.Tips && R.X<4910.f && L.Intro<.34f)
            {
                const float K=Sat((4910.f-R.X)/730.f)*Sat((.34f-L.Intro)*4.f);
                Slash(569,736,462,63,A(Black,K*.91f),15);
                Center(Keys(L.Pad,TEXT("按 F 反弹八颗火珠，解开龙锁"),TEXT("按 Y 反弹八颗火珠，解开龙锁")),800,766,23,A(Gold,K));
            }
        }
        Hints();
        if(!L.Demo && L.User.Tips && R.Petal>.001f && L.Sim.Rewind<=0)
        {
            const float K=R.Petal/.72f;
            Slash(49,653,309,61,A(Black,.9f),12);
            Key(L.Pad?TEXT("B"):TEXT("S"),96,683,53,36,Gold,Black);
            Label(TEXT("点水生花"),139,681,23,Gold);
            Bird(307,683,18,Gold);
            Rect(44,711,308*K,4,Gold);
        }
        if(!L.Demo && L.User.Tips && L.User.Mode!=4 && R.X<4840.f && L.User.Trips<2 && L.Intro<.34f)
        {
            const float K=Sat((4840.f-R.X)/920.f)*Sat((.34f-L.Intro)*4.f);
            Slash(615,745,370,61,A(Black,K*.88f),15);
            Center(TEXT("自动奔跑    ·    按键亮起再按"),800,774,21,A(White,K));
        }
    }
}
}

void AFoldHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !PlayerOwner) return;
    AFoldPlayer* Runner=Cast<AFoldPlayer>(PlayerOwner->GetPawn());
    if(!Runner || !Runner->Play) return;
    auto& S=*Runner->Play;
    if(!Lettering) Lettering=MakeShared<Print::FFontBook>();
    Print::Sheet F(Canvas,S,*Lettering);
    switch(S.Page)
    {
        case EFoldScreen::Home:F.Home();break;
        case EFoldScreen::Album:F.Album();break;
        case EFoldScreen::Run:F.Run();break;
        case EFoldScreen::Settings:F.Options();break;
        case EFoldScreen::How:F.Guide();break;
        case EFoldScreen::Leave:F.Exit();break;
        case EFoldScreen::Results:F.Results();break;
        case EFoldScreen::Pause:F.Pause();break;
    }
}
