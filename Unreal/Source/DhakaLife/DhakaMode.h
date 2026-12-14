#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "DhakaMode.generated.h"

class FDhakaStage;

UCLASS()
class ADhakaMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ADhakaMode();
};

UCLASS()
class ADhakaController : public APlayerController
{
    GENERATED_BODY()
  public:
    ADhakaController();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    TSharedPtr<FDhakaStage> Stage;
};

UCLASS()
class ADhakaHud : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
};
