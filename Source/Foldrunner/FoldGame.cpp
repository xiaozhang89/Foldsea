#include "FoldGame.h"
#include "FoldPlay.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Misc/CommandLine.h"

AFoldMode::AFoldMode()
{
    DefaultPawnClass=AFoldPlayer::StaticClass();
    HUDClass=AFoldHUD::StaticClass();
    bStartPlayersAsSpectators=false;
    bPauseable=true;
}
void AFoldMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    GetWorld()->SpawnActor<APlayerStart>(FVector::ZeroVector,FRotator::ZeroRotator);
}
AFoldPlayer::AFoldPlayer()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    Paper=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("CloudPrint"));
    SetRootComponent(Paper);
    Paper->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Paper->SetGenerateOverlapEvents(false);
    Paper->SetCanEverAffectNavigation(false);
    Paper->SetCastShadow(false);
    Paper->bUseAsOccluder=false;
    Paper->bUseAsyncCooking=true;
    bReplicates=false;
    bUseControllerRotationYaw=false;
    bUseControllerRotationPitch=false;
    bUseControllerRotationRoll=false;
}
void AFoldPlayer::BeginPlay()
{
    Super::BeginPlay();
    SetActorLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
    UMaterialInterface* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ink/M_Pigment.M_Pigment"));
    if(!Ink) UE_LOG(LogTemp,Error,TEXT("FOLD pigment could not be loaded"));
    Paper->SetMaterial(0,Ink);
    if(UGameViewportClient* VP=GetWorld()->GetGameViewport())
    {
        VP->EngineShowFlags.SetTonemapper(false);
        VP->EngineShowFlags.SetMotionBlur(false);
        VP->EngineShowFlags.SetBloom(false);
        VP->EngineShowFlags.SetEyeAdaptation(false);
    }
    Play=MakeShared<FFoldPlay>();
    Play->SoundOn=!FParse::Param(FCommandLine::Get(),TEXT("nosound"));
    Play->Begin(this);
    if(Play->Proof==2 || Play->Proof==5)
    {
        Play->Sound.Load();
    }
    else if(Play->SoundOn)
    {
        Stream=NewObject<USoundWaveProcedural>(this);
        Stream->SetSampleRate(48000);
        Stream->NumChannels=2;
        Stream->Duration=INDEFINITELY_LOOPING_DURATION;
        Stream->bLooping=false;
        Stream->bProcedural=true;
        Stream->SoundGroup=SOUNDGROUP_Music;
        Play->Sound.Load();
        Play->Sound.Send(Stream,false,false,0);
        Speaker=UGameplayStatics::SpawnSound2D(this,Stream,1.f,1.f,0.f,nullptr,false,false);
    }
    Play->DrawScene(0.f);
    UE_LOG(LogTemp,Display,TEXT("FOLD READY vertex count %d, material %s"),Play->Mesh.Section.ProcVertexBuffer.Num(),*GetNameSafe(Ink));
}
void AFoldPlayer::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Play) return;
    Play->Advance(Dt);
}
void AFoldPlayer::CalcCamera(float Dt,FMinimalViewInfo& Out)
{
    if(!Play){Super::CalcCamera(Dt,Out);return;}
    Out=Play->View;
    // The artwork and HUD share a 16:9 safe area. Preserve the whole
    // horizontal composition on a narrower display, including both
    // couriers when the window is resized while playing.
    if(const UGameViewportClient* Client=GetWorld()->GetGameViewport())
    {
        if(Client->Viewport)
        {
            const FIntPoint Size=Client->Viewport->GetSizeXY();
            if(Size.X>0 && Size.X*9<Size.Y*16)
                Out.AspectRatioAxisConstraint=EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV;
        }
    }
}
void AFoldPlayer::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Play)
    {
        if(Play->Page!=EFoldScreen::Home) Play->Bank();
        Play->Save();
    }
    if(Speaker) Speaker->Stop();
    Play.Reset();
    Super::EndPlay(Reason);
}