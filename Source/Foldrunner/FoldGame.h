#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "FoldGame.generated.h"

class UProceduralMeshComponent;
class USoundWaveProcedural;
class UAudioComponent;
struct FFoldPlay;
namespace Print { struct FFontBook; }

UCLASS()
class AFoldMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFoldMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
};

UCLASS()
class AFoldPlayer : public APawn
{
    GENERATED_BODY()
public:
    AFoldPlayer();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& View) override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Paper;
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> Stream;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Speaker;
    TSharedPtr<FFoldPlay> Play;
};

UCLASS()
class AFoldHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    TSharedPtr<Print::FFontBook> Lettering;
};