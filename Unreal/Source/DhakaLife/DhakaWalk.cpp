#include "DhakaMode.h"
#include "Stage.h"
#include "StreetPacket.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include <stdexcept>

void ADhakaController::ClientStreet_Implementation(int64 TickNumber, int64 Acknowledged,
                                                  const TArray<FDhakaWalker>& Players, FDhakaPocket Pocket)
{
    if (Players.IsEmpty() || (!Native && GetNetMode() != NM_Client) ||
        !FParse::Param(FCommandLine::Get(), TEXT("DhakaWalk")))
        return;
    if (!Stage)
    {
        auto View = MakeShared<FDhakaStage>(*this);
        if (!View->Start())
        {
            UE_LOG(LogTemp, Error, TEXT("Could not start Dhaka street view"));
            FPlatformMisc::RequestExitWithStatus(false, 1);
            return;
        }
        Stage = View;
        SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
                                          .SetHideCursorDuringCapture(false));
#if DO_ENABLE_NET_TEST
        if (!Native && FParse::Param(FCommandLine::Get(), TEXT("DhakaWalkLag")))
        {
            FPacketSimulationSettings Settings;
            Settings.PktLag = 100;
            Settings.PktIncomingLagMin = Settings.PktIncomingLagMax = 100;
            Settings.PktLoss = Settings.PktIncomingLoss = 10;
            GetWorld()->GetNetDriver()->SetPacketSimulationSettings(Settings);
            UE_LOG(LogTemp, Display, TEXT("M4 network emulation 100 ms / 10 percent each direction"));
        }
#endif
    }
    Stage->ReceiveStreet(TickNumber, Acknowledged, Players, Pocket);
}

void FDhakaStage::ReceiveStreet(int64 TickNumber, int64 Ack, const TArray<FDhakaWalker>& Players, const FDhakaPocket& Pocket)
{
    Dhaka::vector<Dhaka::Walker> Poses;
    for (const auto& W : Players)
        Poses.push_back({W.Session, TCHAR_TO_UTF8(*W.Name), {W.Design, W.Dye, W.Hair},
                         {W.Position.X, W.Position.Y}, {W.Velocity.X, W.Velocity.Y}, W.Heading, W.Walking, W.Wave, W.Ride, W.Seat});
    if (TickNumber <= OnlineView->lastTick)
        return;
    const bool FirstFrame = OnlineView->lastTick < 0;
    OnlineView->receive(TickNumber, Ack, Poses, Pocket.Room);
    if (OnlineView->lastTick != TickNumber)
        return;
    OnlineView->travel = {{Pocket.Platform.X, Pocket.Platform.Y}, Pocket.Nearest, Pocket.Stop,
                          Pocket.Car, Pocket.Cycle, Pocket.Bus, Pocket.Fare, Pocket.Hire, Pocket.FreeSeats,
                          Pocket.Residents, Pocket.Seconds, Pocket.Driver, Pocket.Passenger, Pocket.Destination,
                          Pocket.Remaining, Pocket.Mine, Pocket.Claimed, Pocket.Moving, Pocket.Arrived};
    auto& Homes = OnlineView->homes;
    const auto Previous = Homes.access;
    Homes = {};
    for (int Index = 0; Index < Dhaka::Housing::Flats; ++Index)
    {
        Homes.access[Index] = Dhaka::Housing::Access((Pocket.AccessBits >> (3 * Index)) & 7);
        if (!FirstFrame && Previous[Index] != Homes.access[Index])
        {
            namespace H = Dhaka::Housing;
            if (Homes.access[Index] == H::Visit || Homes.access[Index] == H::Decorate)
            {
                OnlineView->selected = OnlineView->unit ? OnlineView->unit : Index + 1;
                OnlineView->notify("Key to " + H::door(Index + 1) +
                    (Homes.access[Index] == H::Decorate ? "   /   Visit and decorate" : "   /   Visit only") + "   /   B   Home");
            }
            else if (Previous[Index] >= H::Visit && Homes.access[Index] == H::Locked)
                OnlineView->notify("Key to " + H::door(Index + 1) + " revoked");
        }
        if (Homes.access[Index] == Dhaka::Housing::Owner)
            Homes.owned = Index + 1;
    }
    Homes.daily = Pocket.Daily;
    Homes.days = Pocket.Days;
    Homes.due = Pocket.Due;
    Homes.pantry = Pocket.Pantry;
    for (const auto& Key : Pocket.Keys)
        Homes.keys.push_back({Key.Number, TCHAR_TO_UTF8(*Key.Name), Key.Decorate});
    if (FirstFrame && Homes.owned)
    {
        OnlineView->selected = Homes.owned;
        OnlineView->notify("Welcome back to " + Dhaka::Housing::door(Homes.owned) + "   /   Rent due Tk " +
                           Dhaka::to_string(Homes.due) + "   /   B   Home");
    }
    OnlineView->selectGuest();
    Game.household.palette = Pocket.Decor & 3;
    Game.household.upgrades = Pocket.Decor & 4 ? 2 : 0;
    auto& View = *OnlineView;
    View.funds = Pocket.Funds;
    View.savings = Pocket.Savings;
    View.bag.clear();
    View.stock.clear();
    for (int Item : Pocket.Bag)
        View.bag.push_back(Item);
    for (int Left : Pocket.Stock)
        View.stock.push_back(Left);
    if (View.trade.peer != Pocket.Partner)
    {
        View.slot = -1;
        View.cash = 0;
        View.reviewed = 0;
        View.notify(Pocket.Partner ? "Trade request   /   I then 3 to review" : "Trade closed   /   I then 4 for receipts");
    }
    View.trade = {Pocket.Partner, Pocket.Revision, Pocket.Expires,
                  {-1, Pocket.Yours.Item, Pocket.Yours.Cash, Pocket.Yours.Confirmed},
                  {-1, Pocket.Theirs.Item, Pocket.Theirs.Cash, Pocket.Theirs.Confirmed}};
    View.selectPartner();
    View.receipts.clear();
    for (const auto& Line : Owner.Receipts)
        View.receipts.emplace_back(TCHAR_TO_UTF8(*Line));
    OnlineView->teas = Pocket.Teas;
    OnlineView->energy = Pocket.Energy;
    if (Pocket.VoiceEnabled && View.requestVoice)
    {
        Owner.EnableVoice(true);
        View.requestVoice = false;
    }
    else if (!Pocket.VoiceEnabled && View.voiceOn)
        Owner.EnableVoice(false);
    if (FirstFrame && !WalkTest && !Homes.owned)
        View.notify("P then Enter   /   Work, friends, events and city support");
    OnlineView->restUntil = Pocket.RestUntil;
    OnlineView->cups = Pocket.Cups;
    Game.shops.sold[Game.shops.teaKey()] = Dhaka::Shops::Cups - Pocket.Cups;
    if (WalkTest >= 18)
    {
        UE_LOG(LogTemp, Display, TEXT("M8 tick=%lld wallet=%d savings=%d bag=%d tea=%d partner=%d revision=%lld confirmed=%d,%d receipts=%d"),
               TickNumber, View.funds, View.savings, Pocket.Bag.Num(), Pocket.Teas, Pocket.Partner, Pocket.Revision,
               int(Pocket.Yours.Confirmed), int(Pocket.Theirs.Confirmed), Owner.Receipts.Num());
    }
    else if (WalkTest >= 12)
    {
        UE_LOG(LogTemp, Display, TEXT("M7 tick=%lld self=%d ride=%d seat=%d stop=%d car=%d driver=%d guest=%d bus=%d residents=%d free=%d wallet=%d pos=%.3f,%.3f"),
               TickNumber, Poses[0].id, Pocket.Room ? -1 : Poses[0].ride, Poses[0].seat, Pocket.Stop, Pocket.Car,
               Pocket.Driver, Pocket.Passenger, Pocket.Bus, Pocket.Residents, Pocket.FreeSeats, Pocket.Funds,
               Poses[0].position.X, Poses[0].position.Y);
    }
    else if (WalkTest >= 9)
    {
        UE_LOG(LogTemp, Display, TEXT("M6 tick=%lld access=%d unit=%d nearby=%d decor=%d keys=%d pantry=%d bag=%d days=%d daily=%d due=%d"),
               TickNumber, int(Homes.access[0]), Pocket.Room, Players.Num() - 1, Pocket.Decor, Pocket.Keys.Num(),
               Pocket.Pantry, Pocket.Teas, Pocket.Days, Pocket.Daily, Pocket.Due);
    }
    else if (WalkTest >= 4)
        UE_LOG(LogTemp, Display, TEXT("M5 tick=%lld name=%s pos=%.3f,%.3f funds=%d teas=%d cups=%d phone=%d rest=%lld rain=%.4f"),
               TickNumber, *Players[0].Name, Poses[0].position.X, Poses[0].position.Y, Pocket.Funds,
               Pocket.Teas, Pocket.Cups, int(OnlineView->phone), Pocket.RestUntil, Game.sim.weather.rain);
    if (WalkTest && WalkTest <= 8)
    {
        const auto& Self = Poses.front();
        const auto& Other = Poses.back();
        UE_LOG(LogTemp, Display, TEXT("M4 tick=%lld ack=%lld count=%d self=%d %.4f %.4f other=%d %s %.4f %.4f look=%d,%d,%d walk=%d wave=%d"),
               TickNumber, Ack, Players.Num(), Self.id, Self.position.X, Self.position.Y, Other.id,
               *Players.Last().Name, Other.position.X, Other.position.Y, Other.look.design, Other.look.dye,
               Other.look.hair, int(Other.walking), Other.wave);
    }
}

void FDhakaStage::WalkFrame(float Dt)
{
    Input.Dt = Dt;
    if (WalkTest && !FApp::CanEverRender())
    {
        Input.Width = 960;
        Input.Height = 600;
    }
    else
        Owner.GetViewportSize(Input.Width, Input.Height);
    if (Input.Width <= 0 || Input.Height <= 0)
        return;
    try
    {
        if (WalkTest == 22 || WalkTest == 23)
        {
            // Both runs use the public phone RPC. On the second visit, read
            // the invitation that was left unopened across maintenance.
            auto& View = *OnlineView;
            if (Meeting < 0 && !View.nearby.empty())
            {
                Meeting = View.lastTick;
                View.phone = View.services = true;
            }
            const auto Elapsed = Meeting < 0 ? -1 : View.lastTick - Meeting;
            const TCHAR* Requests[] = {TEXT("status"), TEXT("work"), TEXT("social"),
                                       TEXT("play"), TEXT("nearby"), TEXT("day")};
            if (Orders < UE_ARRAY_COUNT(Requests) && Elapsed >= Orders * 16)
                Owner.ServerPhone(Requests[Orders++]);
            if (Elapsed >= 96 && Orders == 6 && !View.nearby.empty())
            {
                const int Peer = View.nearby.begin()->first;
                Owner.ServerPhone(WalkTest == 22 ? FString::Printf(TEXT("social add %d"), Peer) :
                                  FString(TEXT("social friends")));
                ++Orders;
            }
            if (Elapsed >= 128 && Orders == 7 && !View.nearby.empty())
            {
                if (WalkTest == 23)
                    Owner.ServerPhone(TEXT("social inbox"));
                else if (Game.household.profile.name == "Nadia")
                {
                    const int Peer = View.nearby.begin()->first;
                    Owner.ServerPhone(FString::Printf(TEXT("social invite %d Tea after maintenance"), Peer));
                    Owner.ServerPhone(FString::Printf(TEXT("play dinner %d rampura"), Peer));
                    Owner.ServerHome(Dhaka::Housing::Claim, 1, 0);
                }
                ++Orders;
            }
            if (Elapsed > 144)
                View.services = View.phone = false;
            if (Elapsed > 32)
                UE_LOG(LogTemp, Display, TEXT("M13 frame_ms=%.3f"), 1000 * Dt);
            Game.quit = Elapsed > 192;
        }
        else if (WalkTest >= 18)
            TestMarket();
        else if (WalkTest >= 12)
            TestTransit();
        else if (WalkTest >= 9)
            TestHomes();
        else if (WalkTest >= 4)
            TestCounter();
        else if (WalkTest)
            TestWalk();
        else
            Poll();
        Owner.TickVoice(!OnlineView->services);
        OnlineView->update(Input, [this](Dhaka::WalkInput Move)
        {
            Owner.ServerWalk(Move.sequence, OlderMove, LastMove, Move.buttons);
            OlderMove = LastMove;
            LastMove = Move.buttons;
        });
        OnlineView->draw(Input);
        if (WalkTest)
        {
            const auto& Draws = Game.scene.draws;
            if (WalkTest >= 5 && WalkTest <= 8)
                for (const auto& D : Draws)
                    if (D.Id >= 900 && D.Id <= 902)
                        UE_LOG(LogTemp, Display, TEXT("M5 signal=%lld post=%.3f,%.3f phase=%d"),
                               OnlineView->lastTick, D.Origin.X, D.Origin.Z, D.Id);
            auto Count = std::count_if(Draws.begin(), Draws.end(), [](const Dhaka::Draw& D)
            {
                return D.character && D.actorKey.first == Dhaka::Role::Remote;
            });
            if (size_t(Count) != Game.scene.visitors.size())
                throw std::runtime_error("Inconsistent remote avatar count");
        }
        if (FApp::CanEverRender())
        {
            ApplyDisplaySettings();
            Consume();
            UpdateAudio(Dt);
        }
        if (Game.quit)
            FPlatformMisc::RequestExit(false);
    }
    catch (const std::exception& Error)
    {
        Failed = true;
        UE_LOG(LogTemp, Error, TEXT("Street view failed: %s"), UTF8_TO_TCHAR(Error.what()));
        FPlatformMisc::RequestExitWithStatus(false, 1);
    }
}

// The replay drives ordinary inputs on two independently authenticated clients.
// The first waits for a late arrival, then stays through its reconnect.
void FDhakaStage::TestWalk()
{
    if (OnlineView->sequence == 0 && OnlineView->pending == 0 && WalkTest != 3)
        Owner.ServerDress(WalkTest == 1 ? 7 : 10, WalkTest == 1 ? 3 : 1, WalkTest == 1 ? 2 : 3);
    if (!OnlineView->nearby.empty() && Meeting < 0)
        Meeting = OnlineView->lastTick;
    if (Meeting >= 0 && OnlineView->nearby.empty())
        Separated = true;
    const int64 Elapsed = Meeting < 0 ? -1 : OnlineView->lastTick - Meeting;
    const bool First = WalkTest == 1;
    Input.Vertical = 0;
    Game.avatar.yaw = Dhaka::Banasree::axis(-1).yaw() + (First ? 0.f : 180.f);
    if (WalkTest == 3)
        Game.quit = OnlineView->acknowledged > 36;
    else if (Elapsed < 0)
        Input.Vertical = First && OnlineView->sequence < 12 ? -1 : 0;
    else if (Elapsed >= 16 && Elapsed < 80)
        Input.Vertical = Elapsed < 48 ? -1 : 1;
    else if (Elapsed >= 88 && !Waved)
        OnlineView->wave = Waved = true;
    if (WalkTest == 2 && Elapsed > 126)
        Game.quit = true;
    if (First && Separated && !OnlineView->nearby.empty())
    {
        if (Reunion < 0)
            Reunion = OnlineView->lastTick;
        Game.quit = OnlineView->lastTick - Reunion > 24;
    }
    if (First && FApp::CanEverRender() && !TookPhoto && !OnlineView->nearby.empty() &&
        OnlineView->nearby.begin()->second.target.wave >= 8 && OnlineView->nearby.begin()->second.target.wave <= 16)
    {
        TookPhoto = true;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Server/Road5.png"), true, false);
    }
}


void ADhakaController::ClientEnvironment_Implementation(int64 TickNumber, int32 Offset, int32 Size,
                                                       const TArray<uint8>& Part)
{
    if (!Stage || !Stage->OnlineView || Stage->OnlineView->unit || TickNumber < Stage->OnlineView->lastTick ||
        TickNumber <= Stage->OnlineView->lastStreet ||
        TickNumber < Stage->IncomingTick || Size <= 0 || Size > 1024 * 1024 || Part.IsEmpty())
        return;
    if (Offset == 0)
    {
        Stage->IncomingTick = TickNumber;
        Stage->Incoming.Reset(Size);
    }
    auto& Bytes = Stage->Incoming;
    if (Stage->IncomingTick != TickNumber || Offset != Bytes.Num() || Part.Num() > Size - Offset)
        return;
    Bytes.Append(Part);
    if (Bytes.Num() != Size)
        return;
    Dhaka::StreetFrame Frame;
    FMemoryReader Reader(Bytes);
    DhakaStreet::Serialize(Reader, Frame);
    if (Reader.IsError() || !Reader.AtEnd())
        return;
    Stage->OnlineView->environment(TickNumber, MoveTemp(Frame));
    if (Stage->WalkTest >= 5 && Stage->WalkTest <= 8)
    {
        for (const auto& V : Stage->Game.transport.traffic)
            if (V.bus())
                UE_LOG(LogTemp, Display, TEXT("M5 street=%lld bus=%d pos=%.4f,%.4f"),
                       TickNumber, V.route, V.pos.X, V.pos.Y);
    }
}

void FDhakaStage::BuyTea()
{
    if (!Waiting)
        Order = FGuid::NewGuid();
    Waiting = true;
    OnlineView->notify("Ordering milk tea...");
    Owner.ServerBuyTea(Order);
}

// Drive ordinary movement and order RPCs. Both clients wait for the same
// stock count before the final request. The winner discards its first reply.
void FDhakaStage::TestCounter()
{
    auto& View = *OnlineView;
    Input.Vertical = 0;
    if (WalkTest >= 7)
    {
        Game.quit = View.acknowledged >= 24;
        return;
    }
    if (WalkTest != 4)
    {
        if (View.nearby.empty() && Meeting < 0)
            return;
        if (Meeting < 0)
        {
            Meeting = View.lastTick;
            if (WalkTest == 5)
                Owner.ServerRest();
        }
        View.phone = WalkTest == 5 && View.lastTick - Meeting < 132;
        if (View.phone)
            return;
    }
    if (Orders == 3)
    {
        Game.quit = !View.cups;
        return;
    }
    if (Waiting)
    {
        if (Waved && View.lastTick >= Reunion)
        {
            Waved = false;
            BuyTea();
        }
        return;
    }
    if (!ApproachCounter())
        return;
    if (WalkTest == 4)
    {
        FString Key;
        FParse::Value(FCommandLine::Get(), TEXT("DhakaBuyTea="), Key);
        Waiting = FGuid::Parse(Key, Order);
        if (Waiting)
            Owner.ServerBuyTea(Order);
        return;
    }
    if (Orders == 0 || (Orders == 1 && View.cups <= 3) || (Orders == 2 && View.cups <= 1))
        BuyTea();
}

// Both clients request 1A on meeting. Either can win. Use the replicated
// permissions to choose each role, including the denied guest requests.
void FDhakaStage::TestHomes()
{
    namespace H = Dhaka::Housing;
    auto& View = *OnlineView;
    const auto Access = View.homes.access[0];
    View.building = true;
    if (WalkTest == 11)
    {
        if (!Orders++)
            Owner.ServerHome(H::Enter, 1, 0);
        Game.quit = View.acknowledged > 24;
        return;
    }
    if (!Orders && !Waved)
    {
        Owner.ServerDress(WalkTest == 9 ? 7 : 10, WalkTest == 9 ? 2 : 1, WalkTest == 9 ? 1 : 3);
        Waved = true;
    }
    if (!Orders && View.invitee && View.nearby.at(View.invitee).target.look.design != 0 &&
        Game.household.looks[0].design != 0)
    {
        Owner.ServerHome(H::Claim, 1, 0);
        ++Orders;
    }
    else if (Access == H::Owner)
    {
        if (Orders == 1 && View.invitee)
        {
            Owner.ServerHome(H::AllowDecor, 1, View.invitee);
            ++Orders;
        }
        else if (Orders == 2 && View.key)
        {
            Owner.ServerHome(H::Enter, 1, 0);
            ++Orders;
        }
        else if (Orders == 3 && View.unit)
        {
            Owner.ServerHome(H::StoreTea, 1, 0);
            ++Orders;
        }
        else if (Orders == 4 && View.homes.pantry && Game.household.upgrades && !View.nearby.empty())
        {
            if (Meeting < 0)
                Meeting = View.lastTick;
            if (FApp::CanEverRender() && !TookPhoto && View.lastTick - Meeting >= 14)
            {
                TookPhoto = true;
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Server/Flat1A.png"), true, false);
            }
            if (TookPhoto && View.lastTick - Meeting >= 20)
            {
                View.building = false;
                if (!Separated)
                {
                    Separated = true;
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Server/Visit1A.png"), true, false);
                }
            }
            if (View.lastTick - Meeting > 28)
            {
                Owner.ServerHome(H::Revoke, 1, View.key);
                ++Orders;
            }
        }
        else if (Orders == 5 && !View.key && View.nearby.empty())
            Game.quit = true;
    }
    else if (Orders == 1 && Access == H::Decorate)
    {
        Owner.ServerHome(H::Enter, 1, 0);
        ++Orders;
    }
    else if (Orders == 2 && View.unit && !View.nearby.empty())
    {
        Owner.ServerHome(H::TakeTea, 1, 0);
        Owner.ServerHome(H::Rug, 1, 0);
        ++Orders;
    }
    else if (Orders == 3 && !View.unit && Access == H::Locked)
    {
        Owner.ServerHome(H::Enter, 1, 0);
        Reunion = View.lastTick;
        ++Orders;
    }
    else if (Orders == 4 && View.lastTick - Reunion > 12)
        Game.quit = true;
}

void FDhakaStage::Ride(Dhaka::Transit::Action Action)
{
    const auto& R = OnlineView->travel;
    int Price = Action == Dhaka::Transit::Hire ? R.hire : Action == Dhaka::Transit::Board ? R.fare : 0;
    Owner.ServerRide(Action, R.destination ? R.destination : 3 - R.nearest, Price, FGuid::NewGuid());
}

// Use the same requests and replicated stop/seat state as the keyboard panel.
void FDhakaStage::TestTransit()
{
    namespace T = Dhaka::Transit;
    auto& View = *OnlineView;
    const auto& R = View.travel;
    const int Vehicle = Game.avatar.ride;
    if (WalkTest == 14)
    {
        Game.quit = View.acknowledged >= 25;
        return;
    }
    if (WalkTest == 15)
    {
        if (!Orders++)
            Ride(T::Hire);
        Game.quit = Vehicle == T::Cycle && View.acknowledged > 35;
        return;
    }
    bool Driver = WalkTest == 12 || WalkTest == 16;
    if (Orders == 0 && !View.nearby.empty() && (Driver || R.driver))
    {
        Ride(Driver ? T::Drive : T::Join);
        ++Orders;
    }
    else if (Orders == 1 && Vehicle == T::Sedan && R.passenger)
    {
        if (Driver)
            Ride(T::Depart);
        ++Orders;
    }
    else if (Orders == 2)
    {
        if (WalkTest == 16 && R.moving && R.remaining < 410)
            Game.quit = true;
        else if (WalkTest == 17 && !Vehicle && R.stop == T::Road)
            Game.quit = true;
        else if (Driver && R.arrived)
        {
            Ride(T::Park);
            ++Orders;
        }
        else if (!Driver && !Vehicle && R.stop == T::Lake)
            ++Orders;
    }
    else if (Orders == 3 && R.stop == T::Lake && R.bus == T::Lake)
    {
        Ride(T::Board);
        ++Orders;
    }
    else if (Orders == 4 && Vehicle == T::Express)
        ++Orders;
    else if (Orders == 5 && R.stop == T::Road && !Vehicle)
        Game.quit = true;
}


bool FDhakaStage::ApproachCounter()
{
    const auto& Door = Game.shops.counter();
    auto Here = Game.avatar.center;
    if ((Here - Door.point).length() > .46f)
    {
        using namespace Dhaka::Banasree;
        float Along = (Here - Junction * Dhaka::Units).dot(axis(1)) / Dhaka::Units;
        auto Target = Along < -12 ? street(-10, -7) : Along < 8 ? street(11, 7) : Door.point;
        Game.avatar.yaw = (Target - Here).yaw();
        Input.Vertical = 1;
        Input.Sprint = (Target - Here).length() > .6f;
        return false;
    }
    return Game.avatar.counterReach;
}

// Two real connections use the same movement and exchange RPCs as the HUD.
void FDhakaStage::TestMarket()
{
    namespace M = Dhaka::Market;
    using Street = Dhaka::StreetClient;
    auto& View = *OnlineView;
    const auto& Deal = View.trade;
    const bool First = WalkTest == 18;
    Input.Vertical = 0;
    auto Send = [&](M::Action Action, int Target = 0, int Item = -1, int Amount = 0)
    {
        Owner.ServerMarket(Action, Target, Item, Amount, Deal.revision, FGuid::NewGuid());
    };
    if (WalkTest >= 20 || (!View.receipts.empty() && View.receipts.front().find("Trade with") != Dhaka::string::npos))
    {
        View.page = Street::ReceiptsPage;
        if (!View.receipts.empty() && View.acknowledged >= 16 && !Deal.peer)
        {
            UE_LOG(LogTemp, Display, TEXT("M8 statement=%s"), UTF8_TO_TCHAR(View.receipts.front().c_str()));
            Game.quit = true;
        }
        return;
    }
    if (!Orders)
    {
        if (View.nearby.empty() || !ApproachCounter())
            return;
        View.page = Street::ShopsPage;
        int Item = Game.shops.teaItem();
        if (!First)
            for (int Other : M::menu(Game.shops, 0))
                if (Other != Item)
                {
                    Item = Other;
                    break;
                }
        Send(M::Buy, 0, Item, Game.city.catalog[Item].price);
        ++Orders;
    }
    else if (Orders == 1 && !View.bag.empty())
    {
        View.page = Street::BankPage;
        Send(M::Deposit, 0, -1, 200);
        Send(M::Withdraw, 0, -1, 150);
        Send(M::Withdraw, 0, -1, 150);
        ++Orders;
    }
    else if (Orders == 2 && View.savings == 50)
    {
        View.page = Street::TradePage;
        if (First && !View.partner)
            return;
        if (First)
            Send(M::Invite, View.partner);
        ++Orders;
    }
    else if (Orders == 3 && Deal.peer && (First || Deal.theirs.item >= 0))
    {
        Send(M::Edit, 0, View.bag.front(), First ? 0 : 50);
        ++Orders;
    }
    else if (Orders == 4 && Deal.mine.item >= 0 && Deal.theirs.item >= 0 &&
             View.reviewed == Deal.revision && (First || Deal.theirs.confirmed))
    {
        Send(M::Confirm);
        ++Orders;
    }
}
