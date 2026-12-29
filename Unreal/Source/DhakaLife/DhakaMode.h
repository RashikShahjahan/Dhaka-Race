#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundWaveProcedural.h"
#include "RequestBudget.h"
#include "DhakaMode.generated.h"

class FDhakaStage;
class FDhakaServer;
class ADhakaController;
namespace Dhaka
{
namespace Wire { struct Channel; struct Reader; }
struct Overlay;
struct WalkSession;
class Soundscape;
}

// Public street presentation only. The recipient's pose comes first.
USTRUCT()
struct FDhakaWalker
{
    GENERATED_BODY()
    UPROPERTY()
    int32 Session = 0;
    UPROPERTY()
    FString Name;
    UPROPERTY()
    FVector2f Position = FVector2f::ZeroVector;
    UPROPERTY()
    FVector2f Velocity = FVector2f::ZeroVector;
    UPROPERTY()
    float Heading = 0;
    UPROPERTY()
    uint8 Design = 0;
    UPROPERTY()
    uint8 Dye = 0;
    UPROPERTY()
    uint8 Hair = 0;
    UPROPERTY()
    uint8 Wave = 0;
    UPROPERTY()
    bool Walking = false;
    UPROPERTY()
    uint8 Ride = 0;
    UPROPERTY()
    uint8 Seat = 0;
};

USTRUCT()
struct FDhakaKey
{
    GENERATED_BODY()
    UPROPERTY()
    int32 Number = 0;
    UPROPERTY()
    FString Name;
    UPROPERTY()
    bool Decorate = false;
};

USTRUCT()
struct FDhakaOffer
{
    GENERATED_BODY()
    UPROPERTY()
    int32 Item = -1;
    UPROPERTY()
    int32 Cash = 0;
    UPROPERTY()
    bool Confirmed = false;
};

USTRUCT()
struct FDhakaPocket
{
    GENERATED_BODY()
    UPROPERTY()
    FVector2f Platform = FVector2f::ZeroVector;
    UPROPERTY()
    uint8 Nearest = 0;
    UPROPERTY()
    uint8 Stop = 0;
    UPROPERTY()
    uint8 Car = 0;
    UPROPERTY()
    uint8 Cycle = 0;
    UPROPERTY()
    uint8 Bus = 0;
    UPROPERTY()
    int32 Fare = 0;
    UPROPERTY()
    int32 Hire = 0;
    UPROPERTY()
    uint8 FreeSeats = 0;
    UPROPERTY()
    uint8 Residents = 0;
    UPROPERTY()
    int32 Seconds = 0;
    UPROPERTY()
    int32 Driver = 0;
    UPROPERTY()
    int32 Passenger = 0;
    UPROPERTY()
    uint8 Destination = 0;
    UPROPERTY()
    int32 Remaining = 0;
    UPROPERTY()
    bool Mine = false;
    UPROPERTY()
    bool Claimed = false;
    UPROPERTY()
    bool Moving = false;
    UPROPERTY()
    bool Arrived = false;
    UPROPERTY()
    int32 Savings = 0;
    UPROPERTY()
    TArray<int32> Bag;
    UPROPERTY()
    TArray<uint8> Stock;
    UPROPERTY()
    int32 Partner = 0;
    UPROPERTY()
    int64 Revision = 0;
    UPROPERTY()
    int64 Expires = 0;
    UPROPERTY()
    FDhakaOffer Yours;
    UPROPERTY()
    FDhakaOffer Theirs;
    UPROPERTY()
    int32 Funds = 0;
    UPROPERTY()
    uint8 Teas = 0;
    UPROPERTY()
    uint8 Cups = 0;
    UPROPERTY()
    uint8 Energy = 0;
    UPROPERTY()
    bool VoiceEnabled = false;
    UPROPERTY()
    int64 RestUntil = 0;
    UPROPERTY()
    uint8 Room = 0;
    UPROPERTY()
    uint8 Decor = 0;
    UPROPERTY()
    uint16 AccessBits = 0;
    UPROPERTY()
    int32 Days = 0;
    UPROPERTY()
    int32 Daily = 0;
    UPROPERTY()
    int32 Due = 0;
    UPROPERTY()
    uint8 Pantry = 0;
    UPROPERTY()
    TArray<FDhakaKey> Keys;
};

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
    void Authenticate(ADhakaController* Controller, const FString& Ticket, bool Walking);
    Dhaka::WalkSession* WalkerFor(ADhakaController* Controller);
    void PhoneAction(ADhakaController* Controller, const FString& Text);
    void RelayVoice(ADhakaController* Controller, const TArray<uint8>& Frame);
    void MarketAction(ADhakaController* Controller, uint8 Action, int32 Target, int32 Item, int32 Amount, int64 Revision, FGuid Request);
    void RideAction(ADhakaController* Controller, uint8 Action, uint8 Destination, int32 Quote, FGuid Request);
    void HomeAction(ADhakaController* Controller, uint8 Action, uint8 Unit, int32 Target);
    void BuyTea(ADhakaController* Controller, const FGuid& Request);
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
    Dhaka::RequestBudget Actions{10}, Movement{32}, Speech{25};
    // The native connection belongs only to a standalone local controller.
    // Unreal network sessions keep using the regular replicated RPCs.
    TSharedPtr<Dhaka::Wire::Channel> Native;
    FString NativeStatus;
    int NativeSocket = -1;
    bool NativeConnected = false, NativeJoined = false;
    double NativeDeadline = 0;
    void StartNative(const FString& Address);
    bool TickNative();
    bool ReceiveNative(Dhaka::Wire::Reader& Message);
    void CloseNative();
    void FailNative(const TCHAR* Reason);
    TSharedPtr<class FDhakaVoice> Proximity;
    void EnableVoice(bool Enabled);
    void TickVoice(bool AllowMic);
    UFUNCTION(Server, Unreliable)
    void ServerVoice(const TArray<uint8>& Frame);
    UFUNCTION(Client, Unreliable)
    void ClientVoice(int32 Speaker, float Gain, const TArray<uint8>& Frame);
    UFUNCTION(Server, Reliable)
    void ServerPhone(const FString& Text);
    UFUNCTION(Client, Reliable)
    void ClientPhone(const TArray<FString>& Lines);
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UFUNCTION(Client, Reliable)
    void ClientJoinedCity(const FString& Instance, int64 CompletedTick);
    UFUNCTION(Client, Reliable)
    void ClientRequestTicket();
    UFUNCTION(Server, Reliable)
    void ServerRedeemTicket(const FString& Ticket, bool Walking);
    UFUNCTION(Client, Reliable)
    void ClientCharacter(const FString& Id, const FString& Name, const FString& Home, int32 Design, int32 Funds,
                         const TArray<FString>& Bag);
    UFUNCTION(Server, Reliable)
    void ServerBuyTea(FGuid Request);
    UFUNCTION(Server, Reliable)
    void ServerMarket(uint8 Action, int32 Target, int32 Item, int32 Amount, int64 Revision, FGuid Request);
    UFUNCTION(Client, Reliable)
    void ClientReceipts(const TArray<FString>& Lines);
    TArray<FString> Receipts;
    UFUNCTION(Server, Reliable)
    void ServerRide(uint8 Action, uint8 Destination, int32 Quote, FGuid Request);
    UFUNCTION(Server, Reliable)
    void ServerHome(uint8 Action, uint8 Unit, int32 Target);
    UFUNCTION(Client, Reliable)
    void ClientTeaReceipt(FGuid Request, const FString& Receipt, const FString& Item, int32 Price, int32 Balance, int64 Tick);
    UFUNCTION(Server, Unreliable)
    void ServerWalk(int64 Sequence, uint16 PreviousTwo, uint16 Previous, uint16 Current);
    UFUNCTION(Server, Reliable)
    void ServerRest();
    UFUNCTION(Server, Reliable)
    void ServerGreet(int32 Resident);
    UFUNCTION(Client, Reliable)
    void ClientNotice(const FString& Message);
    UFUNCTION(Server, Reliable)
    void ServerDress(uint8 Design, uint8 Dye, uint8 Hair);
    UFUNCTION(Client, Unreliable)
    void ClientStreet(int64 TickNumber, int64 Acknowledged, const TArray<FDhakaWalker>& Players,
                      FDhakaPocket Pocket);
    UFUNCTION(Client, Unreliable)
    void ClientEnvironment(int64 TickNumber, int32 Offset, int32 Size, const TArray<uint8>& Part);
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
