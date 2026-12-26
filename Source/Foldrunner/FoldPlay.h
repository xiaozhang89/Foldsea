#pragma once
#include "CoreMinimal.h"
#include "FoldRun.h"
#include "FoldMesh.h"
#include "Camera/CameraTypes.h"

class USoundWaveProcedural;
class AFoldPlayer;
enum class EFoldScreen : uint8 { Home, How, Run, Pause, Results, Settings, Leave, Album };
enum class ECmd : uint8 { None, Start, Back, Next, Prev, How, Wear, Watch, Settings, Quit, Home, Retry, Resume,
    Audio, Fx, Tips, Motion, Ghost, Help, Quality, Confirm, Pause, Album, Pick0, Pick1, Pick2, Pick3, Pick4, Pick5 };
enum class EFx : uint8 { Tap, Go, Step, Jump, Slide, Slam, Land, Dash, Fold, Invalid, Boost, Spring, Bird, Ring, Glass,
    Perfect, Hit, Rewind, Save, Ready, Flight, Gate, Win, Out, Steer, Roar, Mirror, Phoenix, Chain, Unseal, Count };
struct FSoundMix
{
    struct FVoice { int32 Index; float Head,Rate,Left,Right; };
    TArray<int16> Clips[int(EFx::Count)];
    TArray<int16> Title, Song, DragonSong, DuetSong;
    bool DragonTrack=false, DuetTrack=false;
    int32 DuetSample=-1;
    TArray<FVoice> Voices;
    TArray<int16> Output;
    // Optional fixed-rate audio print for the in-engine capture pass.
    TArray<uint8> PrintedWave;
    TArray<int16> PrintedFX;
    int32 FramesToWrite=0;
    int32 IntroCursor=0, SongCursor=0;
    float PlayMix=0,Gain=.0f, Music=1.f, Effects=1.f, LowPass=0,SmoothedL=0,SmoothedR=0;
    void Load();
    void Play(EFx Id,float Level=1,float Pitch=1,float Pan=0);
    void Send(USoundWaveProcedural* Stream,bool Game,bool Dim,float Slow);
};
struct FFoldBest
{
    int32 Score=0, Distance=0, Win=0;
    float Time=0;
};
struct FFoldUser
{
    int32 Format=9;
    int32 Feathers=0, Outfit=0, Mode=0, Day=0, Volume=7, Sounds=8, Tips=1, Motion=1, Ghost=1, Gentle=1, Quality=1;
    FFoldBest Best[6]{};
    int32 Trips=0;
    static constexpr int32 Goals[]={1,3,3,1,150,1,3000,1};
    int32 Impressions[8]={};
    int32 SealCount() const
    {
        int32 Count=0;for(int I=0;I<8;++I)Count+=Impressions[I]>=Goals[I]?1:0;
        return Count;
    }
};
struct FEchoKey
{
    float X,Y,Z,Turn,Air,Tuck;
    int32 Lane;
};
struct FPaperScrap
{
    FVector P,Speed;
    float Life=0, Born=0, Spin=0, Scale=0;
    FColor Dye;
    int32 Side=0;
};
struct FFoldPress
{
    FBox2D Bounds;
    ECmd What;
};
struct FFoldPlay
{
    using EV=FoldSim::Event;
    using Cue=FoldSim::Cue;
    using Mode=FoldSim::Mode;
    using Cmd=ECmd;
    using Screen=EFoldScreen;
    FoldSim::Run Sim;
    FoldSim::Controls Pending;
    Screen Page=Screen::Home, Parent=Screen::Home;
    FSoundMix Sound;
    FFoldMesh Mesh;
    FFoldUser User;
    TArray<uint8> LastValid;
    FString SaveNotice;
    bool ReadOnlySave=false;
    float IdleSeconds=0.f;
    FMinimalViewInfo View;
    TArray<FEchoKey> Replay, Ghost;
    TArray<FPaperScrap> PaperBits;
    TArray<FFoldPress> Actions;
    TArray<float> DrawTimes;
    int32 TapeRate=30;
    double LastSample=0;
    FRandomStream Rand{1783};
    FVector2D Mouse=FVector2D(-9999,-9999);
    FString Notice, Extra, OutfitNotice, RunTitle;
    float Age=0, PageAge=0, Work=0, Intro=0, SmoothY=0, SmoothZ=0, CameraFov=84, CameraRoll=0;
    float Impact=0, Flash=0, Wind=0, Perfect=0, Ping=0, Toast=0, Tip=0, Settle=0, Result=0, Glow=0;
    float RecordTime=0, BestDelta=0, FlightTilt=0, Aim=0, Repeat=0, MenuYaw=0, LastMouseX=0, LastMouseY=0;
    float HudScale=1.f, HudX=0, HudY=0, SongTime=0, LastDt=0, Benchmark=0;
    int32 Chooser=0, HeldSteer=0, NextStep=0, Stage=0, LastUse=0, LastStick=0, PreviewSkin=-1, BestBefore=0;
    int32 DayKey=0, Frames=0, Proof=0, ShotNo=0, ScreenCountdown=0, RunSeed=0;
    bool Demo=false, Cinematic=false, Pad=false, Hidden=false, Cursor=false, Ranked=true, NewBest=false;
    bool Done=false, Dirty=false, SoundOn=true, LastInFocus=true, SafeIO=true, HasRecord=false;
    AFoldPlayer* Owner=nullptr;
    FColor Tag=FColor::White;
    void Begin(AFoldPlayer* InOwner);
    void Advance(float Dt);
    void Input(APlayerController* P,float Dt);
    void Act(Cmd What,int Sign=1);
    void Show(Screen Where);
    void Start(bool Watch,bool Same=false);
    void Bank();
    void Save();
    void Load();
    void React(const FoldSim::Signal& E);
    void ToastText(const FString& Text,FColor C,float Span=1.f);
    void DrawScene(float Dt);
    void Finish();
    void Prove();
    void CheckSave();
    void CheckJourneys();
    FString Lesson() const;
    void EndTape();
    void SummarizeBench();
    void FrameGhost(float Dt);
    void Erupt(const FoldSim::Signal& E,FColor Color,int32 Count,float Size,float Power);
    int32 MaxLook() const;
    bool CanWear(int32 Outfit) const {return Outfit==5?User.Best[4].Win>0:Outfit>=0 && Outfit<=MaxLook();}
    void CheckLegacy();
    ECmd Over() const;
    FString Path(const FString& File) const;
    static constexpr float EncoreLength=1.83f;
    bool Won() const {return Page==Screen::Results && Sim.R.Won;}
    float Salute() const {return Won()?FoldSim::Unit(Result/1.35f):0.f;}
    float WorldX() const
    {
        const float Coast=Won()?FMath::Min(Result/.95f,1.f):0.f;
        return Sim.DisplayX()+1240.f*Coast*(2.f-Coast);
    }
    bool Menu() const {return Page==Screen::Home || ((Page==Screen::How || Page==Screen::Settings || Page==Screen::Leave || Page==Screen::Album) && Parent==Screen::Home);}
    bool Moving() const {return Page==Screen::Run && !Sim.R.Done;}
    uint32 CurrentColor() const { const uint32 Swatch[]={0x72F3CB,0xFFBB55,0x83CBFF,0xFF84A7};return Swatch[Sim.R.Side & 3]; }
};