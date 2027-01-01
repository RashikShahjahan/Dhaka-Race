#include "Stage.h"
#include "DhakaMode.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"

void FDhakaStage::Poll()
{
    auto Held = [&](FKey Key) { return Owner.IsInputKeyDown(Key); };
    auto Press = [&](FKey Key) { return Owner.WasInputKeyJustPressed(Key); };
    static const FKey Letters[] = {EKeys::A, EKeys::B, EKeys::C, EKeys::D, EKeys::E, EKeys::F, EKeys::G,
                                   EKeys::H, EKeys::I, EKeys::J, EKeys::K, EKeys::L, EKeys::M, EKeys::N,
                                   EKeys::O, EKeys::P, EKeys::Q, EKeys::R, EKeys::S, EKeys::T, EKeys::U,
                                   EKeys::V, EKeys::W, EKeys::X, EKeys::Y, EKeys::Z};
    static const FKey Digits[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
                               EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
    Input.Jog = Held(EKeys::LeftControl) || Held(EKeys::RightControl);
    Input.Sprint = Held(EKeys::LeftShift) || Held(EKeys::RightShift);
    Input.Horizontal = float(Held(EKeys::D) || Held(EKeys::Right)) - float(Held(EKeys::A) || Held(EKeys::Left));
    Input.Vertical = float(Held(EKeys::W) || Held(EKeys::Up)) - float(Held(EKeys::S) || Held(EKeys::Down));
    if (OnlineView)
    {
        using namespace Dhaka::Housing;
        auto& View = *OnlineView;
        if (View.services)
        {
            Input.Horizontal = Input.Vertical = Input.Turn = 0;
            if (Press(EKeys::Escape))
            {
                View.services = false;
                View.draft.clear();
                return;
            }
            if (Press(EKeys::Up) || Press(EKeys::MouseScrollUp)) --View.scroll;
            if (Press(EKeys::Down) || Press(EKeys::MouseScrollDown)) ++View.scroll;
            if (Press(EKeys::Tab))
                View.draft = View.previous;
            if (Press(EKeys::BackSpace) && !View.draft.empty())
                View.draft.pop_back();
            auto Type = [&](char Ch) { if (View.draft.size() < 192) View.draft += Ch; };
            for (int I = 0; I < UE_ARRAY_COUNT(Letters); ++I)
                if (Press(Letters[I]))
                    Type((Input.Sprint ? 'A' : 'a') + I);
            for (int I = 0; I < UE_ARRAY_COUNT(Digits); ++I)
                if (Press(Digits[I]))
                    Type('0' + I);
            if (Press(EKeys::SpaceBar)) Type(' ');
            if (Press(EKeys::Hyphen)) Type('-');
            if (Press(EKeys::Period)) Type('.');
            if (Press(EKeys::Comma)) Type(',');
            if (Press(EKeys::Apostrophe)) Type(39);
            if (Press(EKeys::Enter))
            {
                const FString Text = FString(UTF8_TO_TCHAR(View.draft.c_str())).TrimStartAndEnd();
                TArray<FString> Words;
                Text.ParseIntoArrayWS(Words);
                if (Words.Num() >= 3 && Words[0] == TEXT("social") && Words[1] == TEXT("voice"))
                {
                    View.requestVoice = Words.Num() == 3 && Words[2] == TEXT("on");
                    if (!View.requestVoice)
                        Owner.EnableVoice(false);
                }
                Owner.ServerPhone(Text);
                View.previous = View.draft;
                View.draft.clear();
            }
            return;
        }
        if (Press(EKeys::Escape))
            Game.quit = true;
        using Street = Dhaka::StreetClient;
        if (Press(EKeys::I) && !View.building && !View.map && !View.transportPanel && !Game.avatar.ride && !View.resting())
        {
            View.phone = false;
            View.page = View.page ? Street::Closed : View.trade.peer ? Street::TradePage : Street::ShopsPage;
            View.reviewed = 0;
            return;
        }
        if (View.page)
        {
            namespace M = Dhaka::Market;
            auto Send = [&](M::Action Action, int Target = 0, int Item = -1, int Amount = 0)
            {
                Owner.ServerMarket(Action, Target, Item, Amount, View.trade.revision, FGuid::NewGuid());
            };
            if (Press(EKeys::One)) View.page = Street::ShopsPage;
            if (Press(EKeys::Two)) View.page = Street::BankPage;
            if (Press(EKeys::Three)) View.page = Street::TradePage;
            if (Press(EKeys::Four)) View.page = Street::ReceiptsPage;
            const int Horizontal = int(Press(EKeys::Right)) - int(Press(EKeys::Left));
            const int Vertical = int(Press(EKeys::Down)) - int(Press(EKeys::Up));
            const int Step = Input.Sprint ? 100 : 1;
            if (View.page == Street::ShopsPage)
            {
                if (Horizontal)
                {
                    View.shop = 1 - View.shop;
                    View.product = 0;
                }
                const auto& Items = M::menu(Game.shops, View.shop);
                int Count = int(Items.size());
                View.product = (View.product + Vertical + Count) % Count;
                int Item = Items[View.product];
                if (Press(EKeys::Enter))
                    Send(M::Buy, View.shop, Item, Game.city.catalog[Item].price);
            }
            else if (View.page == Street::BankPage)
            {
                View.amount = int(std::clamp<int64>(int64(View.amount) + (Horizontal - Vertical * 10) * Step, 1, MAX_int32));
                if (Press(EKeys::D)) Send(M::Deposit, 0, -1, View.amount);
                else if (Press(EKeys::W)) Send(M::Withdraw, 0, -1, View.amount);
            }
            else if (View.page == Street::TradePage)
            {
                if (!View.trade.peer)
                {
                    View.selectPartner(Press(EKeys::N));
                    if (View.partner && Press(EKeys::Enter))
                        Send(M::Invite, View.partner);
                    return;
                }
                const int Count = int(View.bag.size()) + 1;
                View.slot = (View.slot + 1 + Vertical + Count) % Count - 1;
                View.cash = int(std::clamp<int64>(int64(View.cash) + Horizontal * Step, 0, View.funds));
                if (Press(EKeys::X))
                    Send(M::Cancel);
                else if (Press(EKeys::E))
                    Send(M::Edit, View.slot, View.slot < 0 ? -1 : View.bag[View.slot], View.cash);
                else if (Press(EKeys::Y) && View.reviewed == View.trade.revision)
                    Send(M::Confirm);
            }
            return;
        }
        if (!View.unit && !View.building && !View.map && !View.phone && !View.resting() && Press(EKeys::Z))
            View.transportPanel = !View.transportPanel;
        if (View.transportPanel || Game.avatar.ride)
        {
            if (Press(EKeys::P))
            {
                View.services = true;
                Owner.ServerPhone(TEXT("status"));
                return;
            }
            namespace T = Dhaka::Transit;
            if (!Game.avatar.ride)
            {
                if (Press(EKeys::One)) Ride(T::Drive);
                if (Press(EKeys::Two)) Ride(T::Join);
                if (Press(EKeys::Three)) Ride(T::Hire);
                if (Press(EKeys::Four)) Ride(T::Board);
            }
            else if (Game.avatar.ride == T::Sedan)
            {
                if (Press(EKeys::Enter)) Ride(View.travel.arrived ? T::Park : T::Depart);
                if (Press(EKeys::X)) Ride(T::Exit);
            }
            return;
        }
        if (Press(EKeys::B) && !View.phone && !View.map && !View.resting())
        {
            View.building = !View.building;
            if (View.unit)
                View.selected = View.unit;
        }
        if (View.unit && Press(EKeys::X) && !View.phone && !View.resting())
            Owner.ServerHome(Leave, View.unit, 0);
        if (View.building)
        {
            if (!View.unit)
            {
                if (Press(EKeys::One)) View.selected = 1;
                if (Press(EKeys::Two)) View.selected = 2;
                if (Press(EKeys::Three)) View.selected = 3;
            }
            const int Unit = View.selected;
            const auto AccessLevel = View.homes.access[Unit - 1];
            if (View.gate && Press(EKeys::L) && AccessLevel == Vacant && !View.homes.owned)
                Owner.ServerHome(Claim, Unit, 0);
            if (View.gate && Press(EKeys::Enter) && AccessLevel >= Dhaka::Housing::Visit)
                Owner.ServerHome(Enter, Unit, 0);
            if (View.unit && AccessLevel >= Decorate)
            {
                if (Press(EKeys::F)) Owner.ServerHome(Dhaka::Housing::Paint, Unit, 0);
                if (Press(EKeys::T)) Owner.ServerHome(Rug, Unit, 0);
            }
            if (AccessLevel == Dhaka::Housing::Owner)
            {
                View.selectGuest(Press(EKeys::N), Press(EKeys::K));
                if (View.invitee && Press(EKeys::I)) Owner.ServerHome(Invite, Unit, View.invitee);
                if (View.invitee && Press(EKeys::O)) Owner.ServerHome(AllowDecor, Unit, View.invitee);
                if (View.key && Press(EKeys::R)) Owner.ServerHome(Revoke, Unit, View.key);
                if (View.unit && Press(EKeys::J)) Owner.ServerHome(StoreTea, Unit, 0);
                if (View.unit && Press(EKeys::U)) Owner.ServerHome(TakeTea, Unit, 0);
                if (View.homes.due && Press(EKeys::Y)) Owner.ServerHome(Pay, Unit, View.homes.due);
            }
            return;
        }
        if (Press(EKeys::P) && !OnlineView->map)
            OnlineView->phone = !OnlineView->phone;
        if (OnlineView->phone)
        {
            if (Press(EKeys::Enter))
            {
                View.services = true;
                Owner.ServerPhone(TEXT("status"));
            }
            if (Press(EKeys::R) && !OnlineView->resting())
                Owner.ServerRest();
            return;
        }
        if (!View.unit && Press(EKeys::M))
            OnlineView->map = !OnlineView->map;
        if (OnlineView->map || OnlineView->resting())
            return;
        if (Press(EKeys::T) && (Waiting || Game.avatar.counterReach))
            BuyTea();
        if (Press(EKeys::F) && OnlineView->neighbour() >= 0)
            Owner.ServerGreet(OnlineView->neighbour());
        Input.Turn = float(Held(EKeys::E)) - float(Held(EKeys::Q));
        if (Owner.GetMousePosition(Input.X, Input.Y))
        {
            if (Held(EKeys::RightMouseButton) && !Press(EKeys::RightMouseButton))
                (View.unit ? Game.avatar.homeYaw : Game.avatar.yaw) += (Input.X - LastMouse.X) * .26f;
            LastMouse = FVector2D(Input.X, Input.Y);
        }
        if (Press(EKeys::C))
            Game.avatar.shoulder = Game.avatar.shoulder == 0 ? 1 : Game.avatar.shoulder == 1 ? -1 : 0;
        if (Press(EKeys::MouseScrollUp) || Press(EKeys::MouseScrollDown))
        {
            float& Zoom = View.unit ? Game.avatar.homeZoom : Game.avatar.zoom;
            Zoom = FMath::Clamp(Zoom * (Press(EKeys::MouseScrollUp) ? .9f : 1.1f),
                                View.unit ? 1.f : .44f, View.unit ? 4.f : 1.55f);
        }
        OnlineView->wave |= Press(EKeys::G);
        if (Press(EKeys::V) || Press(EKeys::K) || Press(EKeys::H))
        {
            auto Look = Game.household.looks[0];
            Owner.ServerDress((Look.design + int(Press(EKeys::V))) % (Dhaka::FirstVendor / 2),
                              (Look.dye + int(Press(EKeys::K))) % 6, (Look.hair + int(Press(EKeys::H))) % 4);
        }
        return;
    }
    // Preserve Q/E camera controls. Only defer turning for a possible tap on a prompt.
    const double NowSeconds = FPlatformTime::Seconds();
    if (Press(EKeys::E) && (Game.actions.prompt.kind != Dhaka::Target::None || Game.menus.panel == Dhaka::Panel::Interact))
        InteractPressed = NowSeconds;
    if (NowSeconds - InteractPressed >= .2)
        InteractPressed = -1;
    Input.Turn = float(Held(EKeys::E) && InteractPressed < 0) - float(Held(EKeys::Q));
    auto Send = [&](int32 Kind, int32 Key = 0)
    {
        Input.Kind = Kind;
        Input.Key = Key;
        Game.event(Input);
    };
    if (Owner.GetMousePosition(Input.X, Input.Y))
    {
        const FVector2D Now(Input.X, Input.Y);
        Input.Dx = Now.X - LastMouse.X;
        Input.Dy = Now.Y - LastMouse.Y;
        for (int32 Button = 0; Button < 2; ++Button)
        {
            const auto Key = Button ? EKeys::RightMouseButton : EKeys::LeftMouseButton;
            Input.Button = Button;
            if (Press(Key))
                Send(2);
            else if (Held(Key) && !Now.Equals(LastMouse))
                Send(3);
            if (Owner.WasInputKeyJustReleased(Key))
                Send(4);
        }
        LastMouse = Now;
    }
    if (Press(EKeys::MouseScrollUp) || Press(EKeys::MouseScrollDown))
    {
        Input.Dy = Press(EKeys::MouseScrollUp) ? -3 : 3;
        Send(5);
    }
    if (Owner.WasInputKeyJustReleased(EKeys::E) && InteractPressed >= 0)
    {
        Send(1, 6);
        InteractPressed = -1;
    }
    const bool Creating = Game.menus.setup.step != Dhaka::CharacterSetup::Off;
    const bool Typing = Creating || Game.menus.panel == Dhaka::Panel::Search;
    const FKey Keys[] = {EKeys::A, EKeys::One, EKeys::Two, EKeys::Three, EKeys::B, EKeys::E,        EKeys::Escape,
                         EKeys::F, EKeys::L,   EKeys::M,   EKeys::N,     EKeys::Q, EKeys::SpaceBar, EKeys::Tab,
                         EKeys::I, EKeys::K, EKeys::P, EKeys::C, EKeys::V, EKeys::T};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Keys); I++)
        if (Keys[I] != EKeys::E && Press(Keys[I]))
            Send(1, I + 1);
    if (Typing)
        for (int32 I = 0; I < UE_ARRAY_COUNT(Letters); I++)
            if (Press(Letters[I]))
                Send(6, (Creating && Input.Sprint ? 'A' : 'a') + I);
    if (Creating)
    {
        for (int32 I = 0; I < UE_ARRAY_COUNT(Digits); ++I)
            if (Press(Digits[I]))
                Send(6, '0' + I);
    }
    if (Press(EKeys::SpaceBar))
        Send(6, ' ');
    if (Press(EKeys::BackSpace))
        Send(6, 8);
    if (Press(EKeys::Hyphen))
        Send(6, '-');
    Input.Kind = Input.Key = Input.Button = 0;
    Input.Dx = Input.Dy = 0;
}

void ADhakaHud::DrawLabel(const FString& Text, const FLinearColor& Tint, const Dhaka::Overlay& Label)
{
    if (Text.IsEmpty())
        return;
    const auto& R = Label.Area;
    // Rasterize at the requested pixel size instead of magnifying a small glyph atlas.
    auto Font = GEngine->GetMediumFont()->GetLegacySlateFontInfo();
    Font.Size = FMath::Max(1.f, FMath::RoundToFloat(Label.Size * 72.f / 96.f));
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const FVector2D Size = Measure->Measure(Text, Font);
    if (Size.X <= 0 || Size.Y <= 0)
        return;
    const double Fit = FMath::Min(1.0, FMath::Min(R.W / Size.X, R.H / Size.Y));
    const FVector2D Position(FMath::RoundToDouble(R.X + (Label.Centered ? (R.W - Size.X * Fit) * .5 : 0)),
                             FMath::RoundToDouble(R.Y + (R.H - Size.Y * Fit) * .5));
    FCanvasTextStringViewItem Item(Position, Text, Font, Tint);
    Item.Scale = FVector2D(Fit, Fit);
    Canvas->DrawItem(Item);
}

void FDhakaStage::Paint(ADhakaHud& Hud)
{
    const bool WeatherPrompt = StreetPass == 45 && SmokeFrame > 8 * BuildingFrames && SmokeFrame <= 10 * BuildingFrames;
    if (!WeatherPrompt && (DistrictPreview || (!ReplayCondition.IsEmpty() && !Replay.showHud)))
        return;
    for (const auto& Label : Labels)
    {
        const auto& D = Label.Item;
        auto R = D.Area;
        const FLinearColor Tint = FLinearColor::FromSRGBColor(FColor(D.Color.R, D.Color.G, D.Color.B, D.Color.A));
        if (D.Texture)
        {
            if (auto* Image = Images.Find(D.Texture))
                Hud.DrawTexture(Image->Get(), R.X, R.Y, R.W, R.H, D.UV.X, 1 - D.UV.Y - D.UV.H, D.UV.W, D.UV.H,
                                Tint);
        }
        else if (D.Size > 0)
            Hud.DrawLabel(Label.Text, Tint, D);
        else if (FMath::Abs(D.Angle) > .001f)
        {
            FVector2D Center(R.X + R.W * .5f, R.Y + R.H * .5f);
            FVector2D Half = FVector2D(R.W * .5f, 0).GetRotated(D.Angle);
            auto A = Center - Half, B = Center + Half;
            Hud.DrawLine(A.X, A.Y, B.X, B.Y, Tint, R.H);
        }
        else if (D.Radius > 1)
        {
            const float Radius = FMath::Min(D.Radius, FMath::Min(R.W, R.H) * .5f);
            const int32 Steps = FMath::Clamp(FMath::CeilToInt(Radius), 2, 64);
            const float Step = Radius / Steps;
            if (R.H > Radius * 2)
                Hud.DrawRect(Tint, R.X, R.Y + Radius, R.W, R.H - Radius * 2);
            for (int32 I = 0; I < Steps; I++)
            {
                const float Y = Radius - Step * (I + .5f);
                float Inset = Radius - FMath::Sqrt(Radius * Radius - Y * Y);
                Hud.DrawRect(Tint, R.X + Inset, R.Y + I * Step, R.W - 2 * Inset, Step);
                Hud.DrawRect(Tint, R.X + Inset, R.Y + R.H - (I + 1) * Step, R.W - 2 * Inset, Step);
            }
        }
        else
            Hud.DrawRect(Tint, R.X, R.Y, R.W, R.H);
    }
}
