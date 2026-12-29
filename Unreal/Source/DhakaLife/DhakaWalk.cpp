#include "DhakaMode.h"
#include "Stage.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include <stdexcept>

void ADhakaController::ClientStreet_Implementation(int64 TickNumber, int64 Acknowledged,
                                                  const TArray<FDhakaWalker>& Players)
{
    if (Players.IsEmpty() || GetNetMode() != NM_Client || !FParse::Param(FCommandLine::Get(), TEXT("DhakaWalk")))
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
        if (FParse::Param(FCommandLine::Get(), TEXT("DhakaWalkLag")))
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
    Stage->ReceiveStreet(TickNumber, Acknowledged, Players);
}

void FDhakaStage::ReceiveStreet(int64 TickNumber, int64 Ack, const TArray<FDhakaWalker>& Players)
{
    Dhaka::vector<Dhaka::Walker> Poses;
    for (const auto& W : Players)
        Poses.push_back({W.Session, TCHAR_TO_UTF8(*W.Name), {W.Design, W.Dye, W.Hair},
                         {W.Position.X, W.Position.Y}, {W.Velocity.X, W.Velocity.Y}, W.Heading, W.Walking, W.Wave});
    OnlineView->receive(TickNumber, Ack, Poses);
    if (WalkTest)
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
        if (WalkTest)
            TestWalk();
        else
            Poll();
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
            auto Count = std::count_if(Draws.begin(), Draws.end(), [](const Dhaka::Draw& D)
            {
                return D.character && D.actorKey.first == Dhaka::Role::Remote;
            });
            if (size_t(Count) != OnlineView->nearby.size())
                throw std::runtime_error("Inconsistent remote avatar count");
        }
        if (FApp::CanEverRender())
        {
            ApplyDisplaySettings();
            Consume();
            UpdateAudio(Dt);
        }
        if (WalkTest && Game.quit)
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
