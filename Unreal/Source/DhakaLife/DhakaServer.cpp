#include "DhakaMode.h"
#include "ServerClock.h"
#include "Simulation.h"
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
    FString Instance = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    FString WorldId = TEXT("dhaka");
    FString Build = FApp::GetBuildVersion();
    FString StatusPath;
    int32 Port = 0;
    int32 Joins = 0, Leaves = 0;
    int64 LastReport = 0;
    bool Stopping = false;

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
        Json->SetStringField(TEXT("instance"), Instance);
        Json->SetStringField(TEXT("build"), Build);
        Json->SetStringField(TEXT("engine"), FApp::GetBuildVersion());
        Json->SetNumberField(TEXT("port"), Port);
        Json->SetNumberField(TEXT("pid"), FPlatformProcess::GetCurrentProcessId());
        Json->SetNumberField(TEXT("connected"), City.roster().size());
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

    void Update(float DeltaSeconds)
    {
        if (Stopping)
            return;
        const auto Days = City.completedDays;
        Clock.update(DeltaSeconds, [this](float Minutes) { City.advance(Minutes); });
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
    HUDClass = nullptr;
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
    if (Server && !Server->Connections.Contains(NewPlayer))
    {
        Server->Connections.Add(NewPlayer, MakeUnique<Dhaka::PlayerState>(Server->City));
        ++Server->Joins;
        Server->Report(TEXT("running"));
        CastChecked<ADhakaController>(NewPlayer)->ClientJoinedCity(Server->Instance, Server->Clock.completed);
    }
}

void ADhakaServerMode::Logout(AController* Exiting)
{
    if (Server && Server->Connections.Remove(Exiting))
    {
        ++Server->Leaves;
        Server->Report(TEXT("running"));
    }
    Super::Logout(Exiting);
}

void ADhakaServerMode::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Server)
    {
        Server->Connections.Empty();
        Server->Report(TEXT("stopped"));
        Server.Reset();
    }
    Super::EndPlay(Reason);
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
