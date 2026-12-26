#include "FoldPrint.h"

namespace Print
{
void Sheet::Home()
{
    const int I=L.User.Mode;
    const auto& Rec=L.User.Best[I];
    const float T=L.Age;
    const float Edge=800-W*.5f;
    const float Top=450-H*.5f;
    const C Rice=Paint(0xFFF0CD);
    const float Breathe=Sin(T*2.3f);
    // A torn margin on a single printed sheet, with ink bleeding into the sky.
    FRandomStream Grain(207);
    const float Rim=564.f;
    auto Limit=[&](float Y){return Rim+47*Sin(Y*.0065f+.2f)+28*Cos(Y*.0123f)-Y*.039f;};
    for(int K=0;K<82;++K)
    {
        float Y0=Top-1+(H+2)*K/82.f, Y1=Top-1+(H+2)*(K+1)/82.f;
        float U=Limit(Y0),Q=Limit(Y1);
        Quad({Edge-1,Y0},{U,Y0},{Q,Y1},{Edge-1,Y1},A(Rice,.963f));
        float R=Grain.FRandRange(22,97);
        Tri({U,Y0},{U+R,Y0-20},{Q,Y1},A(Rice,.91f),A(Rice,0.f),A(Rice,.88f));
        Tri({U+R,Y0-20},{Q+R-5,Y1-20},{Q,Y1},A(Rice,0.f),A(Rice,0.f),A(Rice,.67f));
    }
    for(int K=0;K<100;++K)
    {
        float Y0=Grain.FRandRange(0,910),X0=Limit(Y0)+Grain.FRandRange(-18.f,44.f);
        Tri({X0,Y0},{X0+Grain.FRandRange(10,98),Y0-32},{X0+7,Y0+Grain.FRandRange(1,9)},A(Rice,Grain.FRandRange(.27f,.7f)));
    }
    for(int I0=0;I0<14;++I0)
    {
        Arc(92,265,202+I0*5.f,1.f,-1.85f,.99f,A(Crimson,.105f),24);
    }
    for(int I0=0;I0<16;++I0)
    {
        Arc(445,886,83+I0*9.f,1.f,-2.9f,1.59f,A(Steel,.109f),30);
    }
    // The title stamp carries the same mask as the playable courier.
    Gem(104,88,30,Crimson);
    Seal(104,89,14,White,Crimson);
    Label(TEXT("F O L D S E A"),146,86,27,Black,Tall);
    Line(291,88,421,88,1.4f,A(Black,.46f));Gem(429,88,5,Crimson);
    Arc(337,209,103,103,0,2*PI,A(Paint(0xF1A557),.36f),68);
    Center(TEXT("折"),172,219,222,Black,Brush);
    Center(TEXT("海"),351,254,219,Black,Brush);
    Rect(446,263,36,65,Crimson);
    Center(TEXT("云"),464,279,25,Paper,Brush);
    Center(TEXT("行"),464,306,24,Paper,Brush);
    for(int K=0;K<3;++K)
    {
        Bird(421+K*26,137+Sin(2.5f*K+.43f*T)*12-K*17,9-K*1.7f,Crimson);
    }
    Label(TEXT("折 一 卷 山 海    ·    逐 一 缕 长 风"),78,397,20,Steel);
    // The middle selector is also navigable with the stick.
    Line(78,445,482,445,1.2f,A(Black,.38f));
    float Nudge=L.Glow*3.f;
    for(int D:{-1,1})
    {
        float X=D<0?98.f:460.f;
        bool Selected=Link(D<0?Action::Prev:Action::Next,X-31,453,62,77);
        Arrow(X+D*(Selected?3.f:0.f),494,D,Selected?14.f:11.f,Selected?Crimson:Black);
    }
    Center(ModeName(I),278,489-Nudge,34,Black);
    for(int D=0;D<6;++D)
    {
        const float X=193.f+34.f*D;
        const bool Over=Link(Action(int32(Action::Pick0)+D),X-16,509,32,34);
        if(D==I || Over)Slash(X-13,514,26,24,D==I?Crimson:A(Steel,.35f),5);
        Center(Number(1+D),X,525,18,D==I?White:Steel,Tall);
    }
    const TCHAR* Caption[]={TEXT("十二段云路  /  失足自动回溯"),TEXT("高速十六段  /  仅一次回溯"),
        TEXT("每局新路线  /  过门补充回溯"),TEXT("每日新路线  /  仅一次回溯"),TEXT("反弹八颗火珠  /  解开龙锁"),TEXT("一人双手  /  双人同屏合奏")};
    Center(Caption[I],278,562,19,Steel);
    const bool Hit=Link(Action::Start,69,601,427,83);
    float SX=75.f-(Hit?4:0), SW=414+(Hit?8:0);
    Slash(SX+4,607,SW,80,A(Black,.19f),19);
    Slash(SX,601,SW,80,Hit?Paint(0xF14223):Crimson,19);
    Slash(SX-9,601,5,80,Crimson,19);
    Arrow(SX+45+Breathe*3.f,641,1,13,White);
    Label(TEXT("启  程"),SX+83,639,33,White);
    Key(Keys(L.Pad,TEXT("SPACE"),TEXT("A")),SX+SW-78,641,L.Pad?48:94,38,Paper,Crimson);
    if(Rec.Score)
    {
        FString Record=Rec.Time>0.f ? FString::Printf(TEXT("最佳   %d    /    最快   %s"),Rec.Score,*Time(Rec.Time))
            : FString::Printf(TEXT("最佳   %d    /    %d m"),Rec.Score,Rec.Distance);
        Center(Record,278,724,19,Black);
    }
    else if(I==3)Center(FString::Printf(TEXT("%04d . %02d . %02d"),L.DayKey/10000,L.DayKey/100%100,L.DayKey%100),278,724,24,Steel,Tall);
    else Center(Keys(L.Pad,TEXT("A    /    D     切换模式"),TEXT("方向键左右    切换模式")),278,724,18,Steel);
    if(!L.SaveNotice.IsEmpty())Label(L.SaveNotice,75,853,17,Crimson);
    auto Small=[&](float X,float Y,const TCHAR* KeyName,const TCHAR* PadKey,const TCHAR* Name,Action What)
    {
        bool Hot=Link(What,X-8,Y-25,155,50);
        C FillColor=Hot?Crimson:Black;
        Key(Keys(L.Pad,KeyName,PadKey),X+23,Y,52,31,FillColor,White);
        Label(Name,X+58,Y-1,20,FillColor);
    };
    Small(77,794,TEXT("TAB"),TEXT("X"),TEXT("玩法"),Action::How);
    Small(218,794,TEXT("V"),TEXT("Y"),TEXT("观摩"),Action::Watch);
    Small(359,794,TEXT("O"),TEXT("RB"),TEXT("设置"),Action::Settings);
    bool Leave=Link(Action::Quit,1483,38,74,65);
    Arc(1520,69,24,24,0,PI*2,Leave?Crimson:A(Black,.79f),28);
    Line(1512,61,1528,77,3,Paper);Line(1512,77,1528,61,3,Paper);
    bool Browse=Link(Action::Album,1082,41,220,59);
    Slash(1088,45,207,48,Browse?Crimson:A(Black,.86f),11);
    Key(L.Pad?TEXT("VIEW"):TEXT("J"),1131,69,L.Pad?53:40,31);
    Label(TEXT("印谱"),1170,68,20,White);
    End(FString::Printf(TEXT("%d/8"),L.User.SealCount()),1270,68,23,Gold,Tall);
    Slash(1320,45,154,48,A(Black,.86f),11);Bird(1353,70,16,Gold);
    Center(Number(L.User.Feathers),1412,68,29,White,Tall);
    int32 Skin=L.PreviewSkin>=0?L.PreviewSkin:L.User.Outfit;
    const int32 Needs[]={0,75,215,460};
    bool Hover=Link(Action::Wear,1088,763,424,78);
    Slash(1120,774,389,59,Hover?Crimson:A(Black,.88f),15);
    Key(Keys(L.Pad,TEXT("C"),TEXT("LB")),1163,803,44,32);
    Label(Wear(Skin),1203,801,24,White);
    if(!L.CanWear(Skin))
    {
        if(Skin==5)
        {
            Label(TEXT("通关逐龙"),1302,801,18,Gold);
        }
        else if(Skin==4)
        {
            Gem(1318,803,10,Gold);
            Label(FString::Printf(TEXT("%d / 6"),L.User.SealCount()),1338,801,24,Gold,Tall);
            Label(TEXT("印"),1403,801,17,Gold);
        }
        else
        {
            Bird(1316,803,13,Gold);
            Label(FString::Printf(TEXT("%d / %d"),L.User.Feathers,Needs[Skin]),1342,801,25,Gold,Tall);
        }
        End(TEXT("预览"),1471,801,16,White);
    }
    else
    {
        for(int J=0;J<6;++J)
        {
            const uint32 Dyes[]={0xFF5738,0x7CC9F0,0xFFC458,0xFF6199,0x39E7B6,0xF58B23};
            if(J==Skin) Gem(1305+30*J,803,12,White);
            Gem(1305+30*J,803,8,Paint(Dyes[J]));
            if(!L.CanWear(J))Gem(1305+30*J,803,4,Black);
        }
    }
}
void Sheet::Panel(const FString& Title,const FString& Roman,float Width,float Height)
{
    float X=800-Width/2,Y=450-Height/2;
    Fill(A(Dark,.64f));
    Quad({X+19,Y+15},{X+Width+15,Y+9},{X+Width+5,Y+Height+12},{X+1,Y+Height+16},A(Dark,.4f));
    Quad({X+9,Y},{X+Width,Y-4},{X+Width-8,Y+Height},{X,Y+Height-3},Paper);
    Rect(X+10,Y+28,7,88,Crimson);
    Label(Title,X+56,Y+69,59,Black,Brush);
    End(Roman,X+Width-64,Y+69,28,Crimson,Tall);
    Line(X+60,Y+128,X+Width-60,Y+128,1.5f,A(Black,.37f));
    Gem(X+Width-70,Y+128,6,Crimson);
}
void Sheet::Album()
{
    Panel(TEXT("海上印谱"),TEXT("EIGHT    SEALS"),1180,772);
    const TCHAR* Names[]={TEXT("归潮"),TEXT("莲生"),TEXT("鎏金"),TEXT("驭鲲"),TEXT("连云"),TEXT("破阵"),TEXT("千里"),TEXT("朝夕")};
    const TCHAR* Demand[]={TEXT("完成归潮之旅"),TEXT("单局点水生花三次"),TEXT("单局走三条金边支路"),TEXT("一次踏鲲穿齐三环"),
        TEXT("单局达成 150 连击"),TEXT("完成风暴竞速"),TEXT("无尽长卷跑满 3000 米"),TEXT("完成今日一卷")};
    const float T=L.Age;
    auto Carve=[&](FString Two,float X,float Y,bool Active,int I)
    {
        C Dye=Active?Crimson:Paint(0x948A75);
        const float D=.054f*Sin(22.f+I*53.7f);
        auto P=[&](float A0,float B){return V(X+A0-B*D,Y+B+A0*D);};
        auto StampRect=[&](float BX,float BY,float BW,float BH,C Ink)
        {
            Quad(P(BX,BY),P(BX+BW,BY),P(BX+BW,BY+BH),P(BX,BY+BH),Ink);
        };
        StampRect(-46,-52,92,104,Dye);
        StampRect(-42,-48,84,96,Paper);
        StampRect(-39,-45,78,90,Active?Dye:Paint(0xE7D9B8));
        Center(Two.Left(1),X+6.f,Y-20,41,Active?White:Steel,Brush);
        Center(Two.Right(1),X-6.f,Y+20,42,Active?White:Steel,Brush);
        // Faceted border chips make each impression different.
        FRandomStream InkLoss(11377+I*11);
        for(int J=0;J<28;++J)
        {
            float A0=(J%2?1.f:-1.f)*InkLoss.FRandRange(32.f,46.f);
            float B=InkLoss.FRandRange(-50.f,49.f);
            V Mid=P(A0,B);
            Tri(Mid,Mid+V(InkLoss.FRandRange(1.2f,4.7f),-.3f),Mid+V(1,InkLoss.FRandRange(2.f,5.f)),A(Paper,.77f));
        }
        if(Active)
        {
            Gem(X+40,Y+47,13,Paper);
            Gem(X+40,Y+47,9,Crimson);
            float Scale=5+1.8f*Sin(T*3+I);
            Gem(X+40,Y+47,Scale,Gold,.75f);
        }
    };
    Line(293,436,1307,436,1.1f,A(Black,.17f));
    for(int I=0;I<8;++I)
    {
        int J=I%4,K=I/4;
        float X=389.f+J*274.f,Y=277.f+K*231.f;
        bool Active=L.User.Impressions[I]>=FFoldUser::Goals[I];
        if(J>0)Line(X-137,Y-48,X-137,Y+117,1.f,A(Black,.16f));
        Carve(Names[I],X,Y,Active,I);
        Center(Demand[I],X,Y+84,19,Black);
        if(Active)
            Center(TEXT("已集得"),X,Y+119,17,Crimson);
        else
        {
            const int Now=L.User.Impressions[I],Goal=FFoldUser::Goals[I];
            float P=Sat(float(Now)/float(Goal));
            if(Goal==1)
                Center(TEXT("未集得"),X,Y+119,17,Steel);
            else
            {
                Rect(X-86,Y+117,83,3,A(Steel,.24f));Rect(X-86,Y+117,83.f*P,3,Crimson);
                End(FString::Printf(TEXT("%d / %d"),Now,Goal),X+86,Y+117,19,Steel,Tall);
            }
        }
    }
    Line(270,667,1326,667,1.3f,A(Black,.29f));
    int N=L.User.SealCount();
    Slash(277,717,121,55,Crimson,12);
    Center(FString::Printf(TEXT("%d  /  8"),N),337,743,30,White,Fast);
    Label(N>=6?TEXT("限定装束「青鸾」已解锁"):TEXT("集齐六枚海印，解锁限定装束「青鸾」"),426,729,22,Black);
    Label(N==8?TEXT("八印齐备，万里同风。"):TEXT("完成条件后，在结算或返回主菜单时盖印。"),426,767,17,Steel);
    Button(Action::Back,1042,712,276,TEXT("返回"),L.Pad?TEXT("B"):TEXT("ESC"),true);
}
void Sheet::Guide()
{
    Panel(TEXT("御风手记"),TEXT("FIELD   NOTES"),970,758);
    const bool G=L.Pad;
    if(L.User.Mode==5)
    {
        const TCHAR* Keys1[]={TEXT("W"),TEXT("S"),TEXT("UP"),TEXT("DOWN")};
        const TCHAR* Keys2[]={TEXT("D-UP"),TEXT("D-DOWN"),TEXT("Y"),TEXT("A")};
        const TCHAR* Acts[]={TEXT("左跳"),TEXT("左滑"),TEXT("右跳"),TEXT("右滑")};
        const TCHAR* Notes[]={TEXT("左边纸狐跳过红栏。"),TEXT("左边纸狐滑过蓝门。"),
            TEXT("右边纸狐跳过红栏。"),TEXT("右边纸狐滑过蓝门。")};
        for(int I=0;I<4;++I)
        {
            const float Y=243.f+63.f*I;
            Key(G?Keys2[I]:Keys1[I],438,Y,112,38,I<2?Crimson:Steel,White);
            Label(Acts[I],536,Y,23,Black);Label(Notes[I],668,Y,21,Steel);
        }
        Line(382,478,1211,478,1,A(Black,.27f));
        Label(TEXT("一人双手或两人同屏。哪侧按键亮起，就控制哪只纸狐。"),382,522,21,Black);
        Label(TEXT("双人同时做对动作即为合拍，连续三次合拍可补一颗心。"),382,573,21,Steel);
        Label(TEXT("断桥前一起跳，展开纸鹤双翼。每拍失误最多扣一颗心。"),382,624,21,Steel);
        Label(TEXT("听清鼓点，空拍休息。"),382,750,19,Steel);
        const bool Front=L.Parent==UI::Home;
        Button(Front?Action::Start:Action::Back,913,713,303,Front?TEXT("启程"):TEXT("返回"),
              Front?(G?TEXT("A"):TEXT("SPACE")):(G?TEXT("B"):TEXT("ESC")),true);
        if(Front)
        {
            const bool Cancel=Link(Action::Back,695,713,188,64);
            Key(G?TEXT("B"):TEXT("ESC"),763,746,61,35,Cancel?Crimson:Steel,Paper);
            Label(TEXT("返回"),811,746,19,Cancel?Crimson:Steel);
        }
        return;
    }
    const TCHAR* Commands[]={TEXT("A    D"),TEXT("SPACE"),TEXT("S"),TEXT("SHIFT"),TEXT("Q    E"),TEXT("W"),TEXT("F")};
    const TCHAR* PadKeys[]={TEXT("L / D-PAD"),TEXT("A"),TEXT("B"),TEXT("X"),TEXT("LB   RB"),TEXT("D-UP"),TEXT("Y")};
    const TCHAR* Names[]={TEXT("换道"),TEXT("跃起"),TEXT("滑铲"),TEXT("冲刺"),TEXT("折海"),TEXT("顺风"),L.User.Mode==4?TEXT("镜返"):TEXT("踏鲲")};
    const TCHAR* Hints[]={TEXT("避开黑色封印，沿金鸟的轨迹走。"),TEXT("跨过红栏和断桥。按住可展翼滑翔。"),
        TEXT("滑过蓝门。跃入金环后俯冲，点水生花。"),TEXT("击碎青色晶墙，短暂加速并吸引金鸟。"),
        TEXT("断桥前翻向左桥或右桥。金边支路双倍得分。"),TEXT("自动选择主路方向，翻到下一面。"),
        L.User.Mode==4?TEXT("亮起时反弹火珠。八珠解锁后可踏鲲。"):TEXT("满能量后乘鲲飞行。左右穿环可回充。")};
    for(int J=0;J<7;++J)
    {
        float Y=241+67.f*J;
        Key(G?PadKeys[J]:Commands[J],444,Y,126,40,J==4?Crimson:Black,White);
        Label(Names[J],534,Y,24,J==4?Crimson:Black);
        Label(Hints[J],651,Y,20,Steel);
        if(J<6)Line(382,Y+34,1211,Y+34,1,A(Black,.13f));
    }
    Label(L.User.Mode==4?TEXT("三次完美反弹，补一次回溯。"):TEXT("按键亮起再按，踩准可加分。"),382,750,19,Steel);
    bool Front=L.Parent==UI::Home;
    Button(Front?Action::Start:Action::Back,913,713,303,Front?TEXT("启程"):TEXT("返回"),
        Front?(G?TEXT("A"):TEXT("SPACE")):(G?TEXT("B"):TEXT("ESC")),true);
    if(!Front)return;
    const bool Cancel=Link(Action::Back,695,713,188,64);
    Key(G?TEXT("B"):TEXT("ESC"),763,746,61,35,Cancel?Crimson:Steel,Paper);
    Label(TEXT("返回"),811,746,19,Cancel?Crimson:Steel);
}
void Sheet::Options()
{
    Panel(TEXT("设置"),TEXT("OPTIONS"),820,758);
    const TCHAR* Names[]={TEXT("音乐音量"),TEXT("动作音量"),TEXT("操作提示"),TEXT("归潮之旅慢速引导"),TEXT("镜头晃动与倾斜"),TEXT("最快通关影子"),TEXT("场景细节")};
    const Action Cmd[]={Action::Audio,Action::Fx,Action::Tips,Action::Help,Action::Motion,Action::Ghost,Action::Quality};
    const int Val[]={L.User.Volume,L.User.Sounds,L.User.Tips,L.User.Gentle,L.User.Motion,L.User.Ghost,L.User.Quality};
    for(int J=0;J<7;++J)
    {
        float Y=239+66.f*J;
        bool Hover=Link(Cmd[J],443,Y-29,710,58);
        bool Focus=Hover || L.Chooser==J;
        if(Focus) Slash(441,Y-27,719,55,Hover?A(Crimson,.20f):A(Black,.08f),13);
        if(L.Chooser==J)Gem(468,Y,7,Crimson);
        Label(Names[J],490,Y,22,Focus?Crimson:Black);
        if(J<2)
        {
            for(int I=0;I<10;++I)Slash(850+21*I,Y-9,18,19,I<Val[J]?Crimson:A(Black,.17f),5);
            End(Number(Val[J]*10),1126,Y,24,Black,Tall);
        }
        else
        {
            FString Word=J==6?(Val[J]?TEXT("细致"):TEXT("流畅")):(Val[J]?TEXT("开"):TEXT("关"));
            End(Word,1125,Y,21,Val[J]?Crimson:Steel);
        }
    }
    Label(Keys(L.Pad,TEXT("方向键调整    /    F11 全屏"),TEXT("方向键选择与调整")),456,747,19,Steel);
    Button(Action::Back,901,714,239,TEXT("返回"),L.Pad?TEXT("B"):TEXT("ESC"),true);
}
void Sheet::Pause()
{
    Panel(TEXT("歇风"),TEXT("PAUSED"),610,672);
    const TCHAR* Labels[]={TEXT("继续跑酷"),TEXT("重新出发"),TEXT("玩法手记"),TEXT("设置"),TEXT("返回主菜单")};
    const TCHAR* Codes[]={TEXT("ESC"),TEXT("R"),TEXT("TAB"),TEXT("O"),TEXT("M")};
    const TCHAR* Pads[]={TEXT("A"),TEXT("Y"),TEXT("X"),TEXT("RB"),TEXT("B")};
    const Action Items[]={Action::Resume,Action::Retry,Action::How,Action::Settings,Action::Home};
    for(int I=0;I<5;++I)Button(Items[I],566,278+88*I,468,Labels[I],L.Pad?Pads[I]:Codes[I],I==0);
}
void Sheet::Exit()
{
    Panel(TEXT("暂别云海？"),TEXT("EXIT"),680,350);
    Center(TEXT("本地纪录和已解锁的装束会保留。"),800,453,22,Steel);
    Button(Action::Back,519,511,262,TEXT("留下"),L.Pad?TEXT("B"):TEXT("ESC"));
    Button(Action::Confirm,812,511,271,TEXT("退出游戏"),L.Pad?TEXT("A"):TEXT("ENTER"),true);
}
void Sheet::Results()
{
    const auto& R=L.Sim.R;
    if(L.Won() && L.Result<FFoldPlay::EncoreLength)
    {
        if(!L.Cinematic)
        {
            const float U=Sat((L.Result-.69f)/.31f)*Sat((FFoldPlay::EncoreLength-L.Result)/.17f);
            if(U>0.f)
            {
                Line(510,130,623,130,2,A(Gold,U));
                Line(977,130,1090,130,2,A(Gold,U));
                Gem(623,130,7,A(Gold,U));Gem(977,130,7,A(Gold,U));
                Center(L.User.Mode==5?TEXT("比 翼 同 归"):L.User.Mode==4?TEXT("龙 归 沧 海"):TEXT("潮 归 云 海"),800,127,59,A(Paper,U),Brush,true);
            }
        }
        return;
    }
    Panel(L.Demo?TEXT("观摩结束"):R.Won?(L.User.Mode==5?TEXT("比翼同归"):L.User.Mode==4?TEXT("龙归沧海"):TEXT("潮归云海")):TEXT("风止此间"),R.Won?TEXT("FINISH"):TEXT("RUN   OVER"),834,757);
    FString Rank=R.Hits==0 && R.Won?(R.Perfects>18?TEXT("S+"):TEXT("S")):R.Hits<=2 && R.Won?TEXT("A"):R.Won?TEXT("B"):TEXT("C");
    if(L.User.Mode==2)
        Rank=R.X>=500000.f?TEXT("S+"):R.X>=300000.f?TEXT("S"):R.X>=150000.f?TEXT("A"):R.X>=55000.f?TEXT("B"):TEXT("C");
    if(L.User.Mode==4 && R.Won)
        Rank=(R.Hits==0 && R.Touched==8)?(R.Precise>=6?TEXT("S+"):TEXT("S")):R.Hits<2?TEXT("A"):TEXT("B");
    if(L.User.Mode==5 && R.Won)
        Rank=R.Hits==0 && L.Sim.Pair.Sync>=30?TEXT("S+"):R.Hits==0?TEXT("S"):R.Hits<4?TEXT("A"):TEXT("B");
    Center(Rank,550,307,124,Crimson,Fast);
    Label(ModeName(L.User.Mode),704,255,22,Steel);
    if(L.NewBest)End(TEXT("新纪录"),1143,255,23,Crimson);
    float T=1.f-FMath::Pow(1.f-Sat((L.Result-(L.Won()?FFoldPlay::EncoreLength:0.f))/.63f),3.f);
    Label(FString::Printf(TEXT("%06d"),FMath::RoundToInt(R.Total()*T)),696,325,93,Black,Fast);
    Line(452,394,1148,394,1.3f,A(Black,.35f));
    FString Vals[]={Number(int32(R.X*.01f))+TEXT(" m"),Time(R.Clock),Number(R.MaxCombo),Number(R.Perfects),Number(R.Folds),Number(R.Birds)};
    const TCHAR* Tags[]={TEXT("行程"),TEXT("用时"),TEXT("最长连击"),TEXT("完美动作"),TEXT("翻面"),TEXT("收集金鸟")};
    if(L.User.Mode==5)
    {
        Tags[2]=TEXT("左侧成功");Vals[2]=Number(L.Sim.Pair.Fox[0].Clears);
        Tags[3]=TEXT("右侧成功");Vals[3]=Number(L.Sim.Pair.Fox[1].Clears);
        Tags[4]=TEXT("合拍次数");Vals[4]=Number(L.Sim.Pair.Sync);
        Tags[5]=TEXT("连续合拍");Vals[5]=Number(L.Sim.Pair.High);
    }
    for(int I=0;I<6;++I)
    {
        float X=455+(I%2)*372.f,Y=442+(I/2)*63.f;
        Label(Tags[I],X,Y,21,Steel);End(Vals[I],X+309,Y,33,Black,Tall);
    }
    FString Summary=R.Hits?FString::Printf(TEXT("失误 %d 次    /    踏鲲 %d 次"),R.Hits,R.Flights):TEXT("一气呵成    ·    全程零失误");
    if(!R.Won && L.User.Tips)
        Summary=FString::Printf(TEXT("失误 %d 次    /    %s"),R.Hits,*L.Lesson());
    if(L.User.Mode==4)
    {
        if(R.Won)Summary=FString::Printf(TEXT("解印八重    /    完美反弹 %d 次"),R.Precise);
        else if(L.Sim.Error==FoldSim::Cue::Pearl)
            Summary=FString::Printf(TEXT("已反弹 %d 颗，还差 %d 颗解开龙锁"),R.Returned,8-R.Returned);
    }
    if(L.User.Mode==5)
        Summary=R.Won?FString::Printf(TEXT("双翼同归   /   补心 %d 次"),L.Sim.Pair.Repairs):
            Keys(L.Pad,TEXT("左侧 W 和 S    /    右侧上下键"),TEXT("左侧方向键    /    右侧 Y 和 A"));
    if(!L.OutfitNotice.IsEmpty() && !L.Demo)Summary+=TEXT("    /    ")+L.OutfitNotice;
    Center(Summary,800,647,21,Crimson);
    Button(Action::Home,450,708,305,TEXT("主菜单"),L.Pad?TEXT("B"):TEXT("M"));
    Button(Action::Retry,777,708,370,L.Demo?TEXT("再次观摩"):TEXT("再跑一次"),L.Pad?TEXT("A"):TEXT("SPACE"),true);
}
}