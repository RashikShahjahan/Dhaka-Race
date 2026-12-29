#include "DhakaMode.h"
#include "NativeWire.h"
#include "OnlineStore.h"
#include "StreetPacket.h"
#include "Stage.h"
#include "Banasree.h"
#include "GameFramework/GameSession.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/NetDriver.h"
#include "Engine/NetConnection.h"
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

static std::string NativeRequest(FGuid Request)
{
    return TCHAR_TO_UTF8(*Request.ToString(EGuidFormats::Digits).ToLower());
}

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
    TArray<double> UpdateMs;
    double CheckpointMs = 0;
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
        uint32 Journeys = 0;
        for (int Id : City.population.travellers)
        {
            auto Pos = City.population.people[Id].pos;
            Journeys = Journeys * 31u + Id + uint32(int(Pos.X * 100)) + uint32(int(Pos.Y * 100));
        }
        Json->SetNumberField(TEXT("journeys"), Journeys);
        if (Store)
        {
            Json->SetStringField(TEXT("admission"), UTF8_TO_TCHAR(Store->mode.c_str()));
            Json->SetStringField(TEXT("notice"), UTF8_TO_TCHAR(Store->notice.c_str()));
            Json->SetStringField(TEXT("support"), UTF8_TO_TCHAR(Store->support.c_str()));
            Json->SetNumberField(TEXT("capacity"), Store->capacity);
            Json->SetNumberField(TEXT("rss_mib"), FPlatformMemory::GetStats().UsedPhysical / 1048576.);
            Json->SetNumberField(TEXT("checkpoint_ms"), CheckpointMs);
            if (!UpdateMs.IsEmpty())
            {
                UpdateMs.Sort();
                Json->SetNumberField(TEXT("update_p95_ms"), UpdateMs[(UpdateMs.Num() * 95 - 1) / 100]);
                UpdateMs.Reset();
            }
            TArray<TSharedPtr<FJsonValue>> Bandwidth;
            for (const auto& Entry : Walkers)
                if (auto* Connection = CastChecked<ADhakaController>(Entry.Key)->GetNetConnection())
                    Bandwidth.Add(MakeShared<FJsonValueNumber>(Connection->OutBytesPerSecond + Connection->InBytesPerSecond));
            Json->SetArrayField(TEXT("connection_Bps"), Bandwidth);
            Json->SetNumberField(TEXT("tea_hour"), City.sim.clock / 60);
            Json->SetNumberField(TEXT("cups"), City.shops.cups());
        }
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
        if (City.city.places[Avatar.dest].name == "Banasree" || Store->homes(Characters.FindChecked(Controller)).owned)
        {
            // Return to the Road 5 pavement. Leave room for earlier arrivals.
            for (int Slot = 0; Slot < 8; ++Slot)
            {
                Avatar.center = Dhaka::Banasree::street(-53 + 5 * Slot, -7);
                bool Occupied = false;
                for (const auto& Other : Walkers)
                    Occupied |= Other.Value->player.outdoors() && (Other.Value->player.origin() - Avatar.center).length() < .28f;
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
            Result.Ride = W.ride;
            Result.Seat = W.seat;
            return Result;
        };
        for (const auto& Recipient : Walkers)
        {
            const auto& Id = Characters.FindChecked(Recipient.Key);
            const int Room = Store->room(Id);
            TArray<FDhakaWalker> Visible;
            Visible.Add(Pose(*Recipient.Value));
            for (const auto& Other : Walkers)
                if (Other.Key != Recipient.Key && Store->room(Characters.FindChecked(Other.Key)) == Room &&
                    (Other.Value->player.origin() - Recipient.Value->player.origin()).length() <= 16)
                    Visible.Add(Pose(*Other.Value));
            auto* Controller = CastChecked<ADhakaController>(Recipient.Key);
            const auto& Actor = Recipient.Value->player;
            const auto& House = Actor.household;
            FDhakaPocket Pocket;
            const auto Ride = Store->travel(Id);
            Pocket.Platform = FVector2f(Ride.platform.X, Ride.platform.Y);
            Pocket.Nearest = Ride.nearest;
            Pocket.Stop = Ride.stop;
            Pocket.Car = Ride.car;
            Pocket.Cycle = Ride.cycle;
            Pocket.Bus = Ride.bus;
            Pocket.Fare = Ride.fare;
            Pocket.Hire = Ride.hire;
            Pocket.FreeSeats = Ride.free;
            Pocket.Residents = Ride.residents;
            Pocket.Seconds = Ride.seconds;
            Pocket.Driver = Ride.driver;
            Pocket.Passenger = Ride.passenger;
            Pocket.Destination = Ride.destination;
            Pocket.Remaining = Ride.remaining;
            Pocket.Mine = Ride.mine;
            Pocket.Claimed = Ride.claimed;
            Pocket.Moving = Ride.moving;
            Pocket.Arrived = Ride.arrived;
            Pocket.Room = Room;
            Pocket.Decor = Room ? Store->decor(Room) : 0;
            auto Homes = Store->homes(Id);
            for (int Index = 0; Index < Dhaka::Housing::Flats; ++Index)
                Pocket.AccessBits |= Homes.access[Index] << (3 * Index);
            Pocket.Days = Homes.days;
            Pocket.Daily = Homes.daily;
            Pocket.Due = Homes.due;
            Pocket.Pantry = Homes.pantry;
            for (const auto& Key : Homes.keys)
            {
                auto& Entry = Pocket.Keys.AddDefaulted_GetRef();
                Entry.Number = Key.id;
                Entry.Name = UTF8_TO_TCHAR(Key.name.c_str());
                Entry.Decorate = Key.decorate;
            }
            Pocket.Funds = House.budget.funds;
            Pocket.Savings = House.budget.savings;
            for (int Item : House.bag)
                Pocket.Bag.Add(Item);
            for (int Shop : {0, 1})
                for (int Item : Dhaka::Market::menu(City.shops, Shop))
                    Pocket.Stock.Add(City.shops.remainingStock(Dhaka::Market::door(City.shops, Shop), Item));
            const auto Trade = Store->offer(Id);
            Pocket.Partner = Trade.peer;
            Pocket.Revision = Trade.revision;
            Pocket.Expires = Trade.expires;
            Pocket.Yours.Item = Trade.mine.item;
            Pocket.Yours.Cash = Trade.mine.cash;
            Pocket.Yours.Confirmed = Trade.mine.confirmed;
            Pocket.Theirs.Item = Trade.theirs.item;
            Pocket.Theirs.Cash = Trade.theirs.cash;
            Pocket.Theirs.Confirmed = Trade.theirs.confirmed;
            Pocket.Teas = std::count(House.bag.begin(), House.bag.end(), City.shops.teaItem());
            Pocket.Cups = City.shops.cups();
            Pocket.VoiceEnabled = Store->voiceEnabled(Id);
            Pocket.Energy = uint8(House.family[0].energy);
            Pocket.RestUntil = Recipient.Value->restUntil;
            Controller->ClientStreet(Clock.completed, Recipient.Value->acknowledged, Visible, Pocket);
            if (Room)
                continue;
            auto Frame = Dhaka::StreetFrame::around(Actor);
            TArray<uint8> Bytes;
            FMemoryWriter Writer(Bytes);
            DhakaStreet::Serialize(Writer, Frame);
            for (int Offset = 0; Offset < Bytes.Num(); Offset += DhakaStreet::Chunk)
            {
                TArray<uint8> Part(Bytes.GetData() + Offset, FMath::Min(DhakaStreet::Chunk, Bytes.Num() - Offset));
                Controller->ClientEnvironment(Clock.completed, Offset, Bytes.Num(), Part);
            }
        }
    }

    void Update(float DeltaSeconds)
    {
        if (Stopping)
            return;
        const double Started = FPlatformTime::Seconds();
        const auto Days = City.completedDays;
        const int Minute = City.sim.clock;
        const int Stock = Store ? City.shops.cups() : 0;
        const int64 Previous = Clock.completed;
        Clock.update(DeltaSeconds, [this](float Minutes)
        {
            for (auto& Entry : Walkers)
                Entry.Value->step(Clock.completed + 1);
            City.advance(Minutes);
        });

        if (Store && Previous != Clock.completed)
        {
            try
            {
                Store->advanceRides();
                Store->expireTrades();
                for (const auto& Walker : Walkers)
                {
                    const auto& Id = Characters.FindChecked(Walker.Key);
                    if (Store->newReceipts(Id))
                    {
                        TArray<FString> Lines;
                        for (const auto& Line : Store->history(Id))
                            Lines.Add(UTF8_TO_TCHAR(Line.c_str()));
                        CastChecked<ADhakaController>(Walker.Key)->ClientReceipts(Lines);
                    }
                }
                if (Minute != City.sim.clock)
                {
                    Store->advanceBusiness();
                    Store->advanceEvents();
                }
                if (Minute != City.sim.clock || Stock != City.shops.cups())
                {
                    const double Before = FPlatformTime::Seconds();
                    Store->checkpoint();
                    CheckpointMs = (FPlatformTime::Seconds() - Before) * 1000;
                }
                if (Clock.completed - LastReport >= Dhaka::ServerClock::Rate)
                {
                    const auto Notice = Store->notice;
                    Store->refreshRelease();
                    if (Notice != Store->notice && !Store->notice.empty())
                        for (const auto& Walker : Walkers)
                            CastChecked<ADhakaController>(Walker.Key)->ClientNotice(UTF8_TO_TCHAR(Store->notice.c_str()));
                }
            }
            catch (const std::exception& Error)
            {
                return Fail(Error);
            }
        }
        if (Previous != Clock.completed)
        {
            PublishStreet();
            UpdateMs.Add(1000 * (FPlatformTime::Seconds() - Started));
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
    if (!Server)
        return;
    Server->Update(DeltaSeconds);
    if (Server->Store && !Server->Stopping)
    {
        // Logout can mutate the roster synchronously. Never kick in its iterator.
        TArray<APlayerController*> Remove;
        for (const auto& Entry : Server->Characters)
            if (Server->Store->removed(Entry.Value) || Server->Store->revoked(Entry.Value))
                Remove.Add(CastChecked<APlayerController>(Entry.Key));
        for (auto* Player : Remove)
            GameSession->KickPlayer(Player, FText::FromString(TEXT("Session ended. Contact world support.")));
    }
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
    if (!Id || !WalkerFor(Controller))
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
    if (!Actions.take(FPlatformTime::Seconds()))
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Login, std::string(TCHAR_TO_UTF8(*Ticket)));
        return;
    }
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
}

void ADhakaController::ServerBuyTea_Implementation(FGuid Request)
{
    if (!Actions.take(FPlatformTime::Seconds()))
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::BuyTea, NativeRequest(Request));
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        Mode->BuyTea(this, Request);
}

void ADhakaController::ClientTeaReceipt_Implementation(FGuid Request, const FString& Receipt, const FString& Item,
                                                       int32 Price, int32 Balance, int64 Tick)
{
    if (Stage && Stage->OnlineView && Stage->Order == Request)
    {
        if ((Stage->WalkTest == 5 || Stage->WalkTest == 6) && Stage->Orders == 2 &&
            !Receipt.IsEmpty() && Stage->Reunion < 0)
        {
            UE_LOG(LogDhakaServer, Display, TEXT("M5 dropped=%s receipt=%s balance=%d tick=%lld"),
                   *Request.ToString(), *Receipt, Balance, Tick);
            Stage->Waved = true;
            Stage->Reunion = Stage->OnlineView->lastTick + 8;
            return;
        }
        Stage->Waiting = false;
        ++Stage->Orders;
        auto& View = *Stage->OnlineView;
        View.notify(!Receipt.IsEmpty() ? "Milk tea packed   /   Tk " + Dhaka::to_string(Price) :
                    !View.cups ? "Sold out" : !Stage->Game.sim.openNow() ? "Counter closed" :
                    "Check your distance, wallet and bag");
        if (Stage->WalkTest)
            UE_LOG(LogDhakaServer, Display, TEXT("M5 order=%s receipt=%s balance=%d tick=%lld"),
                   *Request.ToString(), *Receipt, Balance, Tick);
        if (Stage->WalkTest == 4)
            Stage->Game.quit = true;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")))
        UE_LOG(LogDhakaServer, Display, TEXT("Order %s receipt=%s item=%s price=%d balance=%d tick=%lld"),
               *Request.ToString(), *Receipt, *Item, Price, Balance, Tick);
}

void ADhakaController::ClientJoinedCity_Implementation(const FString& Instance, int64 CompletedTick)
{
    UE_LOG(LogDhakaServer, Display, TEXT("Joined city instance %s at tick %lld"), *Instance, CompletedTick);
    if (FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")) &&
        !FParse::Param(FCommandLine::Get(), TEXT("DhakaWalk")))
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer, []() { FPlatformMisc::RequestExit(false); }, 3.f, false);
    }
}

Dhaka::WalkSession* ADhakaServerMode::WalkerFor(ADhakaController* Controller)
{
    if (Server && !Server->Stopping)
        if (auto* Session = Server->Walkers.Find(Controller))
        {
            const auto& Id = Server->Characters.FindChecked(Controller);
            if (!Server->Store->removed(Id) && !Server->Store->revoked(Id))
                return Session->Get();
        }
    return nullptr;
}

void ADhakaController::ServerWalk_Implementation(int64 Sequence, uint16 PreviousTwo, uint16 Previous, uint16 Current)
{
    if (!Movement.take(FPlatformTime::Seconds()))
        return;
    if (Sequence <= 0)
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Walk, Sequence, PreviousTwo, Previous, Current);
        return;
    }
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
    if (!Actions.take(FPlatformTime::Seconds()))
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Dress, Design, Dye, Hair);
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        if (auto* Session = Mode->WalkerFor(this))
            Session->dress({Design, Dye, Hair});
}

void ADhakaController::ServerRest_Implementation()
{
    if (!Actions.take(FPlatformTime::Seconds()))
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Rest);
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        if (auto* Session = Mode->WalkerFor(this))
        {
            const auto& Sim = Session->player.sim;
            int64 TickNumber = int64(Sim.clock - 480) * Dhaka::ServerClock::TicksPerMinute +
                               int64(Sim.fraction * Dhaka::ServerClock::TicksPerMinute);
            if (!Session->rest(TickNumber))
                ClientNotice(TEXT("Stand still to rest"));
        }
}

void ADhakaController::ServerGreet_Implementation(int32 Resident)
{
    if (!Actions.take(FPlatformTime::Seconds()))
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Greet, Resident);
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        if (auto* Session = Mode->WalkerFor(this))
        {
            auto Reply = Session->greet(Resident);
            ClientNotice(UTF8_TO_TCHAR(Reply.c_str()));
        }
}

void ADhakaController::ClientNotice_Implementation(const FString& Message)
{
    if (Stage && Stage->OnlineView)
    {
        if (Stage->WalkTest >= 9)
            UE_LOG(LogDhakaServer, Display, TEXT("M%d reply=%s"), Stage->WalkTest >= 18 ? 8 : Stage->WalkTest >= 12 ? 7 : 6, *Message);
        Stage->OnlineView->notify(TCHAR_TO_UTF8(*Message));
    }
}

void ADhakaController::ServerHome_Implementation(uint8 Action, uint8 Unit, int32 Target)
{
    if (!Actions.take(FPlatformTime::Seconds()))
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Home, Action, Unit, Target);
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        Mode->HomeAction(this, Action, Unit, Target);
}

void ADhakaServerMode::HomeAction(ADhakaController* Controller, uint8 Action, uint8 Unit, int32 Target)
{
    auto* Session = WalkerFor(Controller);
    if (!Session || Action > Dhaka::Housing::Pay || Session->restUntil)
        return;
    try
    {
        const auto& Id = Server->Characters.FindChecked(Controller);
        auto Reply = Server->Store->homeAction(Id, Dhaka::Housing::Action(Action), Unit, Target);
        Controller->ClientNotice(UTF8_TO_TCHAR(Reply.c_str()));
    }
    catch (const std::exception& Error)
    {
        Server->Fail(Error);
    }
}

void ADhakaController::ServerRide_Implementation(uint8 Action, uint8 Destination, int32 Quote, FGuid Request)
{
    if (!Actions.take(FPlatformTime::Seconds()))
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Ride, Action, Destination, Quote, NativeRequest(Request));
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        Mode->RideAction(this, Action, Destination, Quote, Request);
}

void ADhakaServerMode::RideAction(ADhakaController* Controller, uint8 Action, uint8 Destination, int32 Quote, FGuid Request)
{
    auto* Session = WalkerFor(Controller);
    if (!Session || Session->restUntil || Action > Dhaka::Transit::Board || !Request.IsValid())
        return;
    try
    {
        const auto& Id = Server->Characters.FindChecked(Controller);
        auto Reply = Server->Store->ride(Id, Dhaka::Transit::Action(Action), Destination, Quote,
                                         TCHAR_TO_UTF8(*Request.ToString(EGuidFormats::Digits).ToLower()));
        Controller->ClientNotice(UTF8_TO_TCHAR(Reply.c_str()));
    }
    catch (const std::exception& Error)
    {
        Server->Fail(Error);
    }
}

void ADhakaController::ClientReceipts_Implementation(const TArray<FString>& Lines)
{
    Receipts = Lines;
}

void ADhakaController::ServerMarket_Implementation(uint8 Action, int32 Target, int32 Item, int32 Amount,
                                                    int64 Revision, FGuid Request)
{
    if (!Actions.take(FPlatformTime::Seconds()))
        return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Market, Action, Target, Item, Amount, Revision, NativeRequest(Request));
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        Mode->MarketAction(this, Action, Target, Item, Amount, Revision, Request);
}

void ADhakaServerMode::MarketAction(ADhakaController* Controller, uint8 Action, int32 Target, int32 Item,
                                    int32 Amount, int64 Revision, FGuid Request)
{
    namespace M = Dhaka::Market;
    auto* Session = WalkerFor(Controller);
    if (!Session || Session->restUntil || Action > M::Cancel || !Request.IsValid())
        return;
    try
    {
        const auto& Id = Server->Characters.FindChecked(Controller);
        auto& Store = *Server->Store;
        const Dhaka::string Key = TCHAR_TO_UTF8(*Request.ToString(EGuidFormats::Digits).ToLower());
        Dhaka::string Reply;
        if (Action == M::Buy)
        {
            auto Receipt = Store.purchase(Id, Target, Item, Amount, Key);
            Reply = !Receipt.id.empty() ? "Packed " + Receipt.item + "   /   Tk " + Dhaka::to_string(Receipt.price) :
                    "Check distance, hours, price, stock and bag space";
        }
        else if (Action == M::Deposit || Action == M::Withdraw)
            Reply = Store.bank(Id, Action == M::Deposit, Amount, Key);
        else
            Reply = Store.trade(Id, M::Action(Action), Revision, Target, {Target, Item, Amount});
        Controller->ClientNotice(UTF8_TO_TCHAR(Reply.c_str()));
    }
    catch (const std::exception& Error)
    {
        Server->Fail(Error);
    }
}

void ADhakaController::ServerPhone_Implementation(const FString& Text)
{
    if (Text.Len() > 192 || !Actions.take(FPlatformTime::Seconds()))
        return;
    for (TCHAR Ch : Text)
        if (Ch < 32 || Ch > 126)
            return;
    if (Native)
    {
        Native->send(Dhaka::Wire::Type::Phone, std::string(TCHAR_TO_UTF8(*Text)));
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        Mode->PhoneAction(this, Text);
}

void ADhakaServerMode::PhoneAction(ADhakaController* Controller, const FString& Text)
{
    auto* Session = WalkerFor(Controller);
    if (!Session)
        return;
    try
    {
        const auto& Id = Server->Characters.FindChecked(Controller);
        TArray<FString> Lines;
        if (Session->restUntil && (Text.StartsWith(TEXT("work")) || Text.StartsWith(TEXT("play")) || Text.StartsWith(TEXT("day"))))
            Lines.Add(TEXT("Finish resting first"));
        else
            for (const auto& Line : Server->Store->services(Id, TCHAR_TO_UTF8(*Text)))
                Lines.Add(UTF8_TO_TCHAR(Line.c_str()));
        Controller->ClientPhone(Lines);
    }
    catch (const std::exception& Error)
    {
        Server->Fail(Error);
    }
}

void ADhakaController::ClientPhone_Implementation(const TArray<FString>& Lines)
{
    if (!Stage || !Stage->OnlineView)
        return;
    auto& View = *Stage->OnlineView;
    View.scroll = 0;
    View.replies.clear();
    for (const auto& Line : Lines)
    {
        if ((Stage->WalkTest == 22 || Stage->WalkTest == 23) && Stage->Orders <= 6)
            UE_LOG(LogDhakaServer, Display, TEXT("Services %s"), *Line);
        Dhaka::string Rest = TCHAR_TO_UTF8(*Line);
        while (Rest.size() > 80)
        {
            size_t Split = Rest.rfind(' ', 80);
            if (!Split || Split == Dhaka::string::npos)
            {
                Split = 80;
                while ((Rest[Split] & 0xc0) == 0x80)
                    --Split;
            }
            View.replies.push_back(Rest.substr(0, Split));
            Rest.erase(0, Split + (Rest[Split] == ' '));
        }
        View.replies.push_back(Rest);
    }
}

void ADhakaServerMode::RelayVoice(ADhakaController* Controller, const TArray<uint8>& Frame)
{
    if (Frame.Num() != 320 || !Controller->Speech.take(FPlatformTime::Seconds()))
        return;
    auto* Session = WalkerFor(Controller);
    if (!Session)
        return;
    const auto& Id = Server->Characters.FindChecked(Controller);
    for (const auto& Peer : Server->Walkers)
    {
        if (Peer.Key == Controller)
            continue;
        const float Gain = Server->Store->voiceGain(Id, Server->Characters.FindChecked(Peer.Key));
        if (Gain > 0)
            CastChecked<ADhakaController>(Peer.Key)->ClientVoice(int32(Session->player.actorId), Gain, Frame);
    }
}
