#include "FoldPlay.h"
#include "FoldGame.h"
#include "FoldHero.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "HAL/FileManager.h"
#include "GameFramework/GameUserSettings.h"
#include "Framework/Application/SlateApplication.h"

namespace FoldSession
{
constexpr int32 Prices[]={0,75,215,460};
FString EchoName(int32 Mode)
{
    return FString::Printf(TEXT("echo_%d.bin"),Mode);
}
static FString CueText(FoldSim::Cue Why)
{
    using Q=FoldSim::Cue;
    switch(Why)
    {
        case Q::Jump: return TEXT("越障");
        case Q::Duck: return TEXT("低掠");
        case Q::Dash: return TEXT("破镜");
        case Q::Dodge: return TEXT("错身");
        case Q::Gap: return TEXT("凌空");
        case Q::Turn: return TEXT("折海");
        case Q::Flower: return TEXT("点水生花");
        default: return TEXT("破风");
    }
}
}
FString FFoldPlay::Path(const FString& File) const
{
    return FPaths::ProjectDir()/(Proof?TEXT("Dev/Shots/TestOnly"):TEXT("Saved/Foldsea"))/File;
}
namespace FoldSession
{
// Records are inserted just before Trips. The first two versions still
// use the same settings and seal table, and keep the same echo format.
static_assert(sizeof(FFoldUser)==180 && sizeof(FFoldBest)==16);
bool DecodeLedger(const TArray<uint8>& Data,FFoldUser& Out,bool& Old)
{
    FFoldUser Temp;
    constexpr int32 V7=148,V8=164,Trail=36;
    static_assert(STRUCT_OFFSET(FFoldUser,Trips)==sizeof(FFoldUser)-Trail);
    Old=false;
    if(Data.Num()==V7 || Data.Num()==V8)
    {
        const int32 Prefix=Data.Num()-Trail;
        FMemory::Memcpy(&Temp,Data.GetData(),Prefix);
        if(Data.Num()==V7 && (Temp.Format!=7 || Temp.Mode>3 || Temp.Outfit>4))return false;
        if(Data.Num()==V8 && (Temp.Format!=8 || Temp.Mode>4))return false;
        FMemory::Memcpy(&Temp.Trips,Data.GetData()+Prefix,Trail);
        Temp.Format=9;
        Old=true;
    }
    else if(Data.Num()==sizeof(Temp))
    {
        FMemory::Memcpy(&Temp,Data.GetData(),sizeof(Temp));
        if(Temp.Format!=9)return false;
    }
    else return false;
    if(Temp.Mode<0 || Temp.Mode>5 || Temp.Outfit<0 || Temp.Outfit>5 ||
        Temp.Feathers<0 || Temp.Feathers>=500000000 || Temp.Volume<0 || Temp.Volume>10 ||
        Temp.Sounds<0 || Temp.Sounds>10 || Temp.Trips<0 || Temp.Trips>100000000)return false;
    for(int32 V:{Temp.Tips,Temp.Motion,Temp.Ghost,Temp.Gentle,Temp.Quality})if(V<0 || V>1)return false;
    for(const auto& B:Temp.Best)
        if(B.Win<0 || B.Win>100000000 || B.Score<0 || B.Distance<0 || !(B.Time>=0.f && B.Time<86400.f))return false;
    for(int32 I=0;I<8;++I)if(Temp.Impressions[I]<0 || Temp.Impressions[I]>FFoldUser::Goals[I])return false;
    Out=Temp;return true;
}
}
void FFoldPlay::Load()
{
    if(!SafeIO)return;
    LastValid.Reset();ReadOnlySave=false;SaveNotice.Reset();
    auto& Files=IFileManager::Get();
    const FString Main=Path(TEXT("tidebook.sav"));
    const FString Backup=Path(TEXT("tidebook.bak"));
    bool HadFile=false;
    for(int32 Copy=0;Copy<2;++Copy)
    {
        const FString& File=Copy?Backup:Main;
        const int64 Size=Files.FileSize(*File);
        if(Size<0)continue;
        HadFile=true;
        TArray<uint8> Bytes;
        if(Size<=0 || Size>4096 || !FFileHelper::LoadFileToArray(Bytes,*File))continue;
        int32 Version=0;
        if(Bytes.Num()>=4)FMemory::Memcpy(&Version,Bytes.GetData(),4);
        // A newer build may be managing a profile on this machine. Leave it alone.
        if(!Copy && Version>9 && Version<=1000 && Bytes.Num()>=int32(sizeof(FFoldUser)))break;
        bool Old=false;
        if(!FoldSession::DecodeLedger(Bytes,User,Old))continue;
        LastValid=Bytes;
        if(!CanWear(User.Outfit))User.Outfit=MaxLook();
        if(Copy)
        {
            SaveNotice=TEXT("已从备份恢复进度");
            if(Files.FileExists(*Main))
            {
                const FString Rescue=Path(FString::Printf(TEXT("recovered_%lld.sav"),static_cast<long long>(FDateTime::UtcNow().GetTicks())));
                if(Files.Copy(*Rescue,*Main,false)!=COPY_OK)ReadOnlySave=true;
            }
        }
        Dirty=Old || Copy!=0;
        return;
    }
    if(HadFile)
    {
        ReadOnlySave=true;
        SaveNotice=TEXT("原存档已保留，本次进度仅在游戏内有效");
    }
}
void FFoldPlay::Save()
{
    if(!SafeIO || ReadOnlySave || !Dirty)return;
    IFileManager::Get().MakeDirectory(*Path(TEXT("")),true);
    auto Store=[this](const TArray<uint8>& Data,const TCHAR* File)
    {
        const FString Final=Path(File),Temp=Final+TEXT(".tmp");
        return FFileHelper::SaveArrayToFile(Data,*Temp) && IFileManager::Get().Move(*Final,*Temp,true,true);
    };
    TArray<uint8> Data;
    Data.Append(reinterpret_cast<const uint8*>(&User),sizeof(User));
    // Only a fully validated ledger can become the fallback.
    if((LastValid.IsEmpty() || Store(LastValid,TEXT("tidebook.bak"))) && Store(Data,TEXT("tidebook.sav")))
    {
        Dirty=false;LastValid=MoveTemp(Data);
        if(SaveNotice==TEXT("进度保存失败，请检查游戏目录权限"))SaveNotice.Reset();
    }
    else SaveNotice=TEXT("进度保存失败，请检查游戏目录权限");
}
int32 FFoldPlay::MaxLook() const
{
    if(User.SealCount()>=6)return 4;
    int32 N=0;while(N<3 && User.Feathers>=FoldSession::Prices[N+1])++N;return N;
}
void FFoldPlay::Begin(AFoldPlayer* InOwner)
{
    Owner=InOwner;
    FDateTime Day=FDateTime::Now();
    DayKey=Day.GetYear()*10000+Day.GetMonth()*100+Day.GetDay();
    FParse::Value(FCommandLine::Get(),TEXT("FoldProof="),Proof);
    if(Proof<0 || Proof>11)Proof=0;
    if(!Proof)Rand.Initialize(int32(uint32(Day.GetTicks())^FPlatformTime::Cycles()));
    if(Proof==2)
    {
        FParse::Value(FCommandLine::Get(),TEXT("FoldTapeRate="),TapeRate);
        if(TapeRate!=60) TapeRate=30;
    }
    SafeIO=Proof==0;
    Load();
    if(Proof)
    {
        int32 Selected=0;
        FParse::Value(FCommandLine::Get(),TEXT("FoldMode="),Selected);
        User.Mode=FMath::Clamp(Selected,0,5);
    }
    if(User.Day!=DayKey)
    {
        User.Day=DayKey;User.Best[3]={};Dirty=true;
    }
    Sim.Start(Mode::Voyage,0);
    Sound.Music=User.Volume*.1f;Sound.Effects=User.Sounds*.1f;
    if(Proof)
    {
        IFileManager::Get().MakeDirectory(*(FPaths::ProjectDir()/TEXT("Dev/Shots")),true);
        UE_LOG(LogTemp,Display,TEXT("FOLD TEST %d at %s"),Proof,*FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()));
    }
    Show(Screen::Home);
    if(FParse::Param(FCommandLine::Get(),TEXT("FoldDemo"))) Start(true);
}
void FFoldPlay::Show(Screen Where)
{
    if(Where==Screen::How || Where==Screen::Settings || Where==Screen::Leave || Where==Screen::Album) Parent=Page;
    Page=Where;PageAge=0;Chooser=0;Pending={};Work=0;HeldSteer=0;Repeat=0;
    Actions.Reset();
    if(Page==Screen::Run)IdleSeconds=0.f;
    if(Page==Screen::Home)
    {
        // Clear the pending run once, including when returning from a demo.
        // Closing an album or options screen can never bank the demo's rewards.
        Done=true;Intro=0;Demo=false;Cinematic=false;Hidden=false;Impact=0;Wind=0;Flash=0;
        PaperBits.Reset();Toast=0;Tip=0;SmoothY=SmoothZ=CameraRoll=0;MenuYaw=0;PreviewSkin=-1;
        Save();
    }
    if(Page!=Screen::Run) Hidden=false;
    const bool ShowCursor=Page!=Screen::Run;
    if(APlayerController* P=Cast<APlayerController>(Owner->GetController()))
    {
        P->SetShowMouseCursor(ShowCursor);
        if(ShowCursor)
        {
            FInputModeGameAndUI UI;
            UI.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            UI.SetHideCursorDuringCapture(false); P->SetInputMode(UI);
        }
        else
        {
            FInputModeGameOnly Controller;
            Controller.SetConsumeCaptureMouseDown(false);
            P->SetInputMode(Controller);
        }
        Cursor=ShowCursor;
    }
}
void FFoldPlay::Start(bool Watch,bool Same)
{
    if(!Done && Page!=Screen::Home && Page!=Screen::How && Page!=Screen::Leave) Bank();
    Demo=Watch;
    // A daily course belongs to the player's local calendar. A run that
    // crossed midnight is credited before the next one rolls its date.
    if(User.Mode==3)
    {
        FDateTime Now=FDateTime::Now();
        int32 Today=Now.GetYear()*10000+Now.GetMonth()*100+Now.GetDay();
        if(Today!=DayKey)
        {
            DayKey=User.Day=Today;User.Best[3]={};Dirty=true;Same=false;
        }
    }
    PreviewSkin=-1;
    if(!Same || !RunSeed)
    {
        RunSeed=User.Mode==3?DayKey:User.Mode==2?Rand.RandRange(500,200000000):1;
    }
    Sim.Start(static_cast<Mode>(User.Mode),unsigned(RunSeed));
    Sim.Gentle=User.Gentle!=0 && User.Mode==0 && !Watch;
    Stage=0; Intro=.6f; Done=false;NewBest=false; PaperBits.Reset();
    Ping=0; Perfect=0;Tip=0;Impact=0;Flash=0;Wind=0;Toast=0;Settle=0;Glow=0;
    SmoothY=0;SmoothZ=0; CameraFov=85;CameraRoll=0;NextStep=0;LastUse=0;
    RecordTime=0;BestDelta=0;Replay.Reset();Ghost.Reset();BestBefore=User.Best[User.Mode].Score;
    HasRecord=User.Best[User.Mode].Win>0;
    Sound.SongCursor=0;Sound.DragonTrack=User.Mode==4;Sound.DuetTrack=User.Mode==5;Sound.DuetSample=-1;
    Sound.Play(EFx::Go,.69f);
    if(SafeIO && User.Mode!=2 && User.Mode!=5 && HasRecord && User.Ghost)
    {
        const FString Name=Path(FoldSession::EchoName(User.Mode));
        const int64 Size=IFileManager::Get().FileSize(*Name);
        if(Size>int64(sizeof(FEchoKey)*2) && Size<=int64(sizeof(FEchoKey)*20000) && Size%sizeof(FEchoKey)==0)
        {
            TArray<uint8> A;
            if(FFileHelper::LoadFileToArray(A,*Name) && A.Num()==Size)
            {
                Ghost.SetNumUninitialized(int32(Size/sizeof(FEchoKey)));
                FMemory::Memcpy(Ghost.GetData(),A.GetData(),Size);
                for(auto& K:Ghost)
                {
                    if(!(K.X>=0 && K.X<1000000 && FMath::Abs(K.Y)<800 && FMath::Abs(K.Turn)<8 && FMath::Abs(K.Z)<2000 && K.Air>=0.f && K.Air<=1.01f && K.Tuck>=0.f && K.Tuck<=1.01f && FMath::Abs(K.Lane)<=1))
                    { Ghost.Reset();break; }
                }
            }
        }
    }
    Show(Screen::Run);
}
void FFoldPlay::Bank()
{
    if(Done || Demo || !SafeIO || Sim.TickNumber==0) return;
    Done=true;Dirty=true;
    auto& R=Sim.R;
    const int32 Was=MaxLook(),Had=User.SealCount();
    User.Feathers=FMath::Min(499999999,User.Feathers+R.Birds);
    const int32 Trial[]={int32(R.Won && User.Mode==0),R.Blooms,R.GoldRoutes,R.Triads,R.MaxCombo,int32(R.Won && User.Mode==1),
        User.Mode==2?int32(R.X/100.f):0,int32(R.Won && User.Mode==3)};
    for(int I=0;I<8;++I)
        User.Impressions[I]=FMath::Clamp(Trial[I],User.Impressions[I],FFoldUser::Goals[I]);
    OutfitNotice.Reset();
    if(User.SealCount()>Had)OutfitNotice=FString::Printf(TEXT("新海印  +%d"),User.SealCount()-Had);
    if(MaxLook()!=Was)
    {
        if(!OutfitNotice.IsEmpty())OutfitNotice+=TEXT("    /    ");
        OutfitNotice+=MaxLook()==4?TEXT("已解锁青鸾"):TEXT("新装束已解锁");
    }
    User.Trips++;
    auto& B=User.Best[User.Mode];
    NewBest=R.Total()>B.Score;
    B.Score=FMath::Max(B.Score,R.Total());B.Distance=FMath::Max(B.Distance,int32(R.X/100.f));
    if(R.Won)
    {
        ++B.Win;
        if(User.Mode==4 && B.Win==1)OutfitNotice=TEXT("已解锁烛龙");
        if(B.Time<=0.f || R.Clock<B.Time)
        {
            B.Time=R.Clock;
            if(Replay.Num()>3 && !ReadOnlySave)
            {
                TArray<uint8> Raw;
                Raw.Append(reinterpret_cast<const uint8*>(Replay.GetData()),Replay.Num()*sizeof(FEchoKey));
                IFileManager::Get().MakeDirectory(*Path(TEXT("")),true);
                FFileHelper::SaveArrayToFile(Raw,*Path(FoldSession::EchoName(User.Mode)));
            }
        }
    }
    Save();
}
void FFoldPlay::FrameGhost(float Dt)
{
    if(Demo || User.Mode==2 || User.Mode==5 || Replay.Num()>=20000) return;
    RecordTime-=Dt;
    const auto& R=Sim.R;
    if(RecordTime<=0)
    {
        Replay.Add({Sim.DisplayX(),R.Y,R.Z,Sim.DisplayRoll(),R.AirTime,R.Tuck,R.Lane});
        RecordTime+=1.f/15.f;
    }
}
void FFoldPlay::Finish()
{
    Bank();Show(Screen::Results);
    Result=0;
    UE_LOG(LogTemp,Display,TEXT("FOLD RESULT score=%d win=%d hits=%d metres=%.1f seconds=%.2f"),Sim.R.Total(),Sim.R.Won,Sim.R.Hits,Sim.R.X/100.f,Sim.R.Clock);
}
ECmd FFoldPlay::Over() const
{
    for(int32 I=Actions.Num()-1;I>=0;--I) if(Actions[I].Bounds.IsInside(Mouse)) return Actions[I].What;
    return Cmd::None;
}
void FFoldPlay::Act(Cmd What,int Sign)
{
    const auto Toggle=[](int32& X){X=X?0:1;};
    if(What==Cmd::None) return;
    if(What!=Cmd::Start && What!=Cmd::Retry && What!=Cmd::Watch)Sound.Play(EFx::Tap,.45f,Sign<0?.87f:1.f);
    switch(What)
    {
        case Cmd::Pick0:case Cmd::Pick1:case Cmd::Pick2:case Cmd::Pick3:case Cmd::Pick4:case Cmd::Pick5:
            User.Mode=int32(What)-int32(Cmd::Pick0);Dirty=true;Glow=1;break;
        case Cmd::Next:case Cmd::Prev:
            User.Mode=(User.Mode+(What==Cmd::Next?1:5))%6;
            Dirty=true;Glow=1; break;
        case Cmd::Start: Start(false);break;
        case Cmd::Watch: Start(true);break;
        case Cmd::Pause: Show(Screen::Pause);break;
        case Cmd::Resume: Show(Screen::Run);break;
        case Cmd::Home: Bank();Show(Screen::Home);break;
        case Cmd::Retry: Start(Demo,true);break;
        case Cmd::How: Show(Screen::How);break;
        case Cmd::Album: Show(Screen::Album);break;
        case Cmd::Quit: Show(Screen::Leave);break;
        case Cmd::Confirm:
            Save();UKismetSystemLibrary::QuitGame(Owner,Cast<APlayerController>(Owner->GetController()),EQuitPreference::Quit,false);break;
        case Cmd::Settings: Show(Screen::Settings);break;
        case Cmd::Back: Save();Show(Parent);break;
        case Cmd::Wear:
        {
            int32 Current=PreviewSkin>=0?PreviewSkin:User.Outfit;
            int32 Skin=(Current+1)%6;
            MenuYaw=.82f;
            if(CanWear(Skin))
            {
                User.Outfit=Skin;PreviewSkin=-1;Dirty=true;
            }
            else PreviewSkin=Skin;
            Tip=3.1f; break;
        }
        case Cmd::Audio: User.Volume=(User.Volume+11+Sign)%11;break;
        case Cmd::Fx: User.Sounds=(User.Sounds+11+Sign)%11;break;
        case Cmd::Tips: Toggle(User.Tips);break;
        case Cmd::Motion: Toggle(User.Motion);break;
        case Cmd::Ghost: Toggle(User.Ghost);break;
        case Cmd::Quality: Toggle(User.Quality);break;
        case Cmd::Help:Toggle(User.Gentle);Sim.Gentle=User.Gentle && User.Mode==0 && !Demo;break;
        default:break;
    }
    if(Page==Screen::Settings)
    {
        Sound.Music=.1f*User.Volume; Sound.Effects=.1f*User.Sounds; Dirty=true;
    }
}
void FFoldPlay::Input(APlayerController* P,float Dt)
{
    if(!P) return;
    using K=EKeys;
    auto Tap=[&](const FKey& Key)
    {
        if(!P->WasInputKeyJustPressed(Key)) return false;
        Pad=Key.IsGamepadKey(); return true;
    };
    auto Down=[&](const FKey& Key){return P->IsInputKeyDown(Key);};
    if(Cursor!=(Page!=Screen::Run)) { P->SetShowMouseCursor(Page!=Screen::Run); Cursor=Page!=Screen::Run; }
    if(Page!=Screen::Run)
    {
        float X=0,Y=0;
        if (P->GetMousePosition(X,Y))
        {
            Mouse=FVector2D((X-HudX)/HudScale,(Y-HudY)/HudScale);
            if(FMath::Abs(X-LastMouseX)+FMath::Abs(Y-LastMouseY)>2)Pad=false;
            LastMouseX=X;LastMouseY=Y;
            if(Tap(K::LeftMouseButton) && Over()!=Cmd::None){Act(Over());return;}
        }
    }
    const float Axis=P->GetInputAnalogKeyState(K::Gamepad_LeftX);
    int32 Stick=Axis>.52f?1:Axis<-.52f?-1:0;
    if(Stick && Stick!=LastStick)Pad=true;
    const bool Left=Tap(K::A)||Tap(K::Left)||Tap(K::Gamepad_DPad_Left)||(Stick<0 && LastStick>=0);
    const bool Right=Tap(K::D)||Tap(K::Right)||Tap(K::Gamepad_DPad_Right)||(Stick>0 && LastStick<=0);
    LastStick=Stick;
    const bool Up=Tap(K::Up)||Tap(K::W)||Tap(K::Gamepad_DPad_Up);
    const bool Low=Tap(K::Down)||Tap(K::S)||Tap(K::Gamepad_DPad_Down);
    const bool Enter=Tap(K::Enter)||Tap(K::SpaceBar)||Tap(K::Gamepad_FaceButton_Bottom);
    const bool Esc=Tap(K::Escape)||Tap(K::Gamepad_Special_Right)||Tap(K::P);
    const bool Back=Esc||(Page!=Screen::Run && (Tap(K::Gamepad_FaceButton_Right)||Tap(K::BackSpace)));
    if(Tap(K::F11))
    {
        if(UGameUserSettings* G=UGameUserSettings::GetGameUserSettings())
        {
            G->SetFullscreenMode(G->GetFullscreenMode()==EWindowMode::Windowed?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
            G->ApplyResolutionSettings(false);
        }
    }
    switch(Page)
    {
        case Screen::Home:
        {
            const FKey Selectors[]={K::One,K::Two,K::Three,K::Four,K::Five,K::Six};
            for(int32 I=0;I<6;++I)if(Tap(Selectors[I])){Act(Cmd(int32(Cmd::Pick0)+I));return;}
            if(Left)Act(Cmd::Prev,-1);
            else if(Right) Act(Cmd::Next);
            else if(Enter) Act(Cmd::Start);
            else if(Tap(K::Tab)||Tap(K::Gamepad_FaceButton_Left))Act(Cmd::How);
            else if(Tap(K::V)||Tap(K::Gamepad_FaceButton_Top))Act(Cmd::Watch);
            else if(Tap(K::J)||Tap(K::Gamepad_Special_Left))Act(Cmd::Album);
            else if(Tap(K::C)||Tap(K::Gamepad_LeftShoulder))Act(Cmd::Wear);
            else if(Tap(K::O)||Tap(K::Gamepad_RightShoulder))Act(Cmd::Settings);
            else if(Back)Act(Cmd::Quit);
            break;
        }
        case Screen::Album:
            if(Back || Enter || Tap(K::J) || Tap(K::Gamepad_Special_Left))Act(Cmd::Back);
            break;
        case Screen::How:
            if(Back || Tap(K::Tab)) Act(Cmd::Back);
            else if(Enter) Act(Parent==Screen::Home?Cmd::Start:Cmd::Back);
            break;
        case Screen::Settings:
        {
            const Cmd Settings[]={Cmd::Audio,Cmd::Fx,Cmd::Tips,Cmd::Help,Cmd::Motion,Cmd::Ghost,Cmd::Quality};
            if(Back || Tap(K::O))Act(Cmd::Back);
            else if(Up || Low)
            {
                Chooser=(Chooser+7+(Up?-1:1))%7;Sound.Play(EFx::Tap,.34f);
            }
            else if(Enter || Left || Right) Act(Settings[Chooser],Left?-1:1);
            break;
        }
        case Screen::Leave:
            if(Back || Tap(K::N)) Act(Cmd::Back);
            else if(Enter || Tap(K::Y)) Act(Cmd::Confirm);
            break;
        case Screen::Pause:
            if(Esc || Enter)Act(Cmd::Resume);
            else if(Tap(K::R)||Tap(K::Gamepad_FaceButton_Top))Act(Cmd::Retry);
            else if(Tap(K::M)||Tap(K::Gamepad_FaceButton_Right))Act(Cmd::Home);
            else if(Tap(K::Tab)||Tap(K::Gamepad_FaceButton_Left))Act(Cmd::How);
            else if(Tap(K::O)||Tap(K::Gamepad_RightShoulder))Act(Cmd::Settings);
            break;
        case Screen::Results:
            if(PageAge<.32f) break;
            if(Won() && Result<EncoreLength)
            {
                if(Enter || Back)Result=EncoreLength;
                else if(Tap(K::R)||Tap(K::Gamepad_FaceButton_Top))Act(Cmd::Retry);
                break;
            }
            if(Enter || Tap(K::R)||Tap(K::Gamepad_FaceButton_Top))Act(Cmd::Retry);
            else if(Back || Tap(K::M))Act(Cmd::Home);
            break;
        case Screen::Run:
        {
            if(Esc){ Act(Cmd::Pause);return; }
            if(Tap(K::R)){Act(Cmd::Retry);return;}
            if(Tap(K::H)||Tap(K::Gamepad_Special_Left))Hidden=!Hidden;
            if(Demo){ if(Enter||Tap(K::V))Act(Cmd::Home);return; }
            if(User.Mode==5)
            {
                if(Tap(K::W) || Tap(K::Gamepad_DPad_Up))Pending.Duet[0]=1;
                else if(Tap(K::S) || Tap(K::Gamepad_DPad_Down))Pending.Duet[0]=-1;
                if(Tap(K::Up) || Tap(K::Gamepad_FaceButton_Top))Pending.Duet[1]=1;
                else if(Tap(K::Down) || Tap(K::Gamepad_FaceButton_Bottom))Pending.Duet[1]=-1;
                break;
            }
            const int Now=(Down(K::D)||Down(K::Right)||Down(K::Gamepad_DPad_Right)||Stick>0?1:0)
                        -(Down(K::A)||Down(K::Left)||Down(K::Gamepad_DPad_Left)||Stick<0?1:0);
            if(Left || Right){Pending.Steer=Left?-1:1;Repeat=.267f;}
            else if(Now && Now==HeldSteer && (Repeat-=Dt)<=0.f){ Pending.Steer=Now;Repeat=.31f;}
            HeldSteer=Now;
            if(Tap(K::Q)||Tap(K::Gamepad_LeftShoulder)) Pending.Turn=-1;
            if(Tap(K::E)||Tap(K::Gamepad_RightShoulder)) Pending.Turn=1;
            Pending.AutoTurn|=Up||Tap(K::RightMouseButton);
            Pending.Jump|=Enter;
            Pending.Holding=Down(K::SpaceBar)||Down(K::Gamepad_FaceButton_Bottom);
            Pending.Duck|=Low||Tap(K::LeftControl)||Tap(K::Gamepad_FaceButton_Right);
            Pending.Low=Down(K::S)||Down(K::Down)||Down(K::LeftControl)||Down(K::Gamepad_FaceButton_Right)||Down(K::Gamepad_DPad_Down);
            Pending.Dash|=Tap(K::LeftShift)||Tap(K::RightShift)||Tap(K::LeftMouseButton)||Tap(K::Gamepad_FaceButton_Left);
            Pending.Fly|=Tap(K::F)||Tap(K::Gamepad_FaceButton_Top);
            break;
        }
    }
}
FString FFoldPlay::Lesson() const
{
    switch(Sim.Error)
    {
        case Cue::Jump:return Pad?TEXT("红栏前按 A 跳跃"):TEXT("红栏前按空格跳跃");
        case Cue::Gap:return Pad?TEXT("按住 A 滑过断桥"):TEXT("按住空格滑过断桥");
        case Cue::Turn:return Pad?TEXT("方向键上可自动翻面"):TEXT("按 W 可自动翻面");
        case Cue::Duck:return Pad?TEXT("按 B 滑过蓝门"):TEXT("按 S 滑过蓝门");
        case Cue::Dash:return Pad?TEXT("按 X 冲破晶墙"):TEXT("按 SHIFT 冲破晶墙");
        case Cue::Dodge:return TEXT("跟随金鸟换道");
        case Cue::Pearl:return Pad?TEXT("按 Y 反弹八珠"):TEXT("按 F 反弹八珠");
        default:return TEXT("回到风里");
    }
}
void FFoldPlay::ToastText(const FString& Text,FColor C,float Span)
{
    Notice=Text;Toast=Span;Tag=C;
}
void FFoldPlay::Erupt(const FoldSim::Signal& E,FColor Color,int32 Count,float Size,float Power)
{
    const int32 Max=User.Quality?280:140;
    for(int32 I=0;I<Count && PaperBits.Num()<Max;++I)
    {
        float F=Rand.FRandRange(.29f,.74f);
        float Angle=Rand.FRandRange(-PI,PI);
        float W=Rand.FRandRange(.37f,1.f)*Power;
        float Y=FMath::Sin(Angle),Z=FMath::Cos(Angle);
        FVector Vel(Rand.FRandRange(-.12f,.95f)*Power,Y*W,Z*W+.38f*Power);
        FVector O(E.X+Rand.FRandRange(-24,24),E.Y+Y*39,E.Z+28+Z*22);
        FColor Dye=Fold::Mix(Color,Fold::Ink(0xFFF5CA),Rand.FRandRange(0.f,.74f));
        PaperBits.Add({O,Vel,F,F,Angle,float(Size*Rand.FRandRange(.44f,1.25f)),Dye,E.Side});
    }
}
void FFoldPlay::React(const FoldSim::Signal& E)
{
    using namespace Fold;
    const FColor Mint=Ink(0x6FF6CE),Honey=Ink(0xFFD36D),Red=Ink(0xFF7F61),Sky=Ink(0x83E9FF);
    float Pan=FMath::Clamp(E.Y/890.f,-.65f,.65f);
    switch(E.What)
    {
        case EV::Jump:Sound.Play(EFx::Jump,User.Mode==5?.46f:.62f,User.Mode==5?(E.Y>0.f?1.16f:.94f):1.f,User.Mode==5?Pan:0.f);Erupt(E,Mint,10,9,452);break;
        case EV::Duck: Sound.Play(EFx::Slide,User.Mode==5?.44f:.58f,User.Mode==5?(E.Y>0.f?1.14f:.95f):1.f,User.Mode==5?Pan:0.f);Erupt(E,Honey,17,8,312);break;
        case EV::Slam:Sound.Play(EFx::Slam,.63f);break;
        case EV::Land:
            Sound.Play(EFx::Land,E.Value?.65f:.46f);
            Impact=E.Value?.86f:.26f;Erupt(E,Ink(CurrentColor()),E.Value?26:9,11,411);break;
        case EV::Dash: Sound.Play(EFx::Dash,.68f);Wind=1.f;Impact=.28f;Erupt(E,Sky,18,11,544);break;
        case EV::Fold:
            Sound.Play(EFx::Fold,.68f,1.f,.41f*E.Value);Wind=.92f;Erupt(E,Ink(CurrentColor()),24,18,721);break;
        case EV::FailTurn:
            Sound.Play(EFx::Invalid,.31f);
            if(E.Value) ToastText(Pad?(E.Value>0?TEXT("右侧有路   RB"):TEXT("左侧有路   LB")):
                                      (E.Value>0?TEXT("右侧有路   E"):TEXT("左侧有路   Q")),Honey,.69f);
            else ToastText(TEXT("等待桥面展开"),Honey,.61f);
            break;
        case EV::Switch:Tip=1.95f;break;
        case EV::Blossom:
            Sound.Play(EFx::Ring,.51f,1.36f,Pan);Sound.Play(EFx::Boost,.61f,.89f);
            Erupt(E,Ink(0xFF654F),45,15,834);Erupt(E,Honey,19,9,667);Wind=1.f;Flash=.22f;break;
        case EV::Sky:
            Sound.Play(EFx::Ring,.63f,.86f+E.Value*.11f,Pan);
            Erupt(E,E.Value>=3?Honey:Mint,36,18,735);
            ToastText(E.Value>=3?TEXT("三环全中  +20%"):TEXT("穿云"),E.Value>=3?Honey:Mint,.79f);
            break;
        case EV::Boost:Sound.Play(EFx::Boost,.56f);Wind=.91f;Erupt(E,Mint,17,13,505);break;
        case EV::Spring:Sound.Play(EFx::Spring,.58f);Impact=.3f;Erupt(E,Honey,30,12,650);break;
        case EV::Bird:
            Sound.Play(EFx::Bird,.32f,1.f+.035f*E.Value,.45f*Pan);Ping=1;
            Erupt(E,Honey,6,8,280);break;
        case EV::Halo:Sound.Play(EFx::Ring,.49f,1.f,.45f*Pan);Erupt(E,Honey,26,13,685);Ping=1.9f;break;
        case EV::Break:Sound.Play(EFx::Glass,.63f);Erupt(E,Sky,68,27,1170);Flash=.21f;Impact=.73f;break;
        case EV::Near:ToastText(TEXT("擦肩"),Mint);break;
        case EV::Beat:
            if(E.Why==Cue::Turn)ToastText(TEXT("翻卷"),Ink(CurrentColor()),.69f);
            break;
        case EV::Perfect:
            Perfect=1.f;
            Sound.Play(EFx::Perfect,.35f,1.f+.006f*(Sim.R.Perfects%8));
            ToastText(FoldSession::CueText(E.Why)+TEXT("  +")+FString::FromInt(E.Value),Honey,.94f);
            Erupt(E,Honey,17,10,580);break;
        case EV::Hit:
            Impact=1.f;Flash=.4f;Sound.Play(EFx::Hit,.64f);
            if(Sim.Rewind>0) Sound.Play(EFx::Rewind,.59f);
            Erupt(E,Red,53,22,937);Toast=0;Perfect=0;break;
        case EV::Save:
            Sound.Play(EFx::Save,.48f);ToastText(User.Tips?Lesson():FString(TEXT("回到风里")),Mint,1.42f);break;
        case EV::Full:
            Sound.Play(EFx::Ready,.44f);Glow=1;break;
        case EV::Flight:
            Sound.Play(EFx::Flight,.72f);Erupt(E,Honey,72,24,940);
            Flash=.34f;Wind=.94f;ToastText(TEXT("踏 鲲"),Honey,1.12f);break;
        case EV::Return:Sound.Play(EFx::Save,.38f,1.24f); Erupt(E,Honey,32,17,769);break;
        case EV::Checkpoint:
            Sound.Play(EFx::Gate,.48f);Erupt(E,Mint,32,14,780);break;
        case EV::Finish:Sound.Play(EFx::Win,.75f);break;
        case EV::Out:Sound.Play(EFx::Out,.63f);break;
        case EV::Flame:
            Sound.Play(EFx::Roar,.66f,.975f+.013f*(E.Value%4),E.Value%2?.30f:-.30f);break;
        case EV::Mirror: Sound.Play(EFx::Mirror,.58f,E.Value?1.13f:1.f);break;
        case EV::Fizzle: Sound.Play(EFx::Invalid,.36f);ToastText(TEXT("等火珠靠近"),Honey,.47f);break;
        case EV::Phoenix:
            Sound.Play(EFx::Phoenix,.74f,E.Value?1.07f:.985f,Pan);
            Erupt(E,Honey,46,15,690);Wind=1;Impact=.49f;Flash=.24f;
            Perfect=E.Value?1.f:0.f;
            ToastText(E.Value?TEXT("凤羽回击"):TEXT("反弹成功"),Honey,.72f);break;
        case EV::Scorch:
            Erupt(E,Red,37,15,560);Impact=.56f;Flash=.21f;
            Sound.Play(EFx::Hit,.55f,.85f);Perfect=0;
            ToastText(TEXT("火珠擦过    连击中断"),Red,1.01f);break;
        case EV::LockBreak:
            Sound.Play(EFx::Chain,.62f,.95f+.018f*E.Value,E.Value%2?.34f:-.34f);
            if(Sim.R.Pure && Sim.R.Precise%3==0 && E.Value<FoldSim::DragonSeals)
                ToastText(TEXT("三次完美    补充回溯"),Mint,1.08f);
            break;
        case EV::Unbound:
            Sound.Play(EFx::Unseal,.68f);Flash=.44f;Wind=1.f;
            Erupt(E,Ink(0x8BFFF1),57,19,773);Erupt(E,Honey,42,18,742);
            ToastText(TEXT("龙锁已解    并肩飞行"),Honey,1.8f);break;
        case EV::InTime:
            Sound.Play(EFx::Perfect,.52f,1.f+(Sim.Pair.Chain%4)*.044f);
            if(E.Value>=2)Perfect=.9f;
            ToastText(TEXT("合拍"),Honey,.54f);break;
        case EV::Fray:
            Sound.Play(EFx::Hit,.48f,.99f,Pan);Erupt(E,Red,23,14,494);
            Impact=.41f;Flash=.11f;Perfect=0.f;break;
        case EV::Mend:
            Sound.Play(EFx::Save,.61f,1.13f);ToastText(TEXT("三次合拍    补一颗心"),Mint,1.02f);break;
        case EV::DoubleLift:
            Sound.Play(EFx::Flight,.47f,1.5f);Flash=.22f;Wind=.84f;break;
        case EV::Lane:Sound.Play(EFx::Steer,.35f,1.f,.47f*E.Value);break;
    }
}
void FFoldPlay::Advance(float Dt)
{
    ++Frames;
    float D=FMath::Clamp(Dt,.0001f,.1f);
    if(Proof==1 || Proof>=4)D=1.f/60.f;
    if(Proof==2)D=1.f/float(TapeRate);
    LastDt=Dt;
    Age+=D*(Page==Screen::Pause?.08f:Sim.Rewind>0.f?.26f:1.f);
    PageAge+=D;
    if(!Proof)
    {
        bool Focus=FApp::HasFocus();
        if(Page==Screen::Run && !Demo && LastInFocus && !Focus) Show(Screen::Pause);
        LastInFocus=Focus;
        Input(Cast<APlayerController>(Owner->GetController()),D);
    }
    else Prove();
    auto Decay=[D](float& V,float Rate=1.f){V=FMath::Max(0.f,V-D*Rate);};
    Decay(Glow,1.7f);Decay(Ping,5.2f);
    Decay(Toast);Decay(Tip);Decay(Flash,2.65f);Decay(Perfect,1.46f);Decay(Impact,3.65f);
    Decay(MenuYaw,3.2f);
    if(PreviewSkin>=0 && Tip<=0.f) PreviewSkin=-1;
    if(Moving())
    {
        Decay(Intro);
        if(!Proof && !Demo && User.Mode==0)
        {
            const bool Intent=Pending.Steer || Pending.Turn || Pending.AutoTurn || Pending.Jump || Pending.Duck || Pending.Dash || Pending.Fly;
            IdleSeconds=Intent?0.f:IdleSeconds+D;
        }
        float Scale=(Demo||Proof)?1.f:Sim.GuideScale();
        Work+=D*Scale;
        auto& R=Sim.R;
        while(Work+1.e-7f>=FoldSim::Step && !R.Done)
        {
            FoldSim::Controls In=(Demo || Proof==2 || Proof==3)?Sim.Pilot(true,true):Pending;
            Sim.Tick(In);
            Pending.ClearEdges();
            for(const auto& E:Sim.Events) React(E);
            Work-=FoldSim::Step;
            FrameGhost(FoldSim::Step);
        }
        const int32 StepNo=int32(R.X/(FFoldPose::StrideCm*.5f));
        if(StepNo!=NextStep && R.Ground && (User.Mode!=5 || (Sim.Pair.Fox[0].Z<.01f || Sim.Pair.Fox[1].Z<.01f)) && R.Slide<=0 && R.Dash<=0 && R.Fold<=0 && Sim.Rewind<=0)
            Sound.Play(EFx::Step,.19f,NextStep%2 ? .98f : 1.04f,NextStep%2 ? -.15f:.15f);
        NextStep=StepNo;
        for(int32 I=PaperBits.Num()-1;I>=0;--I)
        {
            auto& Bit=PaperBits[I];
            Bit.Life-=D;Bit.P+=Bit.Speed*D; Bit.Speed.Z-=965.f*D;
            if(Bit.Life<=0 || Bit.P.X<Sim.DisplayX()-685.f) PaperBits.RemoveAtSwap(I,1,EAllowShrinking::No);
        }
        Decay(Wind,1.78f);
        Wind=FMath::Max(Wind,R.Flight>0?.70f:R.Boost>0?.47f:.0f);
        if(R.Done)Finish();
        else if(IdleSeconds>=17.f && R.Guard>0.f && Sim.Rewind<=0.f && Sim.Revivals>=2)Show(Screen::Pause);
    }
    if(Page==Screen::Results)
    {
        const float Before=Result;
        Result+=D;
        if(Won() && Before<.947f && Result>=.947f)
        {
            Sound.Play(EFx::Land,.46f);
            Sound.Play(EFx::Perfect,.55f,1.04f);
        }
        if(Demo && Result>(Won()?6.5f:4.9f)) Show(Screen::Home);
    }
    Sound.DuetSample=(Page==Screen::Run && User.Mode==5)?int32(Sim.TickNumber*400):-1;
    if(Owner->Stream || Sound.FramesToWrite)
        Sound.Send(Owner->Stream,!Menu(),Page!=Screen::Run && Page!=Screen::Home && !(Won() && Result<EncoreLength),Sim.Rewind>0?1.f:0.f);
    DrawScene(D);
}
