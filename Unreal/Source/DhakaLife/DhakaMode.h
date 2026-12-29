#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundWaveProcedural.h"
#include "DhakaMode.generated.h"

class FDhakaStage;
class FDhakaServer;
namespace Dhaka
{
struct Overlay;
class Soundscape;
}

UCLASS()
class UDhakaSoundscapeWave : public USoundWaveProcedural
{
    GENERATED_BODY()
  public:
    TSharedPtr<Dhaka::Soundscape, ESPMode::ThreadSafe> Mixer;
    virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;
};

UCLASS()
class UDhakaMusicWave : public USoundWaveProcedural
{
    GENERATED_BODY()
  public:
    TArray<uint8> PCM;
    int32 Cursor = 0;
    virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;
};

UCLASS()
class ADhakaMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ADhakaMode();
};

UCLASS()
class ADhakaServerMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ADhakaServerMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

  private:
    TSharedPtr<FDhakaServer> Server;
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
    UFUNCTION(Client, Reliable)
    void ClientJoinedCity(const FString& Instance, int64 CompletedTick);
    TSharedPtr<FDhakaStage> Stage;
};

UCLASS()
class ADhakaHud : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
    void DrawLabel(const FString& Text, const FLinearColor& Tint, const Dhaka::Overlay& Label);
};
