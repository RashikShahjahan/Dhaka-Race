#include "DhakaMode.h"
#include "OnlineStore.h"
#include "Banasree.h"
#include "GameFramework/GameSession.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"
#include <stdexcept>

DEFINE_LOG_CATEGORY_STATIC(LogDhakaServer, Log, All);

// One per authoritative world. The roster borrows PlayerState objects, so
// destroy the connections before releasing their simulation.
class FDhakaServer
{
  public:
    Dhaka::CitySimulation City;
    TMap<AController*, TUniquePtr<Dhaka::PlayerState>> Connections;
    Dhaka::ServerClock Clock;
    TUniquePtr<Dhaka::OnlineStore> Store;
    TSet<AController*> Pending;
    TMap<AController*, Dhaka::string> Characters;
    TMap<AController*, TUniquePtr<Dhaka::WalkSession>> Walkers;
    FString Instance = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    FString WorldId = TEXT("dhaka");
    FString Build = FApp::GetBuildVersion();
    FString StatusPath;
    int32 Port = 0;
    int32 Joins = 0, Leaves = 0;
    int64 LastReport = 0;
    bool Stopping = false, Failed = false;

    void Fail(const std::exception& Error)
    {
        Failed = Stopping = true;
        UE_LOG(LogDhakaServer, Error, TEXT("Durable world stopped: %s"), UTF8_TO_TCHAR(Error.what()));
        FPlatformMisc::RequestExitWithStatus(false, 1);
    }

    void Start(UWorld& World)
    {
        if (World.GetNetMode() != NM_DedicatedServer || !World.GetNetDriver() ||
            World.GetGameViewport() || World.GetGameInstance()->GetNumLocalPlayers() ||
            FApp::CanEverRender() || FApp::CanEverRenderAudio())
            throw std::runtime_error("Expected a headless dedicated world with a listening net driver");

        Port = World.URL.Port;
        FParse::Value(FCommandLine::Get(), TEXT("DhakaWorld="), WorldId);
        FParse::Value(FCommandLine::Get(), TEXT("DhakaBuild="), Build);
        const FString Directory = FPaths::ProjectSavedDir() / TEXT("Server");
        if (!IFileManager::Get().MakeDirectory(*Directory, true))
            throw std::runtime_error("Cannot create server status directory");
        StatusPath = Directory / FString::Printf(TEXT("%d.json"), Port);
        const FString Data = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Runtime/Dhaka.dhk"));
#if !UE_BUILD_SHIPPING
        // Only shorten the wait to the first midnight. Use the regular
        // journey warm-up, fixed clock and daily transition throughout.
        if (FParse::Param(FCommandLine::Get(), TEXT("DhakaMidnightTest")))
            City.sim.clock = 1439;
#endif
        if (FParse::Param(FCommandLine::Get(), TEXT("DhakaDurable")))
            Store = MakeUnique<Dhaka::OnlineStore>(City, Clock, TCHAR_TO_UTF8(*WorldId), TCHAR_TO_UTF8(*Data));
        else
            City.start(TCHAR_TO_UTF8(*Data));
        UE_LOG(LogDhakaServer, Display, TEXT("Started world %s instance %s on %s, %d residents"),
               *WorldId, *Instance, *World.GetNetDriver()->LowLevelGetNetworkNumber(), int32(City.population.people.size()));
        Report(TEXT("running"));
    }

    void Report(const TCHAR* State)
    {
        TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
        Json->SetStringField(TEXT("state"), State);
        Json->SetStringField(TEXT("world"), WorldId);
        Json->SetBoolField(TEXT("durable"), Store.IsValid());
        Json->SetStringField(TEXT("instance"), Instance);
        Json->SetStringField(TEXT("build"), Build);
        Json->SetStringField(TEXT("engine"), FApp::GetBuildVersion());
        Json->SetNumberField(TEXT("port"), Port);
        Json->SetNumberField(TEXT("pid"), FPlatformProcess::GetCurrentProcessId());
        Json->SetNumberField(TEXT("connected"), Stopping ? 0 : City.roster().size());
        Json->SetNumberField(TEXT("joins"), Joins);
        Json->SetNumberField(TEXT("leaves"), Leaves);
        Json->SetNumberField(TEXT("tick_hz"), Dhaka::ServerClock::Rate);
        Json->SetNumberField(TEXT("tick"), Clock.completed);
        Json->SetNumberField(TEXT("minute"), City.sim.clock);
        Json->SetNumberField(TEXT("fraction"), City.sim.fraction);
        Json->SetNumberField(TEXT("rollovers"), City.completedDays);
        Json->SetNumberField(TEXT("schedule_minute"), City.population.scheduleMinute);
        Json->SetNumberField(TEXT("residents"), City.population.people.size());
        // Sample real daily schedule fields, independently of the city clock.
        uint32 Schedule = 0;
        for (const auto& Person : City.population.people)
            Schedule = Schedule * 31u + Person.wake + 1440u * Person.first.start;
        Json->SetNumberField(TEXT("schedule"), Schedule);
        FString Text;
        FJsonSerializer::Serialize(Json, TJsonWriterFactory<>::Create(&Text));
        const FString Temporary = StatusPath + TEXT(".tmp");
        if (!FFileHelper::SaveStringToFile(Text, *Temporary, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
            !IFileManager::Get().Move(*StatusPath, *Temporary, true))
        {
            UE_LOG(LogDhakaServer, Error, TEXT("Could not publish status to %s"), *StatusPath);
            FPlatformMisc::RequestExitWithStatus(false, 1);
        }
        LastReport = Clock.completed;
    }

    void JoinStreet(ADhakaController* Controller, Dhaka::PlayerState& Player)
    {
        auto& Avatar = Player.avatar;
        if (City.city.places[Avatar.dest].name == "Banasree")
        {
            // Return to the Road 5 pavement. Leave room for earlier arrivals.
            for (int Slot = 0; Slot < 8; ++Slot)
            {
                Avatar.center = Dhaka::Banasree::street(-53 + 5 * Slot, -7);
                bool Occupied = false;
                for (const auto& Other : Walkers)
                    Occupied |= (Other.Value->player.origin() - Avatar.center).length() < .28f;
                if (!Occupied)
                    break;
            }
            Avatar.yaw = Dhaka::Banasree::axis(-1).yaw();
        }
        Avatar.heading = Avatar.yaw;
        Walkers.Add(Controller, MakeUnique<Dhaka::WalkSession>(Player));
    }

    void PublishStreet()
    {
        auto Pose = [](const Dhaka::WalkSession& Session)
        {
            const auto W = Session.snapshot();
            FDhakaWalker Result;
            Result.Session = W.id;
            Result.Name = UTF8_TO_TCHAR(W.name.c_str());
            Result.Position = FVector2f(W.position.X, W.position.Y);
            Result.Velocity = FVector2f(W.velocity.X, W.velocity.Y);
            Result.Heading = W.heading;
            Result.Design = W.look.design;
            Result.Dye = W.look.dye;
            Result.Hair = W.look.hair;
            Result.Wave = W.wave;
            Result.Walking = W.walking;
            return Result;
        };
        for (const auto& Recipient : Walkers)
        {
            TArray<FDhakaWalker> Visible;
            Visible.Add(Pose(*Recipient.Value));
            for (const auto& Other : Walkers)
                if (Other.Key != Recipient.Key &&
                    (Other.Value->player.origin() - Recipient.Value->player.origin()).length() <= 16)
                    Visible.Add(Pose(*Other.Value));
            CastChecked<ADhakaController>(Recipient.Key)->ClientStreet(Clock.completed,
                Recipient.Value->acknowledged, Visible);
        }
    }

    void Update(float DeltaSeconds)
    {
        if (Stopping)
            return;
        const auto Days = City.completedDays;
        const int Minute = City.sim.clock;
        const int64 Previous = Clock.completed;
        Clock.update(DeltaSeconds, [this](float Minutes)
        {
            for (auto& Entry : Walkers)
                Entry.Value->step();
            City.advance(Minutes);
        });
        if (Previous != Clock.completed)
            PublishStreet();
        if (Store && Minute != City.sim.clock)
        {
            try
            {
                Store->checkpoint();
            }
            catch (const std::exception& Error)
            {
                return Fail(Error);
            }
        }
        if (Days != City.completedDays)
            UE_LOG(LogDhakaServer, Display, TEXT("Midnight in %s at minute %d"), *Instance, City.sim.clock);
        if (Clock.completed - LastReport < Dhaka::ServerClock::Rate && Days == City.completedDays)
            return;
        Report(TEXT("running"));
        const FString StopPath = StatusPath + TEXT(".stop");
        FString Request;
        if (IFileManager::Get().FileExists(*StopPath) && FFileHelper::LoadFileToString(Request, *StopPath) &&
            Request.TrimStartAndEnd() == Instance)
        {
            IFileManager::Get().Delete(*StopPath);
            Stopping = true;
            FPlatformMisc::RequestExit(false);
        }
    }
};

ADhakaServerMode::ADhakaServerMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.bAllowTickOnDedicatedServer = true;
    DefaultPawnClass = nullptr;
    HUDClass = ADhakaHud::StaticClass();
    PlayerControllerClass = ADhakaController::StaticClass();
}

void ADhakaServerMode::StartPlay()
{
    if (!Server)
    {
        try
        {
            auto Session = MakeShared<FDhakaServer>();
            Session->Start(*GetWorld());
            Server = Session;
        }
        catch (const std::exception& Error)
        {
            UE_LOG(LogDhakaServer, Error, TEXT("Dedicated startup failed: %s"), UTF8_TO_TCHAR(Error.what()));
            FPlatformMisc::RequestExitWithStatus(false, 1);
            return;
        }
    }
    Super::StartPlay();
}

void ADhakaServerMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (Server)
        Server->Update(DeltaSeconds);
}

void ADhakaServerMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    if (Server && Server->Store)
    {
        Server->Pending.Add(NewPlayer);
        CastChecked<ADhakaController>(NewPlayer)->ClientRequestTicket();
        FTimerHandle Timeout;
        GetWorldTimerManager().SetTimer(Timeout, FTimerDelegate::CreateWeakLambda(this,
            [this, Weak = TWeakObjectPtr<APlayerController>(NewPlayer)]()
            {
                if (Server && Weak.IsValid() && Server->Pending.Remove(Weak.Get()))
                    GameSession->KickPlayer(Weak.Get(), FText::FromString(TEXT("Login timed out")));
            }), 10.f, false);
    }
    else if (Server && !Server->Connections.Contains(NewPlayer))
    {
        Server->Connections.Add(NewPlayer, MakeUnique<Dhaka::PlayerState>(Server->City));
        ++Server->Joins;
        Server->Report(TEXT("running"));
        CastChecked<ADhakaController>(NewPlayer)->ClientJoinedCity(Server->Instance, Server->Clock.completed);
    }
}

void ADhakaServerMode::Authenticate(ADhakaController* Controller, const FString& Ticket, bool Walking)
{
    if (!Server || Server->Stopping || !Server->Pending.Remove(Controller))
        return;
    try
    {
        auto Id = Server->Store->login(TCHAR_TO_UTF8(*Ticket));
        if (Id.empty())
        {
            GameSession->KickPlayer(Controller, FText::FromString(TEXT("Character unavailable")));
            return;
        }
        Server->Characters.Add(Controller, Id);
        if (Walking)
            Server->JoinStreet(Controller, Server->Store->player(Id));
        ++Server->Joins;
        Server->Report(TEXT("running"));
        const auto& Household = Server->Store->player(Id).household;
        const auto& Data = Server->City.city;
        TArray<FString> Bag;
        for (int Item : Household.bag)
            Bag.Add(UTF8_TO_TCHAR(Data.catalog[Item].id.c_str()));
        Controller->ClientCharacter(UTF8_TO_TCHAR(Id.c_str()), UTF8_TO_TCHAR(Household.profile.name.c_str()),
            UTF8_TO_TCHAR(Data.places[Household.profile.district].name.c_str()), Household.looks[0].design,
            Household.budget.funds, Bag);
        Controller->ClientJoinedCity(Server->Instance, Server->Clock.completed);
    }
    catch (const std::exception& Error)
    {
        Server->Fail(Error);
    }
}

void ADhakaServerMode::BuyTea(ADhakaController* Controller, const FGuid& Request)
{
    if (!Server || Server->Stopping || !Request.IsValid())
        return;
    const auto* Id = Server->Characters.Find(Controller);
    if (!Id)
        return;
    try
    {
        auto Receipt = Server->Store->buyTea(*Id, TCHAR_TO_UTF8(*Request.ToString(EGuidFormats::Digits).ToLower()));
        Controller->ClientTeaReceipt(Request, UTF8_TO_TCHAR(Receipt.id.c_str()), UTF8_TO_TCHAR(Receipt.item.c_str()),
                                     Receipt.price, Receipt.balance, Receipt.tick);
    }
    catch (const std::exception& Error)
    {
        Server->Fail(Error);
    }
}

void ADhakaServerMode::Logout(AController* Exiting)
{
    if (Server)
    {
        Server->Pending.Remove(Exiting);
        Server->Walkers.Remove(Exiting);
        Dhaka::string Id;
        if (Server->Characters.RemoveAndCopyValue(Exiting, Id) && !Server->Failed)
        {
            try
            {
                Server->Store->logout(Id);
            }
            catch (const std::exception& Error)
            {
                Server->Fail(Error);
            }
        }
        if (!Id.empty() || Server->Connections.Remove(Exiting))
        {
            ++Server->Leaves;
            if (!Server->Stopping)
                Server->Report(TEXT("running"));
        }
    }
    Super::Logout(Exiting);
}

void ADhakaServerMode::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Server)
    {
        Server->Stopping = true;
        Server->Walkers.Empty();
        Server->Connections.Empty();
        if (Server->Store && !Server->Failed)
        {
            try
            {
                Server->Store->checkpoint();
            }
            catch (const std::exception& Error)
            {
                Server->Fail(Error);
            }
        }
        Server->Report(Server->Failed ? TEXT("failed") : TEXT("stopped"));
        Server.Reset();
    }
    Super::EndPlay(Reason);
}

void ADhakaController::ClientRequestTicket_Implementation()
{
    const bool Walking = FParse::Param(FCommandLine::Get(), TEXT("DhakaWalk"));
    if (Walking || FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")))
        ServerRedeemTicket(FPlatformMisc::GetEnvironmentVariable(TEXT("DHAKA_TICKET")), Walking);
}

void ADhakaController::ServerRedeemTicket_Implementation(const FString& Ticket, bool Walking)
{
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        Mode->Authenticate(this, Ticket, Walking);
}

void ADhakaController::ClientCharacter_Implementation(const FString& Id, const FString& Name, const FString& Home,
                                                      int32 Design, int32 Funds, const TArray<FString>& Bag)
{
    if (!FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")))
        return;
    UE_LOG(LogDhakaServer, Display, TEXT("Character %s name=%s home=%s design=%d funds=%d bag=[%s]"),
           *Id, *Name, *Home, Design, Funds, *FString::Join(Bag, TEXT(",")));
    FString Purchase;
    FGuid Request;
    if (FParse::Value(FCommandLine::Get(), TEXT("DhakaBuyTea="), Purchase) && FGuid::Parse(Purchase, Request))
        ServerBuyTea(Request);
}

void ADhakaController::ServerBuyTea_Implementation(FGuid Request)
{
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        Mode->BuyTea(this, Request);
}

void ADhakaController::ClientTeaReceipt_Implementation(FGuid Request, const FString& Receipt, const FString& Item,
                                                       int32 Price, int32 Balance, int64 Tick)
{
    if (FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")))
        UE_LOG(LogDhakaServer, Display, TEXT("Order %s receipt=%s item=%s price=%d balance=%d tick=%lld"),
               *Request.ToString(), *Receipt, *Item, Price, Balance, Tick);
}

void ADhakaController::ClientJoinedCity_Implementation(const FString& Instance, int64 CompletedTick)
{
    UE_LOG(LogDhakaServer, Display, TEXT("Joined city instance %s at tick %lld"), *Instance, CompletedTick);
    if (FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")))
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer, []() { FPlatformMisc::RequestExit(false); }, 3.f, false);
    }
}

Dhaka::WalkSession* ADhakaServerMode::WalkerFor(ADhakaController* Controller)
{
    if (Server && !Server->Stopping)
        if (auto* Session = Server->Walkers.Find(Controller))
            return Session->Get();
    return nullptr;
}

void ADhakaController::ServerWalk_Implementation(int64 Sequence, uint16 PreviousTwo, uint16 Previous, uint16 Current)
{
    if (Sequence <= 0)
        return;
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        if (auto* Session = Mode->WalkerFor(this))
        {
            Session->submit({Sequence - 2, PreviousTwo});
            Session->submit({Sequence - 1, Previous});
            Session->submit({Sequence, Current});
        }
}

void ADhakaController::ServerDress_Implementation(uint8 Design, uint8 Dye, uint8 Hair)
{
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        if (auto* Session = Mode->WalkerFor(this))
            Session->dress({Design, Dye, Hair});
}
