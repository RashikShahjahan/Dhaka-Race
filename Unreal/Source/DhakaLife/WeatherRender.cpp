#include "Stage.h"
#include "Atmosphere.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
constexpr int32 MaxQuads = 1280;

FVector Axis(Dhaka::V3 Point)
{
    return FVector(Point.Z, Point.X, Point.Y) * 100;
}

float WeatherRandom(int32 Seed)
{
    return float(Dhaka::weatherSeed(Seed) >> 8) / 16777216.f;
}

bool Covered(const Dhaka::Game& Game, Dhaka::V2 Point)
{
    // Only examine neighbouring blocks when their sites can overlap this point.
    for (int32 A = FMath::FloorToInt((Point.X - 5) / 16); A <= FMath::FloorToInt((Point.X + 5) / 16); ++A)
        for (int32 B = FMath::FloorToInt((Point.Y - 5) / 16); B <= FMath::FloorToInt((Point.Y + 5) / 16); ++B)
        {
            auto Block = Game.city.blocks.find({A, B});
            if (Block == Game.city.blocks.end())
                continue;
            for (int32 Id : Block->second.sites)
            {
                const auto& Site = Game.city.sites[Id];
                if (Site.model > 16 && Site.model != 19)
                    continue;
                const auto Delta = Point - Site.point;
                if (FMath::Abs(Delta.X) > Site.w + Site.d || FMath::Abs(Delta.Y) > Site.w + Site.d)
                    continue;
                const auto Facing = Dhaka::forward(Site.yaw);
                if (Site.shelters(Point, Facing) ||
                    (FMath::Abs(Delta.dot(Facing)) < .5f * Site.d &&
                     FMath::Abs(Delta.dot(Facing.side())) < .5f * Site.w))
                    return true;
            }
        }
    return false;
}
} // namespace

void FDhakaStage::SetupWeather()
{
    auto NewEffect = [&](UMaterialInterface* Material)
    {
        auto* Effect = NewObject<UProceduralMeshComponent>(WorldRoot);
        Effect->SetMobility(EComponentMobility::Movable);
        Effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Effect->SetCanEverAffectNavigation(false);
        Effect->SetCastShadow(false);
        Effect->SetVisibility(false);
        Effect->SetMaterial(0, Material);
        Effect->RegisterComponent();
        return Effect;
    };
    auto* CloudAsset = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_WeatherClouds.M_WeatherClouds"));
    if (CloudAsset)
    {
        CloudMaterial = UMaterialInstanceDynamic::Create(CloudAsset, WorldRoot);
        Clouds = NewEffect(CloudMaterial);
        Clouds->SetTranslucentSortPriority(-4);
        // Sample by view direction on a closed shell beyond the street
        // draw radius. No low cloud plane to intersect towers or tall cameras.
        constexpr int32 S = 50000;
        Clouds->CreateMeshSection(0, {{-S,-S,-S}, {S,-S,-S}, {S,S,-S}, {-S,S,-S},
                                      {-S,-S,S}, {S,-S,S}, {S,S,S}, {-S,S,S}},
                                  {0,1,2, 0,2,3, 4,6,5, 4,7,6, 0,4,5, 0,5,1,
                                   1,5,6, 1,6,2, 2,6,7, 2,7,3, 3,7,4, 3,4,0}, {}, {}, {}, {}, false);
    }
    Precipitation = NewEffect(ParticleMaterial.Get());
    WeatherVertices.SetNumZeroed(MaxQuads * 4);
    WeatherColors.Init(FLinearColor::Transparent, MaxQuads * 4);
    TArray<int32> Indices;
    Indices.Reserve(MaxQuads * 6);
    for (int32 I = 0; I < MaxQuads * 4; I += 4)
        Indices.Append({I, I + 1, I + 2, I, I + 2, I + 3});
    Precipitation->CreateMeshSection_LinearColor(0, WeatherVertices, Indices, {}, {}, WeatherColors, {}, false);
}

FLinearColor FDhakaStage::WindParameters() const
{
    const auto Wind = Game.sim.weather.wind;
    return FLinearColor(-Wind.Y, Wind.X, Wind.length(), 0);
}

void FDhakaStage::SetWeatherLighting(float Day, float Twilight, bool Outdoors)
{
    const auto& W = Game.sim.weather;
    auto& Post = Camera->GetCameraComponent()->PostProcessSettings;
    float Look = FMath::Clamp(W.cloud * .32f + W.rain * .42f + W.fog * .47f, 0.f, 1.f);
    FVector4 Gain = W.season == Dhaka::Season::Winter ? FVector4(.96, 1, 1.04, 1)
                   : W.season == Dhaka::Season::PreMonsoon ? FVector4(1.055, 1.015, .94, 1)
                   : W.season == Dhaka::Season::PostMonsoon ? FVector4(1.035, 1.02, .972, 1)
                   : FVector4(.987, 1.018, 1.03, 1);
    Post.ColorGain = Outdoors ? FMath::Lerp(Gain, FVector4(.95, 1.01, 1.065, 1), Look) : FVector4(1, 1, 1, 1);
    // Split the grade by luminance. Preserve the seasonal midtones and
    // leave the flat, wardrobe and overhead map at neutral channel gains.
    const auto& Light = StreetLighting;
    const double Cool = .52 * Light.sun + .43 * Light.blueHour + (Outdoors ? .24 * (1 - Day) : 0.);
    Post.ColorGainShadows = FVector4(1 - .14 * Cool, 1 + .015 * Cool, 1 + .19 * Cool, 1);
    const double Gold = .35 * Light.sun + .65 * Light.lowSun;
    Post.ColorGainHighlights = FVector4(1 + .17 * Gold, 1 + .028 * Gold, 1 - .21 * Gold, 1);
    Post.ColorSaturation = FVector4(1, 1, 1, Outdoors ? 1.055 - .14 * Look : 1.025);
    const auto Air = Dhaka::Atmosphere::distanceLight(Day, Twilight, Light, W);
    const FLinearColor Horizon(Air.horizon.X, Air.horizon.Y, Air.horizon.Z);
    Fog->SetFogDensity(Air.density);
    Fog->SetFogHeightFalloff(Air.falloff);
    Fog->SetStartDistance(Air.start);
    Fog->SetFogMaxOpacity(Air.opacity);
    Fog->SetFogInscatteringColor(FLinearColor(Air.haze.X, Air.haze.Y, Air.haze.Z));
    Fog->SetVisibility(Outdoors);
    if (Clouds)
    {
        Clouds->SetVisibility(Outdoors);
        if (Clouds->IsVisible())
        {
            CloudMaterial->SetVectorParameterValue(TEXT("Horizon"), Horizon);
            CloudMaterial->SetVectorParameterValue(TEXT("Sun"), PaintSun);
            CloudMaterial->SetScalarParameterValue(TEXT("Dusk"), Air.dusk);
            CloudMaterial->SetScalarParameterValue(TEXT("Rain"), W.rain);
            CloudMaterial->SetScalarParameterValue(TEXT("Mist"), W.fog);
            CloudMaterial->SetScalarParameterValue(TEXT("Day"), Day);
            CloudMaterial->SetScalarParameterValue(TEXT("Coverage"), W.cloud);
            CloudMaterial->SetScalarParameterValue(TEXT("Storm"), W.storm);
            CloudMaterial->SetScalarParameterValue(TEXT("Flash"), W.flash);
        }
    }
}

void FDhakaStage::SetPaint(UMaterialInstanceDynamic* Material) const
{
    Material->SetVectorParameterValue(TEXT("PaintSun"), PaintSun);
    Material->SetVectorParameterValue(TEXT("PaintShade"), PaintShade);
}

void FDhakaStage::DrawWeather()
{
    const auto& W = Game.sim.weather;
    const FLinearColor Finish(W.rain, W.wetness, W.puddles, 0);
    const FLinearColor Wind = WindParameters();
    auto* RoadFinish = CastChecked<UMaterialInstanceDynamic>(Road.Get());
    RoadFinish->SetVectorParameterValue(TEXT("Weather"), Finish);
    RoadFinish->SetVectorParameterValue(TEXT("Wind"), Wind);
    RoadFinish->SetScalarParameterValue(TEXT("FlowTime"), Game.scene.seconds);
    RoadFinish->SetScalarParameterValue(TEXT("Night"), Night);
    const float Bloom = Dhaka::Atmosphere::flowers(Game.sim);
    const float Shops = Dhaka::Atmosphere::shopLight(Game.sim, Night);
    const auto& View = Game.scene.camera;
    // Keep the foreground cutout as the chase camera swings back to
    // the pavement. The driving flag changes before the lens clears the crown.
    const auto& Blend = Game.scene.travelBlend;
    const float TreeFocus = Blend.mode != Dhaka::Scene::TravelBlend::Off && !View.Ortho ?
        100.f * (Blend.previous.pivot - View.Position).dot(View.Forward) : 0.f;
    for (auto& Pair : Materials)
    {
        if (Pair.Key == -10) continue;
        auto* Material = CastChecked<UMaterialInstanceDynamic>(Pair.Value.Get());
        SetPaint(Material);
        // The fitted room shells use the untextured vertex paint instance.
        if (Pair.Key == 0 && Game.avatar.room)
            Material->SetScalarParameterValue(TEXT("ShopPower"), Dhaka::Atmosphere::shopPower(Game.sim));
        if ((Pair.Key >= 1001 && Pair.Key <= 1026) || Pair.Key == 1000 + Dhaka::Frontage)
        {
            Material->SetVectorParameterValue(TEXT("Weather"), Finish);
            Material->SetScalarParameterValue(TEXT("Flowering"), Bloom);
            Material->SetScalarParameterValue(TEXT("ShopLight"), Shops);
            Material->SetVectorParameterValue(TEXT("Wind"), Wind);
            if (Pair.Key == 1017 || Pair.Key == 1018)
                Material->SetScalarParameterValue(TEXT("TreeFocusCM"), TreeFocus);
            Material->SetScalarParameterValue(TEXT("FlowTime"), Game.scene.seconds);
        }
    }
    const float Dt = FMath::Max(0.f, Game.scene.seconds - PreviousWeatherTime);
    PreviousWeatherTime = Game.scene.seconds;
    CloudDrift += FVector2D(Wind.R, Wind.G) * (Dt * .012);
    if (Clouds && Clouds->IsVisible())
    {
        Clouds->SetWorldLocation(Camera->GetActorLocation());
        CloudMaterial->SetVectorParameterValue(TEXT("Drift"), FLinearColor(CloudDrift.X, CloudDrift.Y, 0, 0));
    }

    const bool Outdoors =
        Game.menus.panel != Dhaka::Panel::Wardrobe && !Game.avatar.inside && !Game.avatar.room &&
        !Game.scene.camera.Ortho &&
        (Game.avatar.tracked < 0 || Game.population.people[Game.avatar.tracked].activity == Dhaka::Travel);
    const double Now = Game.sim.clock + double(Game.sim.fraction);
    if (W.strike >= 0 && W.strike != LastThunder && LastWeatherSample < W.thunderAt && Now >= W.thunderAt)
    {
        LastThunder = W.strike;
        Play({Dhaka::Audio::Thunder, Outdoors ? .62f : .27f, false, "thunder"});
    }
    LastWeatherSample = Now;
    if (!Outdoors || (W.rain < .045f && W.flash < .005f && Game.player.spray.empty() &&
                      Game.scene.runoff.empty() && Game.scene.splashes.empty()))
    {
        Precipitation->SetVisibility(false);
        BoltStrike = -1;
        return;
    }

    int32 Num = 0;
    const FVector Eye = Camera->GetActorLocation();
    auto Line = [&](FVector A, FVector B, float Width, FLinearColor Bottom, FLinearColor Top)
    {
        if (Num >= MaxQuads * 4)
            return;
        const FVector Side = FVector::CrossProduct(B - A, (A + B) * .5 - Eye).GetSafeNormal() * Width;
        WeatherVertices[Num] = A - Side;
        WeatherVertices[Num + 1] = A + Side;
        WeatherVertices[Num + 2] = B + Side;
        WeatherVertices[Num + 3] = B - Side;
        WeatherColors[Num++] = Bottom;
        WeatherColors[Num++] = Bottom;
        WeatherColors[Num++] = Top;
        WeatherColors[Num++] = Top;
    };

    if (W.flash > .013f)
    {
        const int32 Seed = int32(Dhaka::weatherSeed(W.strike) % 200000);
        if (BoltStrike != W.strike)
        {
            BoltStrike = W.strike;
            const auto Ahead = Game.scene.camera.Forward.flat().unit();
            const auto Point = Game.avatar.center + Ahead * (64 + 28 * WeatherRandom(Seed)) +
                               Ahead.side() * (WeatherRandom(Seed + 21) - .5f) * 24;
            BoltOrigin = Axis(Dhaka::at(Point, 25));
        }
        const FLinearColor Glow(.72f, .84f, 1.f, FMath::Min(.94f, W.flash * 1.5f));
        FVector A = BoltOrigin;
        for (int32 I = 0; I < 12; ++I)
        {
            FVector B = A + FVector((WeatherRandom(Seed + 2 * I) - .5f) * 220,
                                    (WeatherRandom(Seed + 2 * I + 1) - .5f) * 290, -195);
            Line(A, B, 5.8f - .27f * I, Glow, Glow);
            if (I == 3 || I == 6)
            {
                FVector C = B + FVector(-178, I == 3 ? 231 : -197, -235);
                FVector D = C + FVector(32, I == 3 ? 154 : -205, -315);
                Line(B, C, 2.1f, Glow, Glow);
                Line(C, D, 1.2f, Glow, FLinearColor::Transparent);
            }
            A = B;
        }
    }

    // Use one bounded mesh for the rain, falling streams and spray.
    // The landing rings stay in the road material on both profiles.
    const bool Sparse = Game.performanceMode || ReducedEffects;
    const int32 ImpactLimit = Num + (Sparse ? 96 : 192) * 4;
    auto Burst = [&](Dhaka::V3 Ground, float Strength, float Age, int32 Seed)
    {
        if (Age >= .67f)
            return;
        const int32 Count = (Sparse ? 3 : 5) + int32(Strength * 4);
        for (int32 I = 0; I < Count && Num < ImpactLimit; ++I)
        {
            int32 Key = Seed + I * 61;
            float T = Age / (.46f + .21f * WeatherRandom(Key));
            if (T >= 1)
                continue;
            auto Radial = Dhaka::forward(360 * WeatherRandom(Key + 1));
            auto Travel = Radial * ((.033f + .093f * Strength) * (.5f + .5f * WeatherRandom(Key + 2)));
            float Height = (.018f + .073f * Strength) * (.52f + .48f * WeatherRandom(Key + 3));
            auto Drop = [&](float U)
            {
                return Axis(Ground + Dhaka::at((Travel + W.wind * (.042f * U)) * U,
                                                .003f + 4 * Height * U * (1 - U)));
            };
            Line(Drop(T), Drop(FMath::Max(0.f, T - .24f)), .44f + .46f * Strength,
                 FLinearColor(.68f, .85f, .94f, (.42f + .4f * Strength) * (1 - T*T)), FLinearColor::Transparent);
        }
    };
    for (const auto& Hit : Game.scene.splashes)
        Burst(Hit.ground, Hit.strength, Hit.age, Hit.seed);
    for (const auto& Stream : Game.scene.runoff)
    {
        if (Num >= ImpactLimit)
            break;
        if ((Stream.ground.flat() - View.Position.flat()).dot(View.Forward.flat()) < .15f)
            continue;
        int32 Count = 1 + int32(Stream.flow * (Sparse ? 3 : 6));
        for (int32 I = 0; I < Count; ++I)
        {
            float T = (I + Stream.phase) / Count;
            float Tail = FMath::Max(0.f, T - (.24f + .68f * Stream.flow) / Count);
            float Width = (.25f + .42f * Stream.flow) * (.68f + .32f * WeatherRandom(Stream.seed + I));
            Line(Axis(Stream.drop(T)), Axis(Stream.drop(Tail)), Width,
                 FLinearColor(.59f, .8f, .91f, .18f + .38f * Stream.flow),
                 FLinearColor(.42f, .68f, .78f, .21f * Stream.flow));
        }
        Burst(Stream.ground, Stream.flow * (.55f + .45f * FMath::Min(1.f, Stream.depth / 12)),
              Stream.phase, Stream.seed);
    }

    // Thin trails behind wet tyres broaden into fans of ballistic droplets
    // in standing water. Reserve most of the shared quad budget for rain.
    const int32 SprayLimit = Num + (Sparse ? 96 : 288) * 4;
    for (const auto& Jet : Game.player.spray)
    {
        if (Num >= SprayLimit)
            break;
        if ((Jet.wheel - Game.scene.camera.Position.flat()).dot(Game.scene.camera.Forward.flat()) < .1f)
            continue;
        const int32 Count = 2 + int32(Jet.strength * (Sparse ? 4 : 10));
        for (int32 I = 0; I < Count; ++I)
        {
            int32 Seed = Jet.seed * 31 + I * 109;
            float Age = FMath::Frac(Game.scene.seconds * (3 + WeatherRandom(Seed)) + WeatherRandom(Seed + 1));
            float Spread = Jet.reach * (.42f + .58f * WeatherRandom(Seed + 2));
            auto Drift = Jet.outward * Spread + Jet.backward * (.12f + .62f * Spread * WeatherRandom(Seed + 3));
            float Rise = (.023f + .19f * Jet.strength) * (.35f + .65f * WeatherRandom(Seed + 4));
            auto Point = [&](float T)
            {
                return Axis(Dhaka::at(Jet.wheel + (Drift + W.wind * (.11f * T)) * T,
                                      Jet.floor + .009f + 4 * Rise * T * (1 - T)));
            };
            FLinearColor Foam(.63f, .73f, .79f, (.23f + .54f * Jet.strength) * (1 - Age));
            Line(Point(Age), Point(FMath::Max(0.f, Age - .22f)), .35f + .62f * Jet.strength,
                 Foam, FLinearColor::Transparent);
        }
    }

    if (W.rain >= .045f)
    {
        using namespace Dhaka;
        const FLinearColor RainColor(.56f, .73f, .83f, 1);
        const auto Near = Game.scene.camera.Position.flat() + Game.scene.camera.Forward.flat().unit() * 3.4f;
        const int32 X = FMath::FloorToInt(Near.X / 5), Y = FMath::FloorToInt(Near.Y / 5);
        // Thin the tail of each cell's deterministic sequence. The first
        // drops keep their trajectory through a switch to reduced effects.
        const int32 Drops = FMath::CeilToInt(W.rain * (Game.performanceMode ? 67 : Sparse ? 90 : 173));
        const auto Air = W.wind * .78f;
        for (int32 I = X - 1; I <= X + 1; ++I)
            for (int32 J = Y - 1; J <= Y + 1; ++J)
                for (int32 K = 0; K < Drops; ++K)
                {
                    int32 Seed = ((I + 1024) * 31337 + (J + 1024) * 827) ^ (K * 2939);
                    float Life = Game.scene.seconds * (1.33f + .5f * WeatherRandom(Seed + 9)) + WeatherRandom(Seed);
                    int32 Cycle = FMath::FloorToInt(Life);
                    float Phase = Life - Cycle;
                    Seed += int32(uint32_t(Cycle) % 99991u) * 131;
                    V2 Ground{(I + WeatherRandom(Seed + 2)) * 5, (J + WeatherRandom(Seed + 6)) * 5};
                    float Depth = (Ground - Game.scene.camera.Position.flat()).dot(Game.scene.camera.Forward.flat());
                    if (Depth < .36f || FMath::Abs((Ground - Near).dot(Game.scene.right)) > .8f + .8f * Depth)
                        continue;
                    if (Phase < .83f)
                    {
                        float Height = (1 - Phase / .83f) * 4.5f;
                        if (Height < .8f && Covered(Game, Ground))
                            continue;
                        // Ease the endpoint onto the actual raised tile. Only
                        // the last part of the fall needs a street query.
                        float Floor = Height < .32f ? Game.city.streetHeight(Ground) *
                                                      (1 - FMath::SmoothStep(0.f, .32f, Height)) : 0.f;
                        auto Foot = Axis(at(Ground - Air * Height, Floor + Height));
                        const float Length = .13f + .16f * WeatherRandom(Seed + 15);
                        auto Tail = Axis(at(Ground - Air * (Height + Length), Floor + Height + Length));
                        FLinearColor Tint = RainColor;
                        Tint.A = (.17f + .30f * W.rain) * FMath::SmoothStep(.36f, .9f, Depth);
                        Line(Foot, Tail, .20f + .10f * WeatherRandom(Seed + 23), Tint, FLinearColor::Transparent);
                    }
                    else if (K % 2 == 0 && Depth < 8 && !Covered(Game, Ground))
                    {
                        // Two droplets break away from the impact, spreading
                        // farther in a flooded gutter than on a dry crown.
                        const Street* Tile;
                        float Floor = Game.city.streetHeight(Ground, &Tile);
                        float Pool = Tile ? FMath::SmoothStep(0.f, 12.f, Tile->waterDepth(Ground, W)) : 0.f;
                        float T = (Phase - .83f) / .17f;
                        float Size = (.67f + .33f * WeatherRandom(Seed + 14)) * (1.f + .54f * Pool);
                        auto Across = forward(180 * WeatherRandom(Seed + 21));
                        float Alpha = (.54f + .39f * W.rain) * (1 - T*T) * FMath::SmoothStep(.36f, .9f, Depth);
                        FLinearColor Tint(.73f, .90f, .96f, Alpha);
                        for (int32 Side : {-1, 1})
                        {
                            V2 Drift = (Across * (.047f * Side) + Air * .018f) * Size;
                            float Rise = (.015f + .014f * WeatherRandom(Seed + 24 + Side)) * Size;
                            auto Drop = [&](float Age)
                            {
                                return Axis(at(Ground + Drift * Age, Floor + .003f + 4 * Rise * Age * (1 - Age)));
                            };
                            Line(Drop(T), Drop(FMath::Max(0.f, T - .27f)), .52f * Size, Tint,
                                 FLinearColor::Transparent);
                        }
                    }
                }
    }
    Precipitation->SetVisibility(Num > 0);
    if (Num > 0)
    {
        for (; Num < WeatherVertices.Num(); ++Num)
        {
            WeatherVertices[Num] = Eye;
            WeatherColors[Num] = FLinearColor::Transparent;
        }
        Precipitation->UpdateMeshSection_LinearColor(0, WeatherVertices, {}, {}, WeatherColors, {}, false);
    }
}
