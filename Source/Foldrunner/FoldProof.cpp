#include "FoldPlay.h"
#include "FoldGame.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "UnrealClient.h"
#include "Misc/Compression.h"

namespace FoldProof
{
FString ShotPath(const FString& File)
{
    return FPaths::ProjectDir()/TEXT("Dev/Shots")/File;
}
void Report(const FString& File, const FString& Data)
{
    FFileHelper::SaveStringToFile(Data,*ShotPath(File),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
// An opt-in, lossless fixed-step render path. Frames are the exact BGRA
// viewport readback. No overlay, smoothing, interpolation or post-crop.
static int32 CaptureIndex=-1;
static int32 StopAfter=0;
static bool Fast=false;
static FDelegateHandle CaptureHandle;
static void Capture(int32 W,int32 H,const TArray<FColor>& Pixels)
{
    if(CaptureIndex<0 || W<=0 || H<=0 || Pixels.Num()!=W*H)return;
    if(CaptureIndex==0)
        Report(TEXT("Resolution.txt"),FString::Printf(TEXT("%d %d"),W,H));
    static TArray<uint8> Bytes;
    const int64 Raw=int64(Pixels.Num())*sizeof(FColor);
    int64 Packed=Raw+Raw/32+65536;
    Bytes.SetNumUninitialized(int32(Packed),EAllowShrinking::No);
    const FName Codec=Fast?FName(TEXT("LZ4")):FName(NAME_Zlib);
    if(!FCompression::CompressMemory(Codec,Bytes.GetData(),Packed,Pixels.GetData(),Raw,COMPRESS_BiasSpeed))
    {
        Report(TEXT("CaptureError.txt"),TEXT("Cannot compress a gameplay frame."));FPlatformMisc::RequestExit(false);return;
    }
    Bytes.SetNum(int32(Packed),EAllowShrinking::No);
    const FString Where=ShotPath(FString::Printf(TEXT("film_%05d.%s"),CaptureIndex,Fast?TEXT("lbgra"):TEXT("zbgra")));
    if(!FFileHelper::SaveArrayToFile(Bytes,*Where))
    {
        Report(TEXT("CaptureError.txt"),TEXT("Cannot write a gameplay frame."));FPlatformMisc::RequestExit(false);
    }
    CaptureIndex=-1;
}
}
void FFoldPlay::Prove()
{
    // In-engine, deterministic scene sampler. Never modifies the local record.
    auto Shot=[&](FString Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Dev/Shots")/(Name+TEXT(".png"))),false,false);
        UE_LOG(LogTemp,Display,TEXT("FOLD SHOT %s x=%.1f t=%.2f"),*Name,Sim.R.X,Sim.R.Time);
    };
    if(Proof==1)
    {
        if(Frames<40 || FScreenshotRequest::IsScreenshotRequested())return;
        if(++ScreenCountdown<6)return;
        ScreenCountdown=0;
        if(ShotNo==0) {Age=1.85f;PageAge=2.f;Shot(TEXT("00_Home"));}
        else if(ShotNo==1){Show(Screen::How);PageAge=.7f;Shot(TEXT("01_Guide"));}
        else if(ShotNo==2){Show(Screen::Home);Show(Screen::Settings);PageAge=.7f;Shot(TEXT("02_Settings"));}
        else if(ShotNo==3){Show(Screen::Home);Start(false);Intro=0;Shot(TEXT("03_Start"));}
        else
        {
            constexpr float Target[]={1.67f,3.32f,5.95f,8.72f,11.56f,13.35f,16.3f,23.f,31.f,43.f,60.f,74.3f,90.f,102.f};
            if(ShotNo-4>=int32(UE_ARRAY_COUNT(Target)))
            {
                if(ShotNo==18){Result=.54f;Shot(TEXT("18_Leap"));}
                else if(ShotNo==19){Result=1.39f;Shot(TEXT("19_Victory"));}
                else FPlatformMisc::RequestExit(false);
                ++ShotNo;
                return;
            }
            if(ShotNo==4) User.Gentle=0;
            const float Goal=Target[ShotNo-4];
            float Shutter=Sim.R.Clock;
            while(!Sim.R.Done && Sim.R.Clock<Goal)
            {
                Sim.Tick(Sim.Pilot(true,true));
                if(Sim.R.Clock>Goal-.1f)for(auto& E:Sim.Events) React(E);
            }
            Age+=Sim.R.Clock-Shutter;
            PageAge=Goal;
            SmoothY=Sim.R.Y*.76f; SmoothZ=Sim.R.Z*(Sim.R.Flight>0?.78f:.43f);
            CameraFov=86.f+(Sim.R.Speed-1800.f)*.0045f;
            if(Sim.R.Done) {Finish();PageAge=Result=3;}
            Shot(FString::Printf(TEXT("%02d_Run"),ShotNo));
        }
        ++ShotNo;
    }
    if(Proof==2)
    {
        // The audio mixer, scene pose and HUD advance by one video frame together.
        if(Frames<30)return;
        const int32 Fn=Frames-30;
        if(Fn==0)
        {
            FoldProof::Fast=FParse::Param(FCommandLine::Get(),TEXT("FoldFast"));
            if(FoldProof::Fast || FParse::Param(FCommandLine::Get(),TEXT("FoldRaw")))
                FoldProof::CaptureHandle=UGameViewportClient::OnScreenshotCaptured().AddStatic(&FoldProof::Capture);
            FParse::Value(FCommandLine::Get(),TEXT("FoldFrameLimit="),FoldProof::StopAfter);
            Sound.FramesToWrite=48000/TapeRate;
            Sound.PrintedWave.Reserve(22000000);
            Sound.PrintedFX.Reserve(11000000);
        }
        if(Fn==TapeRate*5/2)
        {
            Start(false);Cinematic=FParse::Param(FCommandLine::Get(),TEXT("FoldClean"));
        }
        if((Page==Screen::Results && Result>=5.1f) || Fn>=TapeRate*145 ||
           (FoldProof::StopAfter>0 && Fn>=FoldProof::StopAfter))
        {
            EndTape();FPlatformMisc::RequestExit(false); return;
        }
        FoldProof::CaptureIndex=Fn;
        Shot(FString::Printf(TEXT("film_%05d"),Fn));
        if(Fn%TapeRate==0 || Fn==0)
            FoldProof::Report(TEXT("Tape.txt"), FString::Printf(TEXT("frame=%d t=%.3f s=%.1f x=%.1f f=%d power=%.2f score=%d\n"),
               Fn,float(Fn)/TapeRate,Sim.R.Clock,Sim.R.X,Sim.R.Folds,Sim.R.Flight,Sim.R.Total()));
    }
    if(Proof==4)
    {
        if(Frames==1)FoldProof::Report(TEXT("Input.txt"),TEXT(""));
        auto* P=Cast<APlayerController>(Owner->GetController());
        if(!P || !P->PlayerInput){if(Frames>460)FPlatformMisc::RequestExit(false);return;}
        auto Key=[&](int At,const FKey& K)
        {
            if(Frames==At || Frames==At+3)
            {
                const bool Press=Frames==At;
                P->InputKey(FInputKeyEventArgs::CreateSimulated(K,Press?IE_Pressed:IE_Released,Press?1.f:0.f,1,FInputDeviceId::CreateFromInternalId(0),false,Owner->GetWorld()->GetGameViewport()->Viewport));
            }
            if(Frames==At+5)
            {
                FString State=FString::Printf(TEXT("%04d   %-25s  page=%d mode=%d lane=%d z=%.1f slide=%.2f dash=%.2f demo=%d x=%.1f sound=%d side=%d fold=%.2f flight=%.2f queued=%d\n"),
                    Frames,*K.ToString(),int(Page),User.Mode,Sim.R.Lane,Sim.R.Z,Sim.R.Slide,Sim.R.Dash,Demo,Sim.R.X,User.Sounds,Sim.R.Side,Sim.R.Fold,Sim.R.Flight,int(Sim.R.Summon));
                FFileHelper::SaveStringToFile(State,*(FPaths::ProjectDir()/TEXT("Dev/Shots/Input.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
                UE_LOG(LogTemp,Display,TEXT("FOLD INPUT %s"),*State);
            }
        };
        Input(P,1.f/60.f);
        Key(30,EKeys::D); Key(42,EKeys::A);Key(55,EKeys::Tab);Key(67,EKeys::Escape);
        Key(77,EKeys::O);Key(90,EKeys::S);Key(99,EKeys::A);Key(111,EKeys::Escape);
        Key(125,EKeys::C);Key(138,EKeys::SpaceBar);Key(155,EKeys::A);Key(168,EKeys::D);
        Key(182,EKeys::SpaceBar);Key(195,EKeys::S);Key(212,EKeys::LeftShift);
        Key(225,EKeys::P);Key(243,EKeys::P);Key(255,EKeys::R);Key(285,EKeys::P);
        Key(305,EKeys::M);Key(320,EKeys::V);Key(335,EKeys::SpaceBar);Key(347,EKeys::Escape);
        Key(363,EKeys::N);Key(379,EKeys::Gamepad_DPad_Right);Key(391,EKeys::Gamepad_DPad_Left);
        Key(403,EKeys::Gamepad_FaceButton_Bottom);Key(424,EKeys::Gamepad_FaceButton_Left);
        if(Frames==133)Shot(TEXT("Outfit"));
        if(Frames==233)Shot(TEXT("Pause"));
        if(Frames==352)Shot(TEXT("ConfirmExit"));
        if(Frames==440 || Frames==498)
        {
            Start(false);Intro=0;
            while(Sim.R.X<20900.f)Sim.Tick(Sim.Pilot(false,false));
        }
        if(Frames==449)Sim.R.Energy=100.f;
        Key(442,EKeys::E);Key(450,EKeys::F);Key(478,EKeys::D);
        if(Frames==482)Shot(TEXT("Summon"));
        Key(501,EKeys::W);
        if(Frames==532)
        {
            Start(false);Intro=0;
            int Guard=6000;
            while(Guard-->0)
            {
                const auto* A=Sim.Map.Next(Sim.R.X,Sim.R.Side);
                if(Sim.R.Side==1 && A && A->Kind==Cue::Turn && A->X-Sim.R.X<1950.f)break;
                Sim.Tick(Sim.Pilot(false,false));
            }
        }
        Key(535,EKeys::Q);Key(573,EKeys::P);Key(582,EKeys::M);
        Key(594,EKeys::J);Key(607,EKeys::Escape);
        Key(618,EKeys::Gamepad_Special_Left);Key(633,EKeys::Gamepad_FaceButton_Right);
        if(Frames==644)FPlatformMisc::RequestExit(false);
    }
    if(Proof==3)
    {
        const double Now=FPlatformTime::Seconds();
        if(Frames==30)Start(false);
        if(Frames==870)
        {
            while(Sim.R.Clock<38.f && !Sim.R.Done)Sim.Tick(Sim.Pilot(true,true));
            if(User.Mode!=4 && User.Mode!=5)Sim.R.Energy=100;
        }
        if(Frames>=100 && Frames!=871)
        {
            DrawTimes.Add(float(Now-LastSample)*1000.f);Benchmark+=float(Now-LastSample);
        }
        LastSample=Now;
        if(Frames==1600)
        {
            SummarizeBench();FPlatformMisc::RequestExit(false);
        }
    }
    if(Proof==6)
    {
        if(Frames<30 || FScreenshotRequest::IsScreenshotRequested() || ++ScreenCountdown<8)return;
        ScreenCountdown=0;
        if(ShotNo<4)
        {
            User.Mode=User.Outfit=ShotNo;Pad=(ShotNo==2);
            User.Feathers=560;Age=2.2f+.2f*ShotNo;
            Shot(FString::Printf(TEXT("look_%d"),ShotNo));
        }
        else if(ShotNo<14)
        {
            if(ShotNo==4){User.Mode=0;User.Outfit=0;Pad=false;Start(false);Intro=.31f;}
            constexpr float Points[]={420, 4800, 20780, 21910, 80140, 139500, 216500, 222000, 232000, 274000};
            float Target=Points[ShotNo-4],T=Sim.R.Clock;
            while(!Sim.R.Done && Sim.R.X<Target)Sim.Tick(Sim.Pilot(true,true));
            Age+=Sim.R.Clock-T;
            if(ShotNo>4) Intro=0;
            if(ShotNo>7) Cinematic=true;
            SmoothY=Sim.R.Y*.76f; SmoothZ=Sim.R.Z*(Sim.R.Flight>0?.78f:.43f);
            CameraFov=86.f+(Sim.R.Speed-1800.f)*.0045f;
            Shot(FString::Printf(TEXT("place_%02d"),ShotNo));
        }
        else if(ShotNo==14 || ShotNo==15)
        {
            if(ShotNo==14){Cinematic=false;User.Mode=1;Start(false);Intro=0;}
            int32 Cap=4000, Hits=Sim.R.Hits;
            while(!Sim.R.Done && Sim.R.Hits==Hits && Cap-->0) Sim.Tick({});
            if(Sim.R.Done){Finish();Result=PageAge=2.f;}
            Shot(ShotNo==14?TEXT("Reversal"):TEXT("Failure"));
        }
        else if(ShotNo==16)
        {
            User.Mode=0;User.Outfit=2;Start(true);Intro=0;Pad=true;
            while(Sim.R.X<47000.f && !Sim.R.Done)Sim.Tick(Sim.Pilot(true,true));
            SmoothY=Sim.R.Y*.76f;SmoothZ=Sim.R.Z*.78f;
            Shot(TEXT("Demonstration"));
        }
        else if(ShotNo==17){Act(Cmd::Pause);Act(Cmd::How);Shot(TEXT("PadHelp"));}
        else if(ShotNo==18){Act(Cmd::Back);Act(Cmd::Settings);Shot(TEXT("PadOptions"));}
        else if(ShotNo==19){Show(Screen::Home);Pad=false;Act(Cmd::Album);Shot(TEXT("Imprints"));}
        else if(ShotNo==20)
        {
            for(int I=0;I<6;++I)User.Impressions[I]=FFoldUser::Goals[I];
            User.Impressions[6]=2280; Shot(TEXT("Rewards"));
        }
        else if(ShotNo==21){Act(Cmd::Back);User.Outfit=4;Shot(TEXT("Jade"));}
        else if(ShotNo==22 || ShotNo==23)
        {
            if(ShotNo==22){User.Outfit=0;Start(false);Cinematic=false;Intro=0;}
            int32 Max=1800;
            while(Max-->0 && !Sim.R.Done && (ShotNo==22?Sim.R.Petal<=0.f:Sim.R.Blooms==0 || Sim.R.Bloom>.80f))
                Sim.Tick(Sim.Pilot(true,true));
            SmoothZ=Sim.R.Z*.43f;
            Shot(ShotNo==22?TEXT("GoldRing"):TEXT("Lotus"));
        }
        else FPlatformMisc::RequestExit(false);
        ++ShotNo;
    }
    if(Proof==10)
    {
        if(Frames<36 || FScreenshotRequest::IsScreenshotRequested())return;
        if(++ScreenCountdown<6)return;
        ScreenCountdown=0;
        if(ShotNo==0){User.Mode=5;Age=2.f;Shot(TEXT("Pair_Menu"));}
        else if(ShotNo==1){Show(Screen::How);Shot(TEXT("Pair_Guide"));}
        else if(ShotNo==2){Show(Screen::Home);Pad=true;Show(Screen::How);Shot(TEXT("Pair_PadGuide"));}
        else
        {
            if(ShotNo==3){Show(Screen::Home);Pad=false;Start(false);Intro=0;}
            const float Target[]={.76f,2.66f,3.08f,3.46f,4.98f,6.74f,8.14f,9.42f,9.91f,11.06f,
                11.48f,11.81f,12.05f,13.16f,17.84f,19.33f,21.53f,29.44f,33.86f,40.63f,
                45.05f,50.29f,57.03f,65.84f,69.45f,76.15f,79.72f,80.31f,83.0f};
            int N=ShotNo-3;
            if(N<int(UE_ARRAY_COUNT(Target)))
            {
                const float Clock=Sim.R.Time;
                while(!Sim.R.Done && Sim.R.Time<Target[N])
                {
                    Sim.Tick(Sim.Pilot(true,true));
                    if(Sim.R.Time>Target[N]-.175f)for(auto& E:Sim.Events)React(E);
                }
                Pad=N==14 || N==17;
                Age+=Sim.R.Time-Clock;
                CameraFov=87.5f;
                if(Sim.R.Done)
                {
                    Finish();PageAge=Result=1.38f;
                    const auto& P=Sim.Pair;
                    const bool Good=Sim.R.Won && Sim.R.Hits==0 && P.Index==48 && P.Sync==36 && Sim.R.Folds==7 && P.Fox[0].Clears==42 && P.Fox[1].Clears==42;
                    FoldProof::Report(TEXT("Tandem.txt"),FString::Printf(TEXT("duet=%s beats=%d left=%d right=%d pairs=%d folds=%d hearts=%d time=%.3f score=%d\n"),
                        Good?TEXT("PASS"):TEXT("FAIL"),P.Index,P.Fox[0].Clears,P.Fox[1].Clears,P.Sync,Sim.R.Folds,Sim.R.Hearts,Sim.R.Clock,Sim.R.Total()));
                }
                Shot(FString::Printf(TEXT("Pair_%02d"),N));
            }
            else if(N==int(UE_ARRAY_COUNT(Target))){PageAge=Result=3;Shot(TEXT("Pair_Win"));}
            else if(N==int(UE_ARRAY_COUNT(Target))+1)
            {
                Start(false,true);
                while(!Sim.R.Done && Sim.R.Time<4.04f)Sim.Tick({});
                Intro=0;Shot(TEXT("Pair_Miss"));
            }
            else if(N==int(UE_ARRAY_COUNT(Target))+2)
            {
                while(!Sim.R.Done && Sim.R.Time<45.f)Sim.Tick({});
                Finish();PageAge=Result=3;Shot(TEXT("Pair_Loss"));
            }
            else FPlatformMisc::RequestExit(false);
        }
        ++ShotNo;
    }
    if(Proof==11)
    {
        auto* P=Cast<APlayerController>(Owner->GetController());
        if(!P || !P->PlayerInput){if(Frames>250)FPlatformMisc::RequestExit(false);return;}
        auto Key=[&](int32 At,const FKey& K)
        {
            if(Frames==At || Frames==At+2)
            {
                bool Press=Frames==At;
                P->InputKey(FInputKeyEventArgs::CreateSimulated(K,Press?IE_Pressed:IE_Released,Press?1.f:0.f,1,
                    FInputDeviceId::CreateFromInternalId(0),false,Owner->GetWorld()->GetGameViewport()->Viewport));
            }
        };
        Input(P,1.f/60.f);
        if(Frames==23){Extra.Reset();Ranked=true;}
        auto Check=[this](bool OK,const TCHAR* Name)
        {
            Ranked=Ranked && OK;
            Extra+=FString::Printf(TEXT("%s=%s "),Name,OK?TEXT("PASS"):TEXT("FAIL"));
        };
        Key(30,EKeys::Six);Key(39,EKeys::SpaceBar);
        Key(57,EKeys::W);Key(57,EKeys::Down);
        if(Frames==61)
        {
            Check(User.Mode==5 && Page==Screen::Run,TEXT("six"));
            Check(Sim.Pair.Fox[0].Z>1.f && Sim.Pair.Fox[1].Slide>0.f,TEXT("keyboard"));
        }
        Key(74,EKeys::R);
        Key(83,EKeys::Gamepad_DPad_Down);Key(83,EKeys::Gamepad_FaceButton_Top);
        if(Frames==87)
        {
            Check(Pad && Sim.Pair.Fox[1].Z>1.f && Sim.Pair.Fox[0].Slide>0.f,TEXT("gamepad"));
            Shot(TEXT("Pair_TwoInputs"));
        }
        Key(103,EKeys::P);Key(110,EKeys::M);
        Key(122,EKeys::Five);Key(132,EKeys::SpaceBar);
        if(Frames==140)
        {
            Check(User.Mode==4 && Page==Screen::Run,TEXT("five"));
            for(int I=0;I<800 && Sim.PearlETA()>.41f;++I)Sim.Tick({});
        }
        Key(142,EKeys::F);
        if(Frames==148){Check(Sim.R.Mirror>0.f,TEXT("parry"));Shot(TEXT("Wyrm_Input"));}
        if(Frames==174)Check(Sim.R.Returned==1 && Sim.R.Riposte>0.f,TEXT("phoenix"));
        Key(187,EKeys::R);
        if(Frames==194)
        {
            for(int I=0;I<800 && Sim.PearlETA()>.405f;++I)Sim.Tick({});
        }
        Key(196,EKeys::Gamepad_FaceButton_Top);
        if(Frames==200){Check(Sim.R.Mirror>0.f && Pad,TEXT("pad_parry"));Shot(TEXT("Wyrm_Pad"));}
        if(Frames==231)
        {
            Check(Sim.R.Returned==1,TEXT("pad_phoenix"));
            Extra+=Ranked?TEXT("status=PASS\n"):TEXT("status=FAIL\n");
            FoldProof::Report(TEXT("DoubleInput.txt"),Extra);
            FPlatformMisc::RequestExit(false);
        }
    }
    if(Proof==8)
    {
        if(Frames<35 || FScreenshotRequest::IsScreenshotRequested())return;
        if(++ScreenCountdown<6)return;
        ScreenCountdown=0;
        if(ShotNo==0){User.Mode=4;Age=1.8f;Shot(TEXT("Wyrm_Menu"));}
        else if(ShotNo==1){Show(Screen::How);Shot(TEXT("Wyrm_Guide"));}
        else if(ShotNo==2){Show(Screen::Home);User.Best[4].Win=1;User.Outfit=5;Shot(TEXT("Wyrm_Crown"));}
        else
        {
            if(ShotNo==3){User.Outfit=0;Start(false);Intro=0;}
            const float Target[]={1.5f,2.65f,3.47f,3.83f,4.07f,4.32f,4.475f,4.72f,5.04f,
                                  9.9f,13.82f,15.07f,22.58f,29.1f,30.35f,34.61f,41.99f,
                                  49.66f,50.82f,51.69f,52.13f,53.25f,56.88f,63.53f,70.86f,77.f};
            int N=ShotNo-3;
            if(N<int(UE_ARRAY_COUNT(Target)))
            {
                const float Shutter=Sim.R.Clock;
                while(!Sim.R.Done && Sim.R.Clock<Target[N])
                {
                    Sim.Tick(Sim.Pilot(true,true));
                    if(Sim.R.Clock>Target[N]-.09f)for(auto& E:Sim.Events)React(E);
                }
                Age+=Sim.R.Clock-Shutter;
                SmoothY=Sim.R.Y*.76f;SmoothZ=Sim.R.Z*(Sim.R.Flight>0?.78f:.43f);
                CameraFov=86.f+(Sim.R.Speed-1800.f)*.0045f;
                if(Sim.R.Done){Finish();PageAge=Result=1.35f;}
                Shot(FString::Printf(TEXT("Wyrm_%02d"),N));
            }
            else if(N==int(UE_ARRAY_COUNT(Target))){PageAge=Result=3;Shot(TEXT("Wyrm_Win"));}
            else if(N==int(UE_ARRAY_COUNT(Target))+1)
            {
                Start(false,true);
                for(int32 I=0;I<24000 && !Sim.R.Done;++I)
                {
                    auto In=Sim.Pilot(true,true);In.Fly=false;Sim.Tick(In);
                }
                Finish();PageAge=Result=3;Shot(TEXT("Wyrm_Loss"));
            }
            else FPlatformMisc::RequestExit(false);
        }
        ++ShotNo;
    }
    if(Proof==9)
    {
        if(Frames==18) CheckLegacy();
        if(Frames==25) FPlatformMisc::RequestExit(false);
    }
    if(Proof==7)
    {
        if(Frames==25)CheckJourneys();
        if(Frames==30)Shot(TEXT("Voyager"));
        if(Frames==38){Act(Cmd::Album);Shot(TEXT("MasterAlbum"));}
        if(Frames==48)
        {
            Act(Cmd::Back);User.Mode=0;SafeIO=true;Start(false);SafeIO=false;Intro=0;
            while(Sim.R.X<37000.f)Sim.Tick(Sim.Pilot(false,false));
            Sim.R.Clock+=.77f;
        }
        if(Frames==54)Shot(TEXT("RaceEcho"));
        if(Frames==66)FPlatformMisc::RequestExit(false);
    }
    if(Proof==5)
    {
        if(Frames==24)CheckSave();
        if(Frames==30)Shot(TEXT("AfterLoad"));
        if(Frames==38)FPlatformMisc::RequestExit(false);
    }
}
void FFoldPlay::EndTape()
{
    if(FoldProof::CaptureHandle.IsValid())
    {
        UGameViewportClient::OnScreenshotCaptured().Remove(FoldProof::CaptureHandle);
        FoldProof::CaptureHandle.Reset();
    }
    Sound.FramesToWrite=0;
    const TArrayView<const uint8> FXBytes(reinterpret_cast<const uint8*>(Sound.PrintedFX.GetData()),Sound.PrintedFX.Num()*2);
    const bool Saved=FFileHelper::SaveArrayToFile(Sound.PrintedWave,*FoldProof::ShotPath(TEXT("Film.s16le"))) &&
        FFileHelper::SaveArrayToFile(FXBytes,*FoldProof::ShotPath(TEXT("Effects.s16le")));
    const FString Stats=FString::Printf(TEXT("%d %d %d %d %d %d %d %.3f %d\n"),
        Frames-30,TapeRate,Sound.PrintedWave.Num(),int(Saved),Sim.R.Hits,Sim.R.Folds,Sim.R.Flights,Sim.R.Clock,Sim.R.Total());
    FoldProof::Report(TEXT("Film.txt"),Stats);
}
void FFoldPlay::SummarizeBench()
{
    DrawTimes.Sort();
    const int32 N=DrawTimes.Num();
    const float Rate=N/FMath::Max(.001f,Benchmark);
    int32 Slow=0;for(float Value:DrawTimes) if(Value>33.334f)Slow++;
    const FString Stats=FString::Printf(TEXT("frames=%d seconds=%.5f fps=%.2f median_ms=%.3f p95_ms=%.3f p99_ms=%.3f maximum_ms=%.3f over33=%d last_frame_triangles=%d\n"),
        N,Benchmark,Rate,DrawTimes[N/2],DrawTimes[N*95/100],DrawTimes[N*99/100],DrawTimes.Last(),Slow,Mesh.Count());
    FoldProof::Report(TEXT("Performance.txt"),Stats);
    UE_LOG(LogTemp,Display,TEXT("FOLD BENCH %s"),*Stats);
}
void FFoldPlay::CheckSave()
{
    // Always isolated from a real save, including the staged executable.
    SafeIO=true;
    User=FFoldUser{}; User.Day=DayKey; User.Volume=4; User.Sounds=7;
    Start(false);
    for(int32 I=0; I<26000 && !Sim.R.Done; ++I)
    {
        Sim.Tick(Sim.Pilot(true,true));FrameGhost(FoldSim::Step);
    }
    Bank();
    const int32 Score=Sim.R.Total(), Collected=Sim.R.Birds, Samples=Replay.Num(), Cleared=Sim.R.Won;
    const float FinishTime=Sim.R.Clock;
    Act(Cmd::Wear);
    Save();
    User=FFoldUser{};
    Load();
    Start(false);
    const int32 Loaded=Ghost.Num();
    const bool Good=Cleared && Score>0 && User.Best[0].Score==Score && User.Best[0].Time==FinishTime &&
        User.Best[0].Win==1 && User.SealCount()>=3 && User.Volume==4 && User.Sounds==7 && User.Feathers==Collected && User.Outfit==1 &&
        Samples>3 && Loaded==Samples && !Dirty;
    bool AudioGood=Sound.Title.Num()>100000 && Sound.Song.Num()>100000 && Sound.DragonSong.Num()>100000 && Sound.DuetSong.Num()>100000;
    int32 SoundCount=0;
    for(const auto& Clip:Sound.Clips)SoundCount+=Clip.Num()>100;
    AudioGood&=SoundCount==int32(EFx::Count);
    const FString Stats=FString::Printf(TEXT("records=%s audio=%s score=%d time=%.2f birds=%d skins=%d worn=%d saved=%d replayed=%d effects=%d theme_samples=%d run_samples=%d dragon_samples=%d duet_samples=%d\n"),
        Good?TEXT("PASS"):TEXT("FAIL"),AudioGood?TEXT("PASS"):TEXT("FAIL"),User.Best[0].Score,User.Best[0].Time,
        User.Feathers,MaxLook()+1,User.Outfit,Samples,Loaded,SoundCount,Sound.Title.Num(),Sound.Song.Num(),Sound.DragonSong.Num(),Sound.DuetSong.Num());
    FoldProof::Report(TEXT("Persistence.txt"),Stats);
    SafeIO=false;
    UE_LOG(LogTemp,Display,TEXT("FOLD DATA %s"),*Stats);
}

void FFoldPlay::CheckJourneys()
{
    // A new ledger under Dev/Shots/TestOnly, populated solely by this test.
    SafeIO=true;
    User=FFoldUser{};User.Day=DayKey;User.Sounds=3;User.Volume=6;
    FString Details;
    bool Pass=true;
    int32 TotalBirds=0,TotalGhosts=0;
    for(int32 ModeIndex=0;ModeIndex<6;++ModeIndex)
    {
        Show(Screen::Home);
        User.Mode=ModeIndex;
        Start(false);
        for(int32 I=0;I<35000 && !Sim.R.Done && (ModeIndex!=2 || Sim.R.X<320000.f);++I)
        {
            Sim.Tick(Sim.Pilot(true,true));FrameGhost(FoldSim::Step);
        }
        const auto Run=Sim.R;
        const int32 Samples=Replay.Num();
        const int32 PlayedSeed=RunSeed;
        TotalBirds+=Run.Birds;
        Bank();Bank(); // a menu transition followed by EndPlay must bank only once
        User=FFoldUser{};
        Load();
        const int32 Achievements=User.SealCount();
        const bool DataOK=User.Trips==ModeIndex+1 && User.Mode==ModeIndex && User.Feathers==TotalBirds &&
            User.Best[ModeIndex].Score==Run.Total() && User.Sounds==3 && User.Volume==6 &&
            (ModeIndex==2?Run.X>=320000.f:User.Best[ModeIndex].Win==1 && Run.Won) && !Run.Hits;
        Start(false,true);
        bool Echo=RunSeed==PlayedSeed && ((ModeIndex==2 || ModeIndex==5) ? Ghost.Num()==0 : Ghost.Num()==Samples && Samples>0);
        if(ModeIndex==3)Echo=Echo && RunSeed==DayKey;
        TotalGhosts+=Ghost.Num();
        Pass=Pass && DataOK && Echo;
        Details+=FString::Printf(TEXT("mode=%d ok=%d echo=%d marks=%d flowers=%d gold_routes=%d trios=%d score=%d birds=%d keys=%d\n"),
            ModeIndex,int(DataOK),int(Echo),Achievements,Run.Blooms,Run.GoldRoutes,Run.Triads,Run.Total(),Run.Birds,Samples);
    }
    Show(Screen::Home); User.Outfit=MaxLook();Dirty=true;Save();
    const int32 Before=User.Trips;
    Start(true);
    for(int32 I=0;I<1250;++I)Sim.Tick(Sim.Pilot(true,true));
    Act(Cmd::Home);Act(Cmd::Album);Bank();Act(Cmd::Back);
    User=FFoldUser{};Load();
    const bool Kept=User.Trips==Before && User.Feathers==TotalBirds && User.SealCount()==8 && User.Outfit==4 && CanWear(5);
    Act(Cmd::Wear);Save(); User=FFoldUser{};Load();
    Pass=Pass && User.Outfit==5;
    Pass=Pass && Kept && TotalGhosts>0;
    Details+=FString::Printf(TEXT("status=%s records=%d seals=%d/8 outfit=%d total_birds=%d ghost_samples=%d demo_isolated=%d\n"),
        Pass?TEXT("PASS"):TEXT("FAIL"),User.Trips,User.SealCount(),User.Outfit,User.Feathers,TotalGhosts,int(Kept));
    FoldProof::Report(TEXT("Journeys.txt"),Details);
    SafeIO=false;
    Show(Screen::Home);
}

void FFoldPlay::CheckLegacy()
{
    // Synthetic data only. Proof redirects both the main file and its backup.
    SafeIO=true;
    const FString Main=Path(TEXT("tidebook.sav")), Backup=Path(TEXT("tidebook.bak"));
    IFileManager::Get().MakeDirectory(*Path(TEXT("")),true);
    TArray<uint8> Old;
    auto Add=[&Old](int32 V){Old.Append(reinterpret_cast<const uint8*>(&V),4);};
    for(int32 V:{7,519,3,1,20261226,4,9,1,0,1,0,1})Add(V);
    for(int32 I=0;I<4;++I)
    {
        Add(43319+I);Add(2182+I);Add(2+I);
        const float Seconds=74.25f+I;Old.Append(reinterpret_cast<const uint8*>(&Seconds),4);
    }
    for(int32 V:{24,1,3,2,1,136,1,2953,0})Add(V);
    const bool Written=Old.Num()==148 && FFileHelper::SaveArrayToFile(Old,*Main);
    Load();
    const bool Migrate=Written && User.Format==9 && !ReadOnlySave && Dirty && User.Mode==1 &&
        User.Outfit==3 && User.Feathers==519 && User.Trips==24 && User.Best[3].Score==43322 &&
        User.Best[2].Time==76.25f && User.Best[4].Win==0 && User.Impressions[6]==2953 && User.Sounds==9;
    Save();
    TArray<uint8> Fallback;
    bool Backed=FFileHelper::LoadFileToArray(Fallback,*Backup) && Fallback==Old;
    User=FFoldUser{};Load();
    bool Upgraded=!Dirty && User.Feathers==519 && User.Best[1].Score==43320 && User.Outfit==3;
    TArray<uint8> Bad;Bad.AddZeroed(13);
    FFileHelper::SaveArrayToFile(Bad,*Main);
    User=FFoldUser{};Load();
    const bool Restored=Dirty && !ReadOnlySave && User.Feathers==519 && User.Trips==24 && User.Outfit==3;
    Save();
    TArray<uint8> Previous;
    Previous.Append(Old.GetData(),112);Previous.AddZeroed(16);Previous.Append(Old.GetData()+112,36);
    Previous[0]=8;
    FFileHelper::SaveArrayToFile(Previous,*Main);User=FFoldUser{};Load();
    const bool Version8=User.Format==9 && User.Feathers==519 && User.Impressions[6]==2953 && User.Best[5].Win==0 && !ReadOnlySave;
    TArray<uint8> Future;Future.AddZeroed(200);Future[0]=10;
    FFileHelper::SaveArrayToFile(Future,*Main);
    User=FFoldUser{};Load();Dirty=true;Save();
    TArray<uint8> Check;
    const bool Preserved=ReadOnlySave && FFileHelper::LoadFileToArray(Check,*Main) && Future==Check;
    const FString Stats=FString::Printf(TEXT("v7_migrated=%d backup=%d v9_load=%d torn_recovery=%d future_untouched=%d v8_migrated=%d status=%s\n"),
           int(Migrate),int(Backed),int(Upgraded),int(Restored),int(Preserved),int(Version8),
           Version8 && Migrate && Backed && Upgraded && Restored && Preserved?TEXT("PASS"):TEXT("FAIL"));
    FoldProof::Report(TEXT("Legacy.txt"),Stats);
    SafeIO=false;
}
