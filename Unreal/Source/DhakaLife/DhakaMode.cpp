#include "DhakaMode.h"
#include "Atmosphere.h"
#include "BoundaryRoutes.h"
#include "Palette.h"
#include "Stage.h"
#include "AnimationPreview.h"
#include "InteriorPreview.h"
#include "GuidePreview.h"
#include "TrafficPreview.h"
#include "VehicleArt.h"
#include "InterfaceArt.h"
#include "Rickshaw.h"
#include "Soundscape.h"
#include "UnrealClient.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Audio.h"
#include "AudioDeviceManager.h"
#include "AudioMixerDevice.h"
#include "AssetCompilingManager.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include <filesystem>
#include <stdexcept>
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

static constexpr int32 DistrictFrames = 110;
// Road 5 uses distances along and across the street and a relative turn.
// Other districts use map metres east and south and an absolute yaw.
// Keep these inspections separate from the timed G1 walk and drive.
struct FStreetView
{
    const TCHAR* Name;
    float X, Z, Height, Turn, Pitch, Size;
    bool Map = false;
    int Shoulder = 0;
    bool Feet = false;
    bool Driver = false;

    Dhaka::V2 Target() const
    {
        return Map ? Dhaka::V2{X, Z} * Dhaka::Units : Dhaka::Banasree::street(X, Z);
    }
};
// West off Johnson Road at (1172,9692). For the last pairs X/Z are
// player positions. Keep the regular follow camera and its clearance.
static constexpr FStreetView MarketViews[] = {
    {TEXT("Johnson Road"), 1174, 9677, .70f, 178, -9, .88f, true},
    {TEXT("At the turn"), 1155, 9692, .65f, -85, -9, .60f, true},
    {TEXT("Into the lane"), 1121, 9694, .62f, -90, -9, .60f, true},
    {TEXT("North shops"), 1116, 9687, .59f, -31, -9, .395f, true},
    {TEXT("South shops"), 1125, 9700, .59f, 136, -9, .47f, true},
    {TEXT("Back to Johnson"), 1149, 9692, .62f, 85, -8, .77f, true},
    {TEXT("Corner return"), 1156, 9681, .68f, 19, -10, .45f, true},
    {TEXT("Road 5 row"), 53, -12, .96f, -45, -7, 1.18f},
    {TEXT("Johnson left"), 1166, 9683, 0, -25, 0, .56f, true, -1},
    {TEXT("Johnson right"), 1166, 9683, 0, -25, 0, .56f, true, 1},
    {TEXT("North left"), 1121, 9691, 0, -65, 0, .56f, true, -1},
    {TEXT("North right"), 1121, 9691, 0, -65, 0, .56f, true, 1},
    {TEXT("South left"), 1117, 9697, 0, 111, 0, .56f, true, -1},
    {TEXT("South right"), 1117, 9697, 0, 111, 0, .56f, true, 1},
};
// Road 5 and an unpinned block on Road 7. Keep the same lenses for
// the original ground floors, the new entrances and the unlettered pass.
static constexpr FStreetView EntranceViews[] = {
    {TEXT("Road 5 west"), 30.37f, -11, .71f, -82, -8, .69f},
    {TEXT("Road 5 gate"), 52.86f, -12, .67f, -99, -7, .69f},
    {TEXT("Road 5 east"), 78.38f, -15, .73f, -96, -5, .61f},
    {TEXT("Road 5 row"), 53, -12, .96f, -45, -7, 1.18f},
    {TEXT("Road 5 return"), 53, -12, .91f, -130, -7, 1.13f},
    {TEXT("Tea corner"), 79.6f, 15, .53f, 84, -4, .71f},
    {TEXT("Road 7 west"), 3114, 4316, .65f, -12, -6, .54f, true},
    {TEXT("Road 7 east"), 3134, 4318, .65f, 39, -6, .59f, true},
    {TEXT("Road 7 row"), 3126, 4319, .93f, -12, -7, .91f, true},
};
// The first eleven studies use the same residents and the existing
// street cameras. Leave the last three street groups entirely in place.
static constexpr FStreetView PeopleViews[] = {
    {TEXT("Tiled gate"), 52.86f, -9, .235f, -90, 4, .228f},
    {TEXT("Shital counter"), 79.6f, 13.5f, .307f, 90, 3, .146f},
    {TEXT("Uttara stop"), 31.6f, -7083.8f, .235f, -86, 5, .228f, true},
    {TEXT("In conversation"), 52.86f, -9, .334f, -90, 2, .126f},
    {TEXT("Under the awning"), 79.6f, 13.5f, .328f, 90, 2, .124f},
    {TEXT("Waiting seated"), 32.4f, -7083.8f, .182f, -86, 8, .205f, true},
    {TEXT("Down the street"), 52.86f, -9, .235f, -9, 2, 1.75f},
    {TEXT("Approaching"), 52.86f, -9, .235f, -9, 2, 1.04f},
    {TEXT("Nearby"), 52.86f, -9, .235f, -9, 2, .56f},
    {TEXT("Distant mesh"), 52.86f, -9, .34f, -90, 2, .077f},
    {TEXT("Detailed mesh"), 52.86f, -9, .34f, -90, 2, .077f},
    {TEXT("Old Dhaka tea"), 617.85f, 9715.44f, .25f, 141, 25, .34f, true},
    {TEXT("Gulshan gate"), 1745.10f, 777.30f, .24f, -85, 6, .36f, true},
    {TEXT("Hatirjheel gate"), 1044.16f, 3840.07f, .24f, 71, 7, .36f, true},
};

// A still-life test, isolated from play and the timed route. Keep the
// district, traffic, weather and lighting. Clear pedestrians and their
// attachments together before placing the subjects at the focal plane.
static void NeighbourStudy(Dhaka::Game& Game, int Shot)
{
    using namespace Dhaka;
    auto& Scene = Game.scene;
    Scene.animations.clear();
    std::erase_if(Scene.draws, [](const Draw& D)
    {
        return D.character || D.actorKey.first != Role::Player || D.Id == GroceryBag ||
               (D.Id >= 27 && D.Id <= 29) || (D.Id >= 903 && D.Id <= 906);
    });
    const auto& View = PeopleViews[Shot];
    const bool Seated = Shot == 5;
    const float Scale = .195f;
    const float Yaw = Game.avatar.yaw;
    constexpr int Residents[] = {0, 69, 45};
    constexpr int Others[] = {59, 138, 9};
    for (int Slot = 0; Slot < (Shot < 6 ? 3 : 1); ++Slot)
    {
        const int Id = Shot >= 6 ? Residents[1] : Shot == 3 || Shot == 4 ? Others[Slot] : Residents[(Slot + Shot) % 3];
        const auto& Citizen = Game.population.people.at(Id);
        const ActorKey Key{Seated ? Role::Customer : Role::Resident, Id};
        const float Gap = Seated ? .189f : Shot == 1 || Shot == 3 || Shot == 4 ? .124f : .164f;
        const float Offset = Shot >= 6 ? 0 : Slot - 1;
        const V2 Point = View.Target() + forward(Yaw).side() * (Offset * Gap);
        const V3 Feet = at(Point, PavingHeight + .004f);
        const float Angle = Yaw + Offset * 12 + (Shot >= 6 ? 14 : 0);
        if (Seated)
            Scene.draw(RoomLayout::Chair, Feet, Angle, {Scale, 1.12f * Scale, Scale});
        const auto Start = Scene.draws.size();
        Scene.actor(Key, Citizen.design, Feet, Angle, Scale, Seated ? Clip::Sit : Clip::Idle, Id);
        // Suppress spontaneous phone, bag and weather props in portraits.
        Scene.draws.resize(Start + 1);
        auto& Pose = Scene.animations.at(Key);
        const float Lean = Pose.lean;
        Pose = {};
        Pose.visible = true;
        Pose.origin = Pose.target = Feet;
        Pose.yaw = Angle;
        Pose.clip = Seated ? Clip::Sit : Clip::Idle;
        Pose.lean = Lean;
        Pose.smile = Shot == 1 || Shot == 3 ? .85f : .18f;
        Pose.speech = Shot == 1 && Slot == 1 ? .91f : 0;
        Pose.blink = Shot == 4 && Slot == 1 ? 1 : 0;
        Pose.eyeSide = Shot == 2 ? -.23f : 0;
    }
}

// Controlled G41 studies. Keep these out of the timed route.
static constexpr FStreetView ClothingViews[] = {
    {TEXT("Four neighbours"), 52.86f, -9, .221f, -90, 4, .245f},
    {TEXT("From behind"), 52.86f, -9, .221f, -90, 4, .245f},
    {TEXT("Turning with groceries"), 52.86f, -9, .221f, -90, 4, .245f},
    {TEXT("Orna and headscarf"), 52.86f, -9, .221f, -90, 4, .218f},
    {TEXT("Back folds"), 52.86f, -9, .221f, -90, 4, .218f},
    {TEXT("Opposite stride"), 52.86f, -9, .221f, -90, 4, .218f},
    {TEXT("Seated hems"), 52.86f, -9, .177f, -90, 9, .205f},
    {TEXT("Sari and panjabi"), 52.86f, -9, .221f, -90, 4, .224f},
    {TEXT("Pedal up"), 52.86f, -9, .256f, -90, 4, .29f},
    {TEXT("Pedal down"), 52.86f, -9, .256f, -90, 4, .29f},
    {TEXT("One canopy"), 52.86f, -9, .27f, -90, 2, .286f},
    {TEXT("Canopy turn"), 52.86f, -9, .27f, -90, 2, .286f},
    {TEXT("Sandal and shoe"), 52.86f, -9, .112f, -90, 12, .117f},
    PeopleViews[11], PeopleViews[12], PeopleViews[13]
};

static void ClothingStudy(Dhaka::Game& Game, int Shot)
{
    using namespace Dhaka;
    auto& Scene = Game.scene;
    Scene.animations.clear();
    std::erase_if(Scene.draws, [](const Draw& D)
    {
        return D.character || D.actorKey.first != Role::Player || D.Id == GroceryBag ||
               (D.Id >= 27 && D.Id <= 29) || (D.Id >= 903 && D.Id <= 906);
    });
    const auto Origin = ClothingViews[Shot].Target();
    const float Yaw = Game.avatar.yaw;
    if (Shot == 8 || Shot == 9)
    {
        const auto Body = Scene.draws.size();
        Scene.drawVehicle(21, Origin, forward(Yaw + 104), Rickshaw::Scale, {}, 0);
        const ActorKey Driver{Role::Rider, -1};
        Rickshaw::rider(Scene, Body, Driver, Rickshaw::HireDriver, Clip::Pedal);
        Scene.animations.at(Driver).phase = Shot == 8 ? .18f : .68f;
        Rickshaw::rider(Scene, Body, {Role::Customer, 94}, Game.population.people.at(94).design, Clip::Sit, 94);
        return;
    }
    constexpr int Lineup[][4] = {{29, 19, 66, 59}, {66, 76, 22}, {55, 22, 94},
                                 {119, 69, 94}, {76, 29}, {19, 29}};
    const bool Pair = Shot == 10 || Shot == 11;
    const bool Seated = Shot == 6;
    const bool Walking = Shot == 2 || Shot == 3 || Shot == 5 || Shot == 7 || Pair;
    const int Group = Shot < 3 ? 0 : Shot < 6 ? 1 : Seated ? 2 : Shot == 7 ? 3 : Pair ? 4 : 5;
    const int Count = Group == 0 ? 4 : Group >= 4 ? 2 : 3;
    const float Gap = Pair ? .121f : Seated ? .191f : Shot == 12 ? .139f : .162f;
    const float Turn = Shot == 1 || Shot == 4 ? 180 : Shot == 2 ? 54 : Shot == 11 ? 134 : Shot == 5 ? -29 : 0;
    for (int Slot = 0; Slot < Count; ++Slot)
    {
        const int Id = Lineup[Group][Slot];
        const ActorKey Key{Seated ? Role::Customer : Role::Walker, Id};
        const float Offset = Slot - .5f * (Count-1);
        const float Angle = Yaw + Turn;
        const V3 Feet = at(Origin + forward(Pair ? Angle : Yaw).side() * (Gap * Offset), PavingHeight + .004f);
        constexpr float Scale = .195f;
        if (Seated)
            Scene.draw(RoomLayout::Chair, Feet, Angle, {Scale, 1.12f * Scale, Scale});
        Performance Act;
        Act.groceries = (Group == 0 && Slot == 3) || (Shot == 5 && Slot == 2);
        Scene.actor(Key, Game.population.people.at(Id).design, Feet, Angle, Scale,
                    Walking ? Clip::Walk : Seated ? Clip::Sit : Clip::Idle, Id, Act);
        auto& Pose = Scene.animations.at(Key);
        Pose.walk = Walking ? 1 : 0;
        Pose.phase = Shot == 5 || Shot == 11 ? .71f : .21f;
        if (Pair && Slot == 0 && Game.sim.weather.rain > .4f)
        {
            Pose.carry = Carry::Umbrella;
            Scene.draw(904, Feet).actorKey = Key;
        }
    }
}

// G39. The last two cameras use the Road 5 replay windshield offset.
static constexpr FStreetView UtilityViews[] = {
    {TEXT("West pole"), 22, -7.55f, 1.15f, -60, -12, .56f},
    {TEXT("Stair drop"), 35.9f, -10, .64f, -116, -6, .47f},
    {TEXT("Four meters"), 44.88f, -11.8f, .298f, -101, 8, .157f},
    {TEXT("Gate roofline"), 52, -13, 3.58f, -86, -56, .89f},
    {TEXT("Open span"), 59, -9, 1.04f, -105, -9, .78f},
    {TEXT("Garden meters"), 71.55f, -14.1f, .319f, -69, 17, .136f},
    {TEXT("Planted grille"), 80, -12, .77f, -51, -8, .83f},
    {TEXT("Tea sign"), 79.6f, 15, .66f, 108, -4, .75f},
    {TEXT("Waiting shade"), 87, 10, .77f, 59, -6, .84f},
    {TEXT("East pole"), 122, -7.55f, 1.18f, -97, -9, .56f},
    {TEXT("Drive east"), 13, -1.65f, 0, 0, 3, 1, false, 0, false, true},
    {TEXT("Drive west"), 126, 1.65f, 0, 180, 3, 1, false, 0, false, true},
};
// G38. Low views of the walking surface and normal approaches from
// opposite ends of the street. Keep lenses identical across art passes.
static constexpr FStreetView EdgeViews[] = {
    {TEXT("Gate west"), 51.8f, -8.4f, .13f, -59, 26, .46f},
    {TEXT("Gate east"), 51.8f, -8.4f, .13f, -129, 26, .46f},
    {TEXT("Gate step"), 51.1f, -11.4f, .11f, -94, 22, .22f},
    {TEXT("Drain join"), 51, -6.2f, .06f, -47, 38, .29f},
    {TEXT("Screened stair"), 30.2f, -8.2f, .11f, -61, 30, .43f},
    {TEXT("Planted shoulder"), 78.38f, -11, .11f, -67, 36, .39f},
    {TEXT("Tea approach"), 79.6f, 10, .095f, 129, 35, .51f},
    {TEXT("Tea return"), 79.6f, 11.5f, .09f, 60, 20, .34f},
    {TEXT("Walk east"), 44, -8.5f, 0, -6, 0, .54f, false, 1},
    {TEXT("Walk west"), 62, -8.5f, 0, -171, 0, .54f, false, -1},
    {TEXT("Cross to tea"), 79.6f, -6, 0, 90, 0, .61f, false, 1},
    {TEXT("Cross home"), 52.86f, 6, 0, -90, 0, .61f, false, -1},
    {TEXT("Ramp contact"), 52.86f, -3.84f, .07f, -115, 14, .15f, false, 0, true},
    {TEXT("Lid contact"), 52.86f, -6.1f, .09f, -75, 19, .15f, false, 0, true},
    {TEXT("Brick contact"), 30.1f, -9.3f, .09f, -104, 20, .15f, false, 0, true},
};
static constexpr FStreetView PavementViews[] = {
    {TEXT("Gate"), 52.86f, -5, .12f, -64, 24, .68f},
    {TEXT("Drain"), 46, -6.1f, .06f, -41, 32, .25f},
    {TEXT("Fruit"), 95, -11.88f, .27f, -62, 14, .46f},
    {TEXT("Supplies"), 114, -11.88f, .13f, -102, 29, .36f},
    {TEXT("Transformer"), 22, -7.55f, .91f, -66, -8, .53f},
    {TEXT("Span"), 57, -8, 1.03f, -132, -4, .66f},
    {TEXT("Scaffold"), 114, -16, 1.35f, -32, 32, 1.9f},
    {TEXT("OldDhaka"), 565.057f, 9516.625f, .91f, -10, -6, .63f, true},
    {TEXT("Gulshan"), 1511.843f, 915.307f, .12f, 151, 27, .61f, true},
    {TEXT("Hatirjheel"), 858.367f, 3563.061f, .08f, 90, 27, .56f, true},
    {TEXT("Keraniganj"), -2284.958f, 12312.844f, .19f, -114, 21, .52f, true},
};
static constexpr FStreetView BuildingViews[] = {
    {TEXT("Frame"), 114, -20, 2.18f, -30, 23, 2.28f},
    {TEXT("Bamboo"), 114, -16, 2.87f, -102, 16, .82f},
    {TEXT("Plaster"), -45, -12, 1.58f, -63, 5, .74f},
    {TEXT("Garden"), 53, -13, 1.94f, -70, 10, .81f},
    {TEXT("West"), 75, 0, 1.35f, 180, 25, 3.45f},
    {TEXT("Deck"), 114, -25, 3.54f, -139, 37, 1.46f},
    {TEXT("Terrace"), 53, -22, 3.82f, -58, 32, 1.42f},
    {TEXT("Laundry"), -45, -22, 2.74f, -34, 28, 1.54f},
    {TEXT("OldDhaka"), 480.96f, 9382.27f, 3.28f, 276, 8, .68f, true},
    {TEXT("Gulshan"), 1723.1f, 1009.56f, 5.3f, 151, 14, 2.14f, true},
    {TEXT("Hatirjheel"), 969.0f, 3400.1f, 5.22f, 173, 26, 2.65f, true},
    {TEXT("Keraniganj"), -1724.03f, 11441.74f, 2.02f, 230, 13, 1.73f, true},
};
// Five pavement kiosks on .36 half-width streets. The first camera in
// each pair sits .19 beyond the opposite kerb. Approach obliquely to
// check the blade signs and stock against the shutter and rear wall.
static constexpr FStreetView ShopLifeViews[] = {
    {TEXT("A"), 849.802f, 9852.305f, .36f, -91.169f, -3, .623f, true},
    {TEXT("B"), -2929.737f, -3220.694f, .36f, -98.746f, -3, .623f, true},
    {TEXT("C"), 1463.806f, 3945.550f, .36f, 90.790f, -3, .623f, true},
    {TEXT("D"), 559.152f, 9678.798f, .36f, -173.481f, -3, .623f, true},
    {TEXT("E"), 1566.488f, 422.755f, .36f, 170.036f, -3, .623f, true},
    {TEXT("A detail"), 849.802f, 9852.305f, .36f, -110, -2, .407f, true},
    {TEXT("B detail"), -2929.737f, -3220.694f, .36f, -80, -2, .407f, true},
    {TEXT("C detail"), 1463.806f, 3945.550f, .36f, 74, -2, .407f, true},
    {TEXT("D detail"), 559.152f, 9678.798f, .36f, -192, -2, .407f, true},
    {TEXT("E detail"), 1566.488f, 422.755f, .36f, 188, -2, .407f, true},
    {TEXT("Road 5"), 79.6f, 15, .53f, 84, -4, .71f},
    {TEXT("Counter"), 79.6f, 13.5f, .307f, 90, 3, .165f},
    {TEXT("Right face"), -2929.737f, -3220.694f, .49f, -157, -7, .32f, true},
    {TEXT("Left face"), 1566.488f, 422.755f, .49f, 228, -7, .32f, true},
};
static constexpr FStreetView ShopViews[] = {
    {TEXT("Guide"), 3185.147f, 4270.113f, .49f, 188, -4, .61f, true},
    {TEXT("Florist"), 3139.361f, 4216.237f, .38f, 99, -3, .47f, true},
    {TEXT("OldDhaka"), 585.817f, 9587.833f, .38f, 350, -3, .54f, true},
    {TEXT("Textiles"), 523.238f, 9658.729f, .37f, 184, 1, .53f, true},
    {TEXT("Tong"), 1508.801f, 3639.667f, .41f, 107, 9, .40f, true},
    {TEXT("Pharmacy"), 1564.314f, 720.57f, .36f, -9, -3, .41f, true},
    {TEXT("Coaching"), 1368.106f, 711.669f, .36f, 349, -3, .41f, true},
    {TEXT("Cycles"), 2272.128f, 7892.223f, .36f, 12, -3, .39f, true},
    {TEXT("Flowers"), 577.426f, 1254.037f, .36f, 23, -3, .41f, true},
    {TEXT("Sari"), 1904.593f, 1089.746f, .36f, 255, -3, .41f, true},
};
static constexpr FStreetView TrafficViews[] = {
    {TEXT("Banasree"), 3813.48f, 4134.89f, .24f, -28, 20, .72f, true},
    {TEXT("Lalbagh"), -1853.76f, 9495.07f, .23f, 166, 16, .62f, true},
    {TEXT("Stand"), 7.22f, -7087.66f, .24f, -66, 16, .68f, true},
    {TEXT("Boarding"), 24.58f, -7083.8f, .32f, -86, 8, .35f, true},
    {TEXT("Filter"), 23.7f, -7102.95f, .25f, 69, 34, .59f, true},
    {TEXT("Depart"), 23.4f, -7081.0f, .30f, 18, 34, 1.10f, true},
    {TEXT("School"), 1886.91f, 1572.31f, .25f, -63, 21, .52f, true},
};
static constexpr FStreetView IdentityViews[] = {
    {TEXT("Banasree"), 3185.835f, 4253.419f, 0.762f, 108, -6, .8f, true},
    {TEXT("Banasree"), 3190.737f, 4253.767f, 0.715f, 285, -4, .8f, true},
    {TEXT("Old Dhaka"), 513.049f, 9645.325f, 0.702f, -86, -6, .8f, true},
    {TEXT("Old Dhaka"), 550.676f, 9677.730f, 0.635f, -134, -4, .8f, true},
    {TEXT("Gulshan"), 1598.032f, 935.999f, 0.738f, 163, -5, .8f, true},
    {TEXT("Gulshan"), 1561.638f, 872.150f, 0.705f, 164, -4, .8f, true},
    {TEXT("Hatirjheel"), 1189.354f, 3944.557f, 0.455f, -116, 4, .8f, true},
    {TEXT("Hatirjheel"), 1293.169f, 3754.926f, 0.558f, -97, 6, .8f, true},
};
// The last four sightlines start at sedan eye height over the asphalt.
// Use a free lens without a car body for these inspections.
static constexpr FStreetView SkylineViews[] = {
    {TEXT("Agargaon"), -1816, 3112, 2.45f, 126, 10, 2.28f, true},
    {TEXT("Farmgate"), -731, 5387, 2.64f, 175, 6, 1.7f, true},
    {TEXT("Mohakhali"), -152, 2256, 1.48f, -146, -5, 1.9f, true},
    {TEXT("Uttara"), -2682.65f, -8267.5f, 1.38f, 103, -6, 1.78f, true},
    {TEXT("Malibag"), 1382.61f, 5563.62f, .29f, 124, 13, 1.39f, true},
    {TEXT("Bangshal"), 672, 9460, 3.1f, -33, -16, 2.44f, true},
    {TEXT("Hatirjheel"), 934, 4329, .61f, -13, 9, 2.42f, true},
    {TEXT("Rokeya"), -2308.5f, 1455, .29f, 158.54f, 0, 1.45f, true},
    {TEXT("Kurmitola"), -798.49f, 856.21f, .29f, 9.98f, 0, 2.66f, true},
    {TEXT("Tongi"), 777.75f, -10049.03f, .28f, 7.43f, 0, 1.29f, true},
    {TEXT("Modhubag"), 933.5f, 4329, .29f, -60.33f, 0, 1.68f, true},
};
// Stop the simulation at the same local hour in fair weather and rain.
// The two cricket angles sample the delivery and its return.
static constexpr FStreetView LifeViews[] = {
    {TEXT("Gulshan school"), 1882.46f, 1566.20f, .21f, 89, 27, .31f, true},
    {TEXT("Banasree school"), 3402.24f, 4057.90f, .21f, 96, 27, .34f, true},
    {TEXT("Gulshan office"), 1353.25f, 1104.21f, .25f, -131, 8, .38f, true},
    {TEXT("Motijheel office"), 2194.48f, 7919.06f, .25f, 119, 9, .4f, true},
    {TEXT("Gulshan gate"), 1745.10f, 777.30f, .24f, -85, 6, .36f, true},
    {TEXT("Hatirjheel gate"), 1044.16f, 3840.07f, .24f, 71, 7, .36f, true},
    {TEXT("Old Dhaka tea"), 617.85f, 9715.44f, .25f, 141, 25, .34f, true},
    {TEXT("Rampura tea"), 2031.57f, 4133.20f, .25f, -9, 30, .34f, true},
    {TEXT("Banasree cricket"), 3751.48f, 3623.40f, .19f, -18, 12, .32f, true},
    {TEXT("Old Dhaka cricket"), 625.87f, 9416.66f, .21f, 169, 21, .73f, true},
    {TEXT("Hatirjheel walk"), 1463.09f, 3804.55f, .23f, 153, 7, .34f, true},
    {TEXT("Amphitheatre walk"), 1580.73f, 2854.81f, .23f, -118, 7, .34f, true},
};
static constexpr int32 LifeMinutes[][2] = {
    {460,81100}, {535,81175}, {680,82760}, {1010,67250}, {970,67210}, {1090,71650}
};
static_assert(std::size(LifeViews) == 2 * std::size(LifeMinutes));

static constexpr FStreetView AtmosphereViews[] = {
    {TEXT("Gulshan at dawn"), 1598.032f, 935.999f, .738f, 163, -5, .8f, true},
    {TEXT("Hatirjheel at dawn"), 1189.354f, 3944.557f, .455f, -116, 4, .8f, true},
    {TEXT("Banasree garden"), 3195.788f, 4244.257f, .252f, 29, 13, .27f, true},
    {TEXT("Hatirjheel rail"), 1129.471f, 3881.966f, .27f, 89, 5, .33f, true},
    {TEXT("Gulshan krishnachura"), 1589.487f, 848.907f, 1.23f, 145, -13, 1.18f, true},
    {TEXT("Gulshan bench"), 1603.718f, 1059.786f, .13f, 9, 4, .193f, true},
    {TEXT("Banasree bench"), 3311.331f, 4283.951f, .16f, -3, 9, .215f, true},
    {TEXT("Banasree gutter"), 3172.782f, 4243.080f, .043f, 61, 28, .36f, true},
    {TEXT("Old Dhaka evening"), 513.049f, 9645.325f, .702f, -86, -6, .8f, true},
    {TEXT("Old Dhaka market"), 674.784f, 9562.270f, .37f, -58, 3, .55f, true},
    {TEXT("Old Dhaka after closing"), 513.049f, 9645.325f, .702f, -86, -6, .8f, true},
    {TEXT("Closed market"), 674.784f, 9562.270f, .37f, -58, 3, .55f, true},
};
static constexpr int32 AtmosphereMinutes[][2] = {
    {353200,69520}, {460,56620}, {660,84180}, {970,67210}, {1180,47260}, {1350,47430}
};
static_assert(std::size(AtmosphereViews) == 2 * std::size(AtmosphereMinutes));

// Repeat the same two lenses at dawn, noon, sunset and night. Look west
// along Road 5 and over the water from the G18 Hatirjheel promenade.
static constexpr FStreetView RoadView{TEXT("Road 5"), 66, -3, .41f, 180, -5, .56f};
static constexpr FStreetView BankView{TEXT("Hatirjheel"), 1189.354f, 3944.557f, .67f, -105, -6, .8f, true};
static constexpr FStreetView DistanceViews[] = {
    RoadView, BankView, RoadView, BankView, RoadView, BankView, RoadView, BankView
};
static constexpr int32 DistanceMinutes[][2] = {
    {353200,69520}, {720,84240}, {1098,68778}, {1350,47430}
};
static_assert(std::size(DistanceViews) == 2 * std::size(DistanceMinutes));

// Keep the G18 evening and waterfront lenses. The third view looks
// across a low link on Zindabahar Lane, from crown to flooded gutter.
static constexpr FStreetView WaterViews[] = {
    AtmosphereViews[8], AtmosphereViews[9],
    {TEXT("Zindabahar Lane"), 507.1f, 9682.2f, .04f, 14, 33, .44f, true},
    {TEXT("Road 5 awning"), 79.6f, 11.3f, .42f, 68, 6, .54f},
    AtmosphereViews[0], AtmosphereViews[1],
    // Use the G25 zebra crossing without its staged motorcycle queue.
    AtmosphereViews[7], TrafficViews[4],
};
static constexpr int32 WaterMinutes[][2] = {
    {1180,47260}, {970,67210}, {353200,69520}, {970,67210}
};
static_assert(std::size(WaterViews) == 2 * std::size(WaterMinutes));

// Repeat the same two thresholds across the last sale, clean-up and
// lock-up. Keep the inspection cameras out of the timed shoulder replay.
static constexpr FStreetView NightViews[] = {
    WaterViews[3], AtmosphereViews[9], WaterViews[3], AtmosphereViews[9],
    WaterViews[3], AtmosphereViews[9], RoadView, BankView,
    {TEXT("Gulshan lamps"), 1598.032f, 935.999f, .35f, 163, 8, .68f, true},
    AtmosphereViews[8]
};
static constexpr int32 NightMinutes[] = {1310, 1315, 1319, 1220, 1220};
static_assert(std::size(NightViews) == 2 * std::size(NightMinutes));

// Widen the school lens for the approach to the crossing. Look between
// the two glasses and the shop handoff for the evening take.
static constexpr FStreetView CrowdViews[] = {
    {TEXT("Banasree school"), 3402.24f, 4057.90f, .22f, 96, 19, .46f, true},
    {TEXT("Old Dhaka tea"), 613.60f, 9715.65f, .24f, 166, 21, .51f, true}
};
static constexpr int32 CrowdWarmup = 20, CrowdFrames = 120;

// Isolated chassis studies on Road 5 surround the unfiltered street views.
// Keep the real operator signs on both sides of the destination change.
static constexpr FStreetView StopViews[] = {
    {TEXT("Jade hood"), 52.86f, -2, .231f, -90, 12, .330f},
    {TEXT("Plum hood"), 52.86f, -2, .231f, -90, 12, .330f},
    {TEXT("River hood"), 52.86f, -2, .231f, -90, 12, .330f},
    {TEXT("Brass uprights"), 52.86f, -2, .217f, -90, 8, .288f},
    {TEXT("Coral rails"), 52.86f, -2, .217f, -90, 8, .288f},
    {TEXT("Blue lattice"), 52.86f, -2, .217f, -90, 8, .288f},
    {TEXT("Cartons"), 52.86f, -2, .285f, -90, 15, .454f},
    {TEXT("Canvas"), 52.86f, -2, .285f, -90, 15, .454f},
    {TEXT("Outbound"), 52.86f, 0, .353f, -23, 7, .658f},
    {TEXT("Return"), 52.86f, 0, .353f, -23, 7, .658f},
    {TEXT("Repairs"), 52.86f, 0, .34f, -24, 11, .68f},
    {TEXT("Road 5 stop"), 3126.623f, 4218.108f, .236f, 109.57f, 6, .37f, true},
    {TEXT("On the avenue"), 3434.725f, 3978.51f, .236f, 11.07f, 6, .39f, true},
    {TEXT("Aftabnagar"), 4628.069f, 3831.588f, .236f, 95.29f, 6, .39f, true},
    {TEXT("Old Dhaka carrier"), 898.244f, 9545.231f, .16f, 88.53f, 10, .18f, true},
    {TEXT("Road 5 bundle"), 3155.315f, 4206.404f, .16f, -162.55f, 10, .18f, true},
    {TEXT("Hatirjheel basket"), 920.067f, 3699.928f, .16f, 138.18f, 10, .18f, true},
    {TEXT("Gulshan stand"), 1311.3796f, 161.6643f, .244f, -160.71f, 10, .352f, true},
    {TEXT("Banasree parking"), 3807.1335f, 4134.3174f, .19f, 31, 10, .48f, true},
    {TEXT("Household car"), 3054.3147f, 4205.1802f, .19f, -31, 18, .45f, true},
    {TEXT("At the terminal"), 3111.1145f, 4229.9736f, .34f, 150, 8, .69f, true},
    {TEXT("Gulshan approach"), 1311.3796f, 161.6643f, .244f, 74.29f, 14, .37f, true},
    {TEXT("From the kerb"), 3155.315f, 4206.404f, .16f, -132.55f, 21, .20f, true},
    {TEXT("Board and steps"), 52.86f, 0, .361f, 17, 9, .709f},
    {TEXT("Bus front"), 52.86f, 0, .413f, 0, 4, .533f}
};

static void VehicleStudy(Dhaka::Game& Game, int Shot)
{
    using namespace Dhaka;
    auto& Scene = Game.scene;
    const auto Point = StopViews[Shot].Target();
    const bool Front = Shot == 24, Steps = Shot == 23;
    if (Front || Steps) Shot = 8;
    Scene.animations.clear();
    std::erase_if(Scene.draws, [&](const Draw& D)
    {
        return D.character || D.Id == GroceryBag || (D.Id >= 27 && D.Id <= 29) ||
               (D.Id >= 903 && D.Id <= 906) || ((D.Origin.flat() - Point).length() < 1.35f &&
               (VehicleArt::accessory(D.Id) || (D.Id >= 621 && D.Id <= 623) || (D.Id >= 630 && D.Id <= 679) ||
                (D.Id >= 44 && D.Id <= 49) || D.Id == 907 || D.Id == 908));
    });
    int Model = Shot < 3 ? 21 : Shot < 6 ? 36 : Shot == 6 ? 41 : Shot == 7 ? 39 : Shot == 10 ? 33 : 30;
    float Turn = Shot < 3 ? 40 : Shot < 6 ? 67 : Shot < 8 ? 55 : Shot == 10 ? 78 : 145;
    if (Front) Turn = 180;
    if (Steps) Turn = 113;
    const auto Body = Scene.draws.size();
    Scene.drawVehicle(Model, Point, forward(Game.avatar.yaw + Turn), Vehicle::scaleFor(Model), {}, Model == 21 ? 0 : 6,
                      false, Shot == 2);
    if (Model == 21)
    {
        Rickshaw::rider(Scene, Body, {Role::Rider, -1}, Rickshaw::HireDriver, Clip::Pedal);
        Rickshaw::rider(Scene, Body, {Role::Clerk, -1}, 0, Clip::Sit);
    }
    if (Shot == 8 || Shot == 9)
    {
        Bus Service = Game.transport.buses.at(0);
        Service.sign = Shot == 8 ? 1 : -1;
        VehicleArt::service(Scene, Body, Service, Shot == 8);
    }
    else
        VehicleArt::traffic(Scene, Body, Model, Shot, false);
}

// Four consecutive 36-frame blocks follow one lunch customer in real
// animation time. Keep the lens and crowd fixed across the block boundaries.
static constexpr FStreetView LunchView{TEXT("Lunch"), 3867.195f, 2611.342f, .235f, 284.037f, 6, .352f, true};
static constexpr FStreetView BehaviourViews[] = {
    LunchView, LunchView, LunchView, LunchView,
    {TEXT("Both palms"), 3866.558f, 2613.889f, .291f, 284.037f, 7, .169f, true},
    {TEXT("Banasree shade"), 3061.285f, 4005.054f, .228f, 22.494f, 4, .292f, true},
    {TEXT("Old Dhaka shade"), 609.889f, 9765.537f, .228f, 21.372f, 4, .292f, true},
    {TEXT("Gulshan shade"), 1706.181f, 373.761f, .228f, 348.341f, 4, .292f, true},
    StopViews[11], StopViews[12], MarketViews[2], EntranceViews[3]
};

static constexpr FStreetView WeatherStreetViews[] = {
    EntranceViews[5], EntranceViews[5], EntranceViews[5], EntranceViews[5],
    EntranceViews[5], StopViews[10], MarketViews[1], StopViews[11],
    {TEXT("Shital left shoulder"), 79.6f, 13.5f, 0, 90, 0, .56f, false, -1},
    {TEXT("Shital right shoulder"), 79.6f, 13.5f, 0, 90, 0, .56f, false, 1},
    {TEXT("Dasherkandi after closing"), 3870.f, 2612.f, .38f, 284.037f, 1, .48f, true}
};

// Match daylight and monsoon at original game streets. The office pair
// looks towards the same block from Box Culvert Road and its north lane.
static constexpr FStreetView PilotViews[] = {
    EntranceViews[3], EntranceViews[5],
    MarketViews[0], MarketViews[1], MarketViews[2], MarketViews[5],
    {TEXT("Mirpur junction"), -3170, -719, .74f, 159, -11, .88f, true},
    {TEXT("Mirpur 11 lane"), -2828, -1980, .33f, 74, -6, .55f, true},
    {TEXT("New Market"), -1717, 7324, .53f, -103, -4, .76f, true},
    {TEXT("Karwan Bazar"), -611.5f, 5337, .48f, 48, -5, .76f, true},
    {TEXT("Motijheel front"), 2180, 7892, .79f, 9, -17, .75f, true},
    {TEXT("Motijheel back"), 2195, 7875, .81f, -132, -15, .83f, true},
    {TEXT("Aftabnagar occupied"), 4603, 3824, .69f, -42, -8, .89f, true},
    {TEXT("Aftabnagar open"), 4363, 3304, .37f, 90, 1, .76f, true},
    IdentityViews[4], IdentityViews[6],
};

static constexpr FStreetView EasternViews[] = {
    PilotViews[0], PilotViews[1], PilotViews[12], PilotViews[13],
    {TEXT("Aftabnagar lane"), 4690, 3804, .55f, 27, -7, .57f, true},
    {TEXT("Aftabnagar gap"), 5499, 3184, .81f, -166, -10, .84f, true},
    {TEXT("Aftabnagar return"), 5504, 3190, .56f, -135, -6, .64f, true},
    EntranceViews[8],
    {TEXT("Rampura"), 2005.55f, 4139.27f, 0.98f, 78.36f, -18, 0.69f, true},
    {TEXT("Merul Badda"), 2644.90f, 3146.74f, 1.21f, 35.63f, -21, .69f, true},
    {TEXT("Badda"), 2969.44f, 1764.24f, 0.47f, 192.03f, -6, 0.48f, true},
    {TEXT("Sabujbagh"), 3086.66f, 6928.79f, 1.26f, 149, -25, .57f, true},
    {TEXT("Dakkhingaon"), 4953.09f, 6362.58f, 1.29f, 267.94f, -22, .69f, true},
    {TEXT("Mugda"), 3400.46f, 7760.56f, 1.35f, 188, -22, .49f, true},
    {TEXT("Maniknagar"), 3336.36f, 8462.54f, .48f, 2, -6, .56f, true},
    {TEXT("Nasirabad"), 6746.47f, 4768, .58f, -108, -4, .53f, true},
    {TEXT("Dasherkandi"), 6647.43f, 3842.69f, 0.98f, -78.86f, -18, 0.69f, true},
    {TEXT("Trimohani"), 5634.12f, 4952.70f, 0.98f, -28.61f, -18, 0.69f, true},
    // Held back until the shared treatments were frozen. Start at the
    // Khilgaon spawn, turn right to the lane gate and look back to the shops.
    {TEXT("Khilgaon approach"), 2394.10f, 5452.65f, .58f, 21.3f, -7, .68f, true},
    {TEXT("Khilgaon gate"), 2408.67f, 5452.66f, .50f, 92, -6, .46f, true},
    {TEXT("Khilgaon return"), 2387, 5472, .61f, 203, -7, .67f, true},
};

static constexpr FStreetView HistoricViews[] = {
    {TEXT("Shankhari row"), 984.00f, 9767.00f, 0.59f, 82.00f, -8, 0.74f, true},
    {TEXT("Shankhari trays"), 994.19f, 9755.38f, 0.49f, -23.42f, -7, 0.54f, true},
    {TEXT("Shankhari opposite"), 982.19f, 9782.23f, 0.49f, 202.58f, -7, 0.54f, true},
    {TEXT("Nawabpur row"), 1391.00f, 9282.00f, 0.57f, 26.00f, -7, 0.68f, true},
    {TEXT("Nawabpur bench"), 1400.84f, 9297.43f, 0.49f, 111.52f, -7, 0.54f, true},
    {TEXT("Nawabpur racks"), 1190.69f, 9477.48f, 0.49f, 59.07f, -7, 0.65f, true},
    {TEXT("Nawabpur approach"), 1172.00f, 9491.00f, 0.65f, 172.00f, -9, 0.90f, true},
    {TEXT("Gandaria return"), 2266.00f, 11534.00f, 0.58f, 229.00f, -7, 0.70f, true},
    {TEXT("Old Dhaka"), 857.31f, 9580.60f, 0.49f, 109.81f, -7, 0.43f, true},
    {TEXT("Bangshal"), 747.39f, 9120.69f, 0.49f, 370.00f, -7, 0.51f, true},
    {TEXT("Chawkbazar"), -454.22f, 9408.14f, 0.49f, 305.56f, -7, 0.51f, true},
    {TEXT("Kotwali"), 1127.15f, 10105.58f, 0.49f, -151.87f, -7, 0.51f, true},
    {TEXT("Lalbagh"), -1529.82f, 9081.63f, 0.49f, 32.72f, -7, 0.51f, true},
    {TEXT("Sutrapur"), 1775.66f, 10421.46f, 0.49f, -11.73f, -7, 0.53f, true},
    {TEXT("Islampur"), 740.49f, 10182.79f, 0.49f, 39.03f, -7, 0.51f, true},
    {TEXT("Armanitola"), 215.39f, 9615.07f, 0.49f, 375.00f, -7, 0.51f, true},
    {TEXT("Bakshibazar"), -550.76f, 8601.04f, 0.49f, 107.60f, -7, 0.51f, true},
    {TEXT("Dholaikhal"), 1988.60f, 9567.51f, 0.49f, 51.14f, -7, 0.51f, true},
    {TEXT("Tikatuli"), 2516.58f, 9055.30f, 0.49f, 362.38f, -7, 0.51f, true},
    {TEXT("Gandaria"), 2471.79f, 10836.63f, 0.49f, 15.69f, -7, 0.51f, true},
    {TEXT("Azimpur"), -1542.36f, 8265.65f, 0.49f, 282.31f, -7, 0.51f, true},
    // Held back until the shared shop rules were frozen.
    {TEXT("Wari approach"), 1611, 9077.5f, .57f, 93.72f, -8, .64f, true},
    {TEXT("Wari turn"), 1616.70f, 9064.98f, .51f, 12, -7, .52f, true},
    {TEXT("Wari return"), 1599, 9076.7f, .58f, -86.28f, -7, .59f, true},
};

static constexpr FStreetView NorthwestViews[] = {
    {TEXT("Mirpur 11 shade"), -2748.41f, -2041.42f, 1.32f, 19.51f, -26, 0.79f, true},
    {TEXT("Mirpur 11 corner"), -2875.13f, -1991.27f, 1.59f, -146.04f, -26, 0.79f, true},
    {TEXT("Central Mirpur"), -3660.85f, -1370.10f, 1.52f, 114.99f, -26, 0.79f, true},
    {TEXT("Kafrul steps"), -817.00f, 864.00f, 1.17f, -136.00f, -14, 1.32f, true},
    {TEXT("Kafrul crossing"), -794.00f, 857.00f, 1.58f, 10.00f, -14, 1.95f, true},
    {TEXT("Mirpur junction"), -3170.00f, -719.00f, 1.18f, 159.00f, -12, 1.33f, true},
    {TEXT("Kazipara girders"), -2935.00f, -150.00f, 1.59f, 159.00f, -20, 1.35f, true},
    {TEXT("Gabtoli apron"), -5575.00f, 2125.00f, 1.04f, 89.00f, 9, 2.55f, true},
    {TEXT("Gabtoli departures"), -5575.00f, 2156.00f, 0.44f, 142.00f, -2, 1.27f, true},
    {TEXT("Mirpur 1"), -4861.71f, -147.52f, 1.34f, 291.77f, -26, 0.79f, true},
    {TEXT("Mirpur 2"), -4259.11f, -449.86f, 1.38f, 357.32f, -26, 0.79f, true},
    {TEXT("Mirpur 12"), -3119.69f, -2780.17f, 1.38f, 206.34f, -26, 0.79f, true},
    {TEXT("Mirpur DOHS"), -3068.45f, -4219.75f, 1.42f, 32.18f, -26, 0.79f, true},
    {TEXT("Pallabi"), -4332.27f, -2672.16f, 1.44f, 144.10f, -26, 0.79f, true},
    {TEXT("Rupnagar"), -4554.44f, -1542.42f, 1.21f, 382.47f, -26, 0.79f, true},
    {TEXT("Shah Ali"), -5132.90f, -352.27f, 1.82f, -86.89f, -26, 0.79f, true},
    {TEXT("Darus Salam"), -4830.08f, 2518.13f, 1.58f, -87.23f, -26, 0.79f, true},
    {TEXT("Bhashantek"), -1082.42f, -1397.87f, 1.41f, 263.63f, -26, 0.79f, true},
    {TEXT("Kallyanpur"), -3780.27f, 1962.58f, 1.52f, 219.40f, -26, 0.79f, true},
    {TEXT("Shyamoli"), -3314.45f, 2207.92f, 1.53f, 216.79f, -26, 0.79f, true},
    {TEXT("Aminbazar"), -7016.59f, 1558.52f, 1.26f, 57.46f, -26, 0.79f, true},
    {TEXT("Agargaon"), -2108.00f, 2042.00f, 1.36f, 166.00f, -17, 1.35f, true},
    {TEXT("Sher-e-Bangla Nagar"), -2476.00f, 3024.00f, 0.64f, 80.00f, -8, 0.69f, true},
    {TEXT("Sher-e-Bangla Nagar deck"), -1849.00f, 2984.00f, 1.20f, 165.00f, -13, 1.40f, true},
    {TEXT("Aminbazar return"), -7131.00f, 1527.00f, 0.65f, -63.00f, -7, 0.83f, true},
    // Link 950 was held back until the shared art and fitting rules were frozen.
    {TEXT("Shewrapara approach"), -2522.42f, 870.41f, 1.15f, 158.48f, -13, 1.14f, true},
    {TEXT("Shewrapara turn"), -2541.96f, 864.14f, 1.69f, 248.48f, -31, 1.07f, true},
    {TEXT("Shewrapara return"), -2538.93f, 828.55f, 1.03f, -21.52f, -11, 1.11f, true},
};

static constexpr FStreetView WesternViews[] = {
    {TEXT("Dhanmondi wall"), -2602.96f, 5780.44f, 0.60f, -15.61f, -6, 0.62f, true},
    {TEXT("Dhanmondi lane"), -2575.12f, 5810.75f, 0.72f, 207.09f, -6, 1.08f, true},
    {TEXT("Mohammadpur corner"), -3926.01f, 4037.49f, 0.56f, -150.02f, -6, 0.82f, true},
    {TEXT("Mohammadpur counter"), -3939.25f, 3849.50f, 0.51f, 370.89f, -6, 0.55f, true},
    {TEXT("Mohammadpur approach"), -4179.57f, 3923.05f, 0.64f, 37.65f, -6, 1.17f, true},
    {TEXT("Bosila frame"), -5736.45f, 5718.79f, 0.89f, 248.15f, -11, 0.96f, true},
    {TEXT("Bosila produce"), -5559.15f, 5164.80f, 0.30f, 155.00f, -2, 0.37f, true},
    {TEXT("Bosila return"), -6748.85f, 5435.77f, 0.71f, 310.93f, -6, 1.02f, true},
    {TEXT("Kalabagan"), -1830.25f, 5634.79f, 0.65f, -83.67f, -6, 0.68f, true},
    {TEXT("Lalmatia"), -3100.79f, 4814.90f, 0.62f, 15.13f, -6, 0.68f, true},
    {TEXT("Asad Gate"), -2803.34f, 4556.57f, 0.65f, 362.11f, -6, 0.68f, true},
    {TEXT("Shankar"), -3441.07f, 5546.74f, 0.61f, -84.98f, -6, 0.68f, true},
    {TEXT("Rayer Bazar"), -3596.88f, 6044.25f, 0.59f, 182.25f, -6, 0.68f, true},
    {TEXT("Hazaribagh"), -4968.27f, 8447.09f, 0.60f, 356.88f, -6, 0.68f, true},
    {TEXT("Dhaka Uddyan"), -5610.58f, 3944.39f, 0.59f, 194.81f, -6, 0.68f, true},
    {TEXT("Ghatarchar"), -6603.51f, 7145.61f, 0.62f, 175.80f, -6, 0.68f, true},
    {TEXT("Adabar approach"), -4377.14f, 3156.65f, 0.47f, -6.00f, -5, 0.48f, true},
    {TEXT("Adabar turn"), -4374.19f, 3150.08f, 0.43f, 75.57f, -6, 0.22f, true},
    {TEXT("Adabar return"), -4374.10f, 3165.64f, 0.46f, 155.00f, -4, 0.51f, true},
};

static constexpr FStreetView CentralViews[] = {
    {TEXT("Nilkhet fence"), -1391.57f, 7494.75f, 0.53f, 199.55f, -6, 0.68f, true},
    {TEXT("Nilkhet walk"), -1391.57f, 7494.75f, 0.59f, 230.55f, -6, 0.91f, true},
    {TEXT("New Market cloth"), -1421.46f, 7503.28f, 0.46f, 202.55f, 0, 0.65f, true},
    {TEXT("New Market row"), -1448.34f, 7503.45f, 0.62f, 117.55f, -6, 0.93f, true},
    {TEXT("Karwan Bazar bay"), 30.08f, 4999.21f, 0.61f, 91.43f, -6, 0.81f, true},
    {TEXT("Karwan Bazar cart"), -18.23f, 5114.84f, 0.37f, 105.77f, 1, 0.58f, true},
    {TEXT("Karwan Bazar lane"), -18.23f, 5114.84f, 0.64f, 130.77f, -6, 0.97f, true},
    {TEXT("Tejgaon"), -106.06f, 4285.69f, 0.54f, -17.83f, 0, 0.74f, true},
    {TEXT("Tejgaon Industrial Area"), 652.69f, 3905.78f, 0.72f, 85.44f, -2, 0.77f, true},
    {TEXT("Nabisco"), -7.77f, 3336.52f, 0.64f, 195.16f, -2, 0.77f, true},
    {TEXT("Shahbagh"), -370.08f, 6886.14f, 0.62f, 171.04f, -2, 0.77f, true},
    {TEXT("Ramna"), 258.39f, 6678.95f, 0.52f, 58.74f, -2, 0.77f, true},
    {TEXT("Elephant Road"), -1776.16f, 6687.00f, 0.47f, 10.04f, -2, 0.77f, true},
    {TEXT("Katabon"), -1141.66f, 7160.92f, 0.45f, 147.26f, -2, 0.77f, true},
    {TEXT("Hatirpul"), -827.25f, 6576.88f, 0.42f, 123.38f, -2, 0.77f, true},
    {TEXT("Panthapath"), -1383.06f, 5471.54f, 0.59f, 26.76f, -2, 0.77f, true},
    {TEXT("Farmgate"), -1087.69f, 4624.72f, 0.60f, 197.88f, -2, 0.77f, true},
    {TEXT("Monipuripara"), -1453.27f, 4217.42f, 0.54f, 93.57f, -2, 0.77f, true},
    {TEXT("Banglamotor"), -578.11f, 6019.18f, 0.59f, 189.69f, -2, 0.77f, true},
    {TEXT("Eskaton"), 128.70f, 5803.53f, 0.48f, 179.83f, -2, 0.77f, true},
    {TEXT("Moghbazar"), 684.88f, 5418.51f, 0.58f, 104.13f, -2, 0.77f, true},
    {TEXT("Indira Road approach"), -1594.48f, 4714.31f, 0.47f, -16.00f, -4, 0.48f, true},
    {TEXT("Indira Road turn"), -1598.64f, 4708.20f, 0.42f, -90.00f, -3, 0.27f, true},
    {TEXT("Indira Road return"), -1594.24f, 4722.16f, 0.47f, 195.00f, -4, 0.48f, true},
};

static constexpr FStreetView LakesideViews[] = {
    {TEXT("Gulshan portico"), 1535.26f, 857.39f, 0.45f, -130.56f, -1, 0.65f, true},
    {TEXT("Gulshan towers"), 1525.81f, 826.38f, 2.09f, -165.56f, -27, 1.51f, true},
    {TEXT("Banani avenue"), 719.94f, 1072.38f, 0.87f, 220.56f, -10, 1.13f, true},
    {TEXT("Banani compound"), 777.85f, 1105.28f, 0.49f, 72.07f, -1, 0.69f, true},
    {TEXT("Banani lane"), 996.49f, 1311.28f, 0.52f, -40.35f, -3, 0.84f, true},
    {TEXT("Hatirjheel rail"), 1129.47f, 3881.97f, 0.27f, 89.00f, 5, 0.33f, true},
    {TEXT("Hatirjheel bank"), 1189.35f, 3944.56f, 0.46f, -116.00f, 4, 0.80f, true},
    {TEXT("Gulshan 1"), 1721.54f, 2091.71f, 1.03f, 62.76f, -10, 1.11f, true},
    {TEXT("Hatirjheel promenade"), 1214.98f, 3890.93f, 0.38f, -132.00f, 7, 0.73f, true},
    {TEXT("Banani 11"), 518.74f, 999.48f, 0.55f, -15.20f, -4, 0.83f, true},
    {TEXT("Baridhara"), 2008.60f, -322.26f, 0.55f, 7.62f, -4, 0.83f, true},
    {TEXT("Mohakhali"), 469.38f, 2148.35f, 0.67f, 210.12f, -4, 0.83f, true},
    {TEXT("Bhatara"), 3205.92f, 20.94f, 0.53f, 16.15f, -4, 0.83f, true},
    {TEXT("Shahjadpur"), 2548.56f, 952.90f, 0.61f, 368.34f, -4, 0.83f, true},
    {TEXT("Notun Bazar"), 2430.40f, 216.74f, 0.68f, 12.69f, -4, 0.83f, true},
    {TEXT("Bashundhara"), 3314.59f, -1646.29f, 0.54f, 109.52f, -4, 0.83f, true},
    {TEXT("Kuril"), 2173.22f, -1932.07f, 0.67f, 108.56f, -4, 0.83f, true},
    {TEXT("Nikunja"), 1855.34f, -3305.06f, 0.55f, 14.62f, -4, 0.83f, true},
    {TEXT("Joar Sahara"), 1793.75f, -1705.99f, 0.63f, 380.95f, -4, 0.83f, true},
    {TEXT("Khilkhet"), 2562.14f, -3452.95f, 0.69f, 204.00f, -4, 0.83f, true},
    {TEXT("Cantonment"), 791.86f, -2634.42f, 0.49f, 215.62f, -4, 0.61f, true},
    {TEXT("Niketan approach"), 1084.75f, 2930.93f, 0.52f, -71.00f, -4, 0.51f, true},
    {TEXT("Niketan turn"), 1076.06f, 2925.25f, 0.47f, 4.71f, -3, 0.29f, true},
    {TEXT("Niketan return"), 1090.55f, 2931.82f, 0.52f, 82.00f, -4, 0.51f, true},
};

static constexpr FStreetView SoutheastViews[] = {
    {TEXT("Motijheel front"), 2193.08f, 8283.29f, 0.84f, -156.00f, -22, 0.52f, true},
    {TEXT("Motijheel lane"), 2247.94f, 8357.51f, 0.72f, -87.00f, -16, 0.52f, true},
    {TEXT("Motijheel midway"), 2233.10f, 8357.32f, 0.76f, -87.00f, -18, 0.52f, true},
    {TEXT("Motijheel corner"), 2209.39f, 8356.68f, 0.82f, -86.00f, -21, 0.52f, true},
    {TEXT("Motijheel shutters"), 2260.06f, 8311.41f, 0.64f, 298.00f, -4, 0.68f, true},
    {TEXT("Jatrabari shade"), 3195.98f, 9864.32f, 0.89f, 123.00f, -16, 0.78f, true},
    {TEXT("Jatrabari interchange"), 3209.59f, 9878.82f, 0.74f, -162.00f, -11, 0.81f, true},
    {TEXT("Jatrabari counter"), 3205.31f, 9893.52f, 0.35f, -176.29f, 0, 0.61f, true},
    {TEXT("Kamalapur junction"), 2608.18f, 7635.92f, 0.78f, 61.00f, -14, 0.71f, true},
    {TEXT("Kamalapur approach"), 2622.82f, 7597.44f, 0.81f, 85.00f, -17, 0.62f, true},
    {TEXT("Arambagh"), 2071.45f, 7653.67f, 0.67f, 179.77f, -4, 0.72f, true},
    {TEXT("Shahjahanpur"), 2303.69f, 6762.70f, 0.50f, 29.43f, -4, 0.72f, true},
    {TEXT("Kakrail"), 835.53f, 6528.11f, 0.67f, 200.01f, -4, 0.72f, true},
    {TEXT("Shantinagar"), 1599.84f, 7016.58f, 0.67f, -39.49f, -4, 0.72f, true},
    {TEXT("Malibagh"), 1631.15f, 5647.59f, 0.54f, -145.59f, -4, 0.72f, true},
    {TEXT("Gulistan"), 1398.76f, 8204.19f, 0.52f, 116.77f, -4, 0.72f, true},
    {TEXT("Sayedabad"), 3071.39f, 8929.79f, 0.54f, 13.53f, -4, 0.72f, true},
    {TEXT("Dholairpar"), 3549.72f, 10960.44f, 0.58f, 25.42f, -4, 0.72f, true},
    {TEXT("Shanir Akhra"), 4915.17f, 10583.65f, 0.52f, 52.78f, -4, 0.72f, true},
    {TEXT("Rayerbag"), 5876.72f, 11195.21f, 0.73f, -128.35f, -4, 0.72f, true},
    {TEXT("Matuail"), 6107.96f, 10324.53f, 0.69f, 90.31f, -4, 0.72f, true},
    {TEXT("Paltan approach"), 1196.72f, 7842.64f, 0.47f, 164.00f, -5, 0.47f, true},
    {TEXT("Paltan turn"), 1197.75f, 7853.10f, 0.41f, 90.43f, -6, 0.17f, true},
    {TEXT("Paltan return"), 1195.69f, 7839.86f, 0.45f, 13.00f, -4, 0.45f, true},
};

static constexpr FStreetView NorthernViews[] = {
    {TEXT("Uttara drive"), -839.01f, -8237.87f, .25f, 88.29f, -3, .56f, true, 0, false, true},
    {TEXT("Uttara rail"), -779.00f, -8234.60f, 0.21f, 117.00f, -4, 0.34f, true},
    {TEXT("Uttara shade"), -505.79f, -8265.82f, 0.36f, 193.75f, -3, 0.45f, true},
    {TEXT("Uttara gap"), -493.00f, -8243.00f, 0.64f, 71.00f, -14, 0.78f, true},
    {TEXT("Tongi drive"), -227.38f, -12059.59f, .25f, -22.02f, -3, .56f, true, 0, false, true},
    {TEXT("Tongi barrier"), -246.00f, -12135.00f, 0.27f, -6.00f, -4, 0.46f, true},
    {TEXT("Tongi delivery"), -99.80f, -11817.52f, 0.57f, 65.00f, -6, 0.84f, true},
    {TEXT("Tongi parcels"), -59.05f, -11366.85f, 0.54f, 109.00f, -5, 0.81f, true},
    {TEXT("Uttara East"), 776.61f, -7528.59f, 0.36f, 19.67f, -3, 0.45f, true},
    {TEXT("Uttara West"), -1172.51f, -7999.34f, 0.36f, 194.57f, -3, 0.45f, true},
    {TEXT("Diabari"), -3130.59f, -8364.33f, 0.36f, 125.57f, -3, 0.45f, true},
    {TEXT("Abdullahpur"), -12.50f, -8674.11f, 0.36f, 193.65f, -3, 0.45f, true},
    {TEXT("Tongi Bazar"), 494.98f, -9462.61f, 0.36f, 176.35f, -3, 0.45f, true},
    {TEXT("Bimanbandar"), 834.73f, -5736.78f, 0.36f, 68.24f, -3, 0.45f, true},
    {TEXT("Ashkona"), 1786.30f, -5714.10f, 0.36f, 293.54f, -3, 0.45f, true},
    {TEXT("Kawla"), 1478.53f, -4736.88f, 0.36f, 69.91f, -3, 0.45f, true},
    {TEXT("Dakshinkhan"), 2383.77f, -6714.43f, 0.36f, 277.57f, -3, 0.45f, true},
    {TEXT("Uttarkhan"), 3659.29f, -8010.52f, 0.36f, 275.99f, -3, 0.45f, true},
    {TEXT("Kanchkura"), 5651.94f, -6709.25f, 0.36f, 294.97f, -3, 0.45f, true},
    {TEXT("Turag"), -4012.71f, -8520.09f, 0.36f, 24.71f, -3, 0.45f, true},
    {TEXT("Dhour"), -2964.54f, -10248.55f, 0.36f, -161.14f, -3, 0.45f, true},
    {TEXT("Ashulia"), -7349.89f, -10980.73f, 0.36f, -6.62f, -3, 0.45f, true},
    {TEXT("Birulia"), -6427.93f, -5859.51f, 0.36f, 42.56f, -3, 0.45f, true},
    {TEXT("Azampur approach"), 836.78f, -7274.03f, 0.46f, 151.00f, -4, 0.51f, true},
    {TEXT("Azampur turn"), 845.12f, -7259.85f, 0.45f, 104.00f, -4, 0.50f, true},
    {TEXT("Azampur return"), 831.27f, -7277.92f, 0.45f, 3.00f, -4, 0.48f, true},
};

static constexpr FStreetView RiverViews[] = {
    {TEXT("Sadarghat approach"), 1287.73f, 10611.90f, 0.36f, 53.07f, -3, 0.45f, true},
    {TEXT("Sadarghat stand"), 1249.00f, 10639.00f, 0.37f, 142.00f, 2, 0.77f, true},
    {TEXT("Sadarghat turn"), 1218.00f, 10651.00f, 0.35f, -139.00f, 2, 1.02f, true},
    {TEXT("Sadarghat opening"), 1212.00f, 10663.00f, 0.22f, -141.77f, 3, 0.69f, true},
    {TEXT("Sadarghat pontoon"), 1208.00f, 10668.00f, 0.28f, -164.00f, 10, 1.12f, true},
    {TEXT("Keraniganj bank"), -2013.00f, 10395.00f, 0.42f, -45.00f, 5, 1.53f, true},
    {TEXT("Keraniganj hull"), -2019.00f, 10394.00f, 0.55f, 12.00f, 1, 1.48f, true},
    {TEXT("Keraniganj quiet"), -2063.00f, 10405.00f, 0.34f, 65.00f, -3, 0.84f, true},
    {TEXT("Babubazar"), 362.54f, 10043.60f, 0.36f, 131.74f, -3, 0.45f, true},
    {TEXT("Kamrangirchar"), -3207.45f, 9267.25f, 0.36f, -47.73f, -3, 0.45f, true},
    {TEXT("Zinjira"), -550.92f, 10343.80f, 0.36f, 296.08f, -3, 0.45f, true},
    {TEXT("South Keraniganj"), 1151.24f, 13265.10f, 0.36f, 88.19f, -3, 0.45f, true},
    {TEXT("Shuvadda"), -745.75f, 12335.90f, 0.36f, 347.39f, -3, 0.45f, true},
    {TEXT("Jhilmil Residential"), 77.99f, 13501.10f, 0.36f, 96.66f, -3, 0.45f, true},
    {TEXT("Jurain"), 3207.77f, 11355.40f, 0.36f, -29.00f, -3, 0.45f, true},
    {TEXT("Shyampur"), 3917.78f, 12669.70f, 0.36f, 86.62f, -3, 0.45f, true},
    {TEXT("Kadamtali"), 5070.88f, 12671.10f, 0.36f, 297.61f, -3, 0.45f, true},
    {TEXT("Fatullah"), 7785.94f, 16509.80f, 0.36f, -156.72f, -3, 0.45f, true},
    {TEXT("Postogola approach"), 2561.33f, 11887.41f, 0.40f, 123.00f, -3, 0.51f, true},
    {TEXT("Postogola turn"), 2570.66f, 11890.64f, 0.37f, 44.35f, -3, 0.24f, true},
    {TEXT("Postogola return"), 2555.74f, 11885.24f, 0.40f, -43.00f, -3, 0.48f, true},
};

static constexpr FStreetView OuterViews[] = {
    {TEXT("Demra lane"), 10460.19f, 7698.63f, 0.34f, -150.46f, 2, 0.58f, true},
    {TEXT("Demra shade"), 9985.19f, 7684.63f, 0.46f, 161.80f, -3, 0.58f, true},
    {TEXT("Demra bend"), 10387.51f, 7393.07f, 0.49f, -153.31f, -4, 0.58f, true},
    {TEXT("Demra return"), 10446.89f, 7722.77f, 0.41f, 45.54f, -1, 0.58f, true},
    {TEXT("Purbachal road"), 10473.59f, -5586.85f, 0.51f, -87.43f, -5, 0.58f, true},
    {TEXT("Purbachal setback"), 10138.38f, -5855.83f, 0.54f, 70.29f, -6, 0.58f, true},
    {TEXT("Purbachal opening"), 10075.13f, -6170.36f, 0.61f, 82.07f, -9, 0.58f, true},
    {TEXT("Purbachal horizon"), 10283.57f, -6099.09f, 0.49f, -93.00f, -4, 0.58f, true},
    {TEXT("Sarulia"), 10147.10f, 9914.27f, 0.29f, 157.09f, 4, 0.58f, true},
    {TEXT("Tarabo"), 10808.10f, 8816.91f, 0.54f, 178.07f, -6, 0.58f, true},
    {TEXT("Shiddhirganj"), 10831.04f, 12067.39f, 0.34f, 78.61f, 2, 0.58f, true},
    {TEXT("Amulia"), 7667.61f, 7499.07f, 0.37f, -95.81f, 1, 0.58f, true},
    {TEXT("Dumni"), 7347.08f, -3374.06f, 0.51f, -69.82f, -5, 0.58f, true},
    {TEXT("Satarkul"), 4186.73f, 1151.80f, 0.54f, 106.00f, -6, 0.58f, true},
    {TEXT("Beraid approach"), 7893.91f, -276.23f, 0.51f, 179.71f, -5, 0.58f, true},
    {TEXT("Beraid turn"), 7905.07f, -255.69f, 0.56f, 143.71f, -7, 0.58f, true},
    {TEXT("Beraid return"), 7901.23f, -285.88f, 0.51f, 381.71f, -5, 0.58f, true},
};

static bool PilotLoadingBay(Dhaka::Scene& Scene)
{
    using namespace Dhaka;
    // Swap the contents of one existing inset. Preserve its exact socket,
    // the central lobby, and the staffed lunch counter on the other side.
    constexpr V2 Lot{-602.47f * Units, 5330.50f * Units};
    constexpr int Wholesale = FirstShopWindow + 22;
    const auto Inset = std::find_if(Scene.draws.begin(), Scene.draws.end(), [&](const Draw& D)
    {
        return tradeWindow(D.Id) && D.Origin.Y == 0 && (D.Origin.flat() - Lot).length() < .9f;
    });
    if (Inset == Scene.draws.end())
        return false;
    Inset->Id = Wholesale;
    return true;
}

static const Dhaka::Storefront* FindGuideStop(const Dhaka::Game& Game, Dhaka::LocalStop Guide)
{
    const auto& Door = Game.city.guideDoor(Guide);
    const auto& Stops = Game.city.localStops.at(Door.id);
    const auto Stop = std::find_if(Stops.begin(), Stops.end(), [&](const Dhaka::Storefront& S)
    {
        return S.district == Guide.district && S.tea == Guide.tea;
    });
    return Stop == Stops.end() ? nullptr : &*Stop;
}

static TConstArrayView<FStreetView> StreetPassViews(int32 Pass, const Dhaka::City& City)
{
    if (Pass == 58)
    {
        // Look into the crossing from both ends of the tested pavement.
        static const auto Views = [&City]()
        {
            TArray<FStreetView> Result;
            for (const auto& Route : Dhaka::Boundary::routes)
            {
                const auto& Road = City.streets.at(Route.link);
                for (bool Back : {false, true})
                {
                    const auto Feet = Route.point(Road, Back ? Route.walkEnd : Route.walkStart);
                    const char* Expected = Back ? Route.last : Route.first;
                    if (City.places.at(City.nearestDistrict(Feet)).name != Expected)
                        throw std::runtime_error("G58 camera no longer in expected district");
                    // Scene::view pulls the lens back from its target. Put the
                    // eye on the checked path, not behind it inside a shop.
                    const float Yaw = Road.along.yaw() + (Back ? 180.f : 0.f);
                    constexpr float Size = .58f, Pitch = -3.f;
                    constexpr float Reach = Size / .41421356f;
                    const auto Target = Feet + Dhaka::forward(Yaw) * (Reach * std::cos(Pitch * Dhaka::Rad));
                    const auto Point = Target * (1.f / Dhaka::Units);
                    Result.Add(FStreetView{Back ? TEXT("Reverse") : TEXT("Forward"), Point.X, Point.Y,
                                           .51f - Reach * std::sin(Pitch * Dhaka::Rad), Yaw, Pitch, Size, true});
                }
            }
            return Result;
        }();
        return Views;
    }
    if (Pass == 57) return OuterViews;
    if (Pass == 56) return RiverViews;
    if (Pass == 55) return NorthernViews;
    if (Pass == 54) return SoutheastViews;
    if (Pass == 53) return LakesideViews;
    if (Pass == 52) return CentralViews;
    if (Pass == 51) return WesternViews;
    if (Pass == 50) return NorthwestViews;
    if (Pass == 49) return HistoricViews;
    if (Pass == 48) return EasternViews;
    if (Pass == 46) return PilotViews;
    if (Pass == 45) return WeatherStreetViews;
    if (Pass == 44) return BehaviourViews;
    if (Pass == 43) return StopViews;
    if (Pass == 42) return ShopLifeViews;
    if (Pass == 41) return ClothingViews;
    if (Pass == 40) return PeopleViews;
    if (Pass == 39) return UtilityViews;
    if (Pass == 38) return EdgeViews;
    if (Pass == 37) return MarketViews;
    if (Pass == 36) return EntranceViews;
    if (Pass == 32) return CrowdViews;
    if (Pass == 31) return NightViews;
    if (Pass == 30) return WaterViews;
    if (Pass == 22) return DistanceViews;
    if (Pass == 18) return AtmosphereViews;
    if (Pass == 17) return LifeViews;
    if (Pass == 16) return SkylineViews;
    if (Pass == 15) return IdentityViews;
    if (Pass == 14) return TrafficViews;
    if (Pass == 13) return ShopViews;
    if (Pass == 12) return PavementViews;
    return BuildingViews;
}
static constexpr int32 StreetViews[] = {Dhaka::FruitCart, Dhaka::Bicycle, Dhaka::BenchPot, Dhaka::NoticeBin,
                                        Dhaka::Bricks, 22};
static constexpr int32 TreeStart = 40 * std::size(StreetViews);
// The last six road views show the tail panels, brake lights and indicators.
// End on the water with one real launch from the river timetable.
static constexpr int32 FleetViews[] = {21, 36, 43, 37, 38, 39, 40, 41, 42, 30, 31, 32, 33, 34, 35,
                                      21, 36, 43, 38, 30, 21, 23};
static constexpr int32 FleetEnd = 120 + 20 * std::size(FleetViews);

int32 UDhakaSoundscapeWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
    OutAudio.SetNumUninitialized(NumSamples * sizeof(int16), EAllowShrinking::No);
    Mixer->render(reinterpret_cast<int16*>(OutAudio.GetData()), NumSamples / 2);
    return NumSamples;
}

// Cursor and buffer sizes are bytes, NumSamples counts both stereo channels.
// Complete a wrap in the same audio callback, even during a game-thread stall.
int32 UDhakaMusicWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
    if (PCM.IsEmpty())
        return 0;
    OutAudio.Reset();
    int32 Left = NumSamples * sizeof(int16);
    while (Left > 0)
    {
        int32 Chunk = FMath::Min(Left, PCM.Num() - Cursor);
        OutAudio.Append(PCM.GetData() + Cursor, Chunk);
        Cursor = (Cursor + Chunk) % PCM.Num();
        Left -= Chunk;
    }
    return NumSamples;
}

ADhakaMode::ADhakaMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = ADhakaController::StaticClass();
    HUDClass = ADhakaHud::StaticClass();
}
ADhakaController::ADhakaController()
{
    bAutoManageActiveCameraTarget = false;
    bShowMouseCursor = true;
}
void ADhakaController::BeginPlay()
{
    Super::BeginPlay();
    // Joining a server must never bootstrap the offline game, including
    // the temporary entry map while a probe is establishing a connection.
    if (!IsLocalController() || GetNetMode() != NM_Standalone)
        return;
    FString NativeAddress;
    if (FParse::Value(FCommandLine::Get(), TEXT("-DhakaNative="), NativeAddress))
    {
        StartNative(NativeAddress);
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")) || FParse::Param(FCommandLine::Get(), TEXT("DhakaWalk")))
        return;
    SetInputMode(FInputModeGameAndUI()
                     .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
                     .SetHideCursorDuringCapture(false));
    Stage = MakeShared<FDhakaStage>(*this);
    if (!Stage->Start())
    {
        UE_LOG(LogTemp, Error,
               TEXT("Dhaka startup failed. Run prepare.py and generate the Dhaka materials first."));
        Stage.Reset();
    }
}
void ADhakaController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if ((Native || !NativeStatus.IsEmpty()) && !TickNative())
        return;
    if (Stage)
        Stage->Tick(Dt);
}
void ADhakaController::EndPlay(const EEndPlayReason::Type Reason)
{
    EnableVoice(false);
    CloseNative();
    if (Stage)
        Stage->Stop();
    Stage.Reset();
    Super::EndPlay(Reason);
}
void ADhakaHud::DrawHUD()
{
    Super::DrawHUD();
    const auto* PC = Cast<ADhakaController>(GetOwningPlayerController());
    if (PC && !PC->NativeStatus.IsEmpty())
        DrawText(PC->NativeStatus, FLinearColor::White, 40, 40);
    else if (PC && PC->Stage)
        PC->Stage->Paint(*this);
    else
        DrawText(TEXT("Dhaka runtime unavailable. See Output Log."), FLinearColor::White, 40, 40);
}

bool FDhakaStage::StartLocal()
{
    const FString Saves = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SaveGames"));
    // Native saves use the OS filesystem, including in a cooked Mac bundle.
    std::error_code DirectoryError;
    std::filesystem::create_directories(TCHAR_TO_UTF8(*Saves), DirectoryError);
    if (DirectoryError)
        UE_LOG(LogTemp, Warning, TEXT("Could not create save folder %s"), *Saves);
    FleetPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaFleetSmoke"));
    TrafficPreview = FleetPreview || FParse::Param(FCommandLine::Get(), TEXT("DhakaTrafficSmoke"));
    CharacterPreview = TrafficPreview || FParse::Param(FCommandLine::Get(), TEXT("DhakaCharacterSmoke"));
    MotionPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaMotion"));
    LightingPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaLightingSmoke"));
    WeatherPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaWeatherSmoke"));
    RoomPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaInteriorSmoke"));
    CreatorPreview = RoomPreview || FParse::Param(FCommandLine::Get(), TEXT("DhakaG10")) ||
                     FParse::Param(FCommandLine::Get(), TEXT("DhakaCreatorSmoke"));
    PhonePreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaPhoneSmoke"));
    FacadePreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaFacadeSmoke"));
    StreetPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaStreetSmoke"));
    DistrictPreview = StreetPreview || FacadePreview || FParse::Param(FCommandLine::Get(), TEXT("DhakaDistrictSmoke"));
    FParse::Value(FCommandLine::Get(), TEXT("DhakaG1="), ReplayCondition);
    StreetPass = FParse::Param(FCommandLine::Get(), TEXT("DhakaG58")) ? 58 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG57")) ? 57 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG56")) ? 56 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG55")) ? 55 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG54")) ? 54 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG53")) ? 53 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG52")) ? 52 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG51")) ? 51 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG50")) ? 50 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG49")) ? 49 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG48")) ? 48 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG46")) ? 46 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG45")) ? 45 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG44")) ? 44 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG43")) ? 43 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG42")) ? 42 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG41")) ? 41 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG40")) ? 40 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG39")) ? 39 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG38")) ? 38 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG37")) ? 37 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG36")) ? 36 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG32")) ? 32 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG31")) ? 31 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG30")) ? 30 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG22")) ? 22 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG18")) ? 18 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG17")) ? 17 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG16")) ? 16 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG15")) ? 15 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG14")) ? 14 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG13")) ? 13 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG12")) ? 12 :
                 FParse::Param(FCommandLine::Get(), TEXT("DhakaG11")) ? 11 : 0;
    OriginalPeople = StreetPass == 40 && FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalPeople"));
    if (StreetPass && ReplayCondition.IsEmpty())
        ReplayCondition = TEXT("day");
    AnimationPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaG8"));
    if (AnimationPreview)
        ReplayCondition = TEXT("day");
    FittingPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaFitting"));
    RigPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaG26"));
    ClothPreview = FParse::Param(FCommandLine::Get(), TEXT("DhakaG27"));
    LineupPreview = ClothPreview || RigPreview || FittingPreview || FParse::Param(FCommandLine::Get(), TEXT("DhakaLineup"));
    PortraitPreview = LineupPreview || FParse::Param(FCommandLine::Get(), TEXT("DhakaPortraits"));
    CastingPreview = PortraitPreview && !LineupPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaCasting"));
    ExpressionPreview = CastingPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaExpressions"));
    if (PortraitPreview && ReplayCondition.IsEmpty())
        ReplayCondition = TEXT("day");
    Replay.shoulders = FParse::Param(FCommandLine::Get(), TEXT("DhakaShoulders"));
    Replay.showcase = !ReplayCondition.IsEmpty() && Replay.shoulders && FParse::Param(FCommandLine::Get(), TEXT("DhakaG19"));
    if (Replay.showcase && FParse::Param(FCommandLine::Get(), TEXT("DhakaG33")))
    {
        Replay.fixedShoulder = FParse::Param(FCommandLine::Get(), TEXT("DhakaLeftShoulder")) ? -1 : 1;
        Replay.showHud = FParse::Param(FCommandLine::Get(), TEXT("DhakaReplayHUD"));
    }
    Replay.leftHandoff = Replay.showcase && !Replay.fixedShoulder && FParse::Param(FCommandLine::Get(), TEXT("DhakaLeftHandoff"));
    AudioSmoke = FParse::Param(FCommandLine::Get(), TEXT("DhakaAudioSmoke"));
    if (!ReplayCondition.IsEmpty() || AudioSmoke)
        SmokeFrame = 0;
    else if (CreatorPreview || LightingPreview || DistrictPreview || CharacterPreview || PhonePreview || WeatherPreview ||
             MotionPreview || FParse::Param(FCommandLine::Get(), TEXT("DhakaSmoke")))
        SmokeFrame = TrafficPreview ? 99 : 0;
    try
    {
        Game.scene.outer.lane = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalLane"));
        Game.scene.outer.horizon = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalHorizon"));
        Game.scene.outer.study = StreetPass == 57 && FParse::Param(FCommandLine::Get(), TEXT("DhakaOuterStudy"));
        Game.scene.river.landing = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalLanding"));
        Game.scene.river.yard = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalYard"));
        Game.scene.river.study = StreetPass == 56 && FParse::Param(FCommandLine::Get(), TEXT("DhakaRiverStudy"));
        Game.scene.northern.planted = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalPlanting"));
        Game.scene.northern.highway = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalHighway"));
        Game.scene.northern.study = StreetPass == 55 && FParse::Param(FCommandLine::Get(), TEXT("DhakaNorthernStudy"));
        Game.scene.southeast.offices = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalOffices"));
        Game.scene.southeast.interchange = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalInterchange"));
        Game.scene.southeast.study = StreetPass == 54 && FParse::Param(FCommandLine::Get(), TEXT("DhakaSoutheastStudy"));
        Game.scene.lakeside.entrances = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalLobbies"));
        Game.scene.lakeside.rail = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalRail"));
        Game.scene.lakeside.study = StreetPass == 53 && FParse::Param(FCommandLine::Get(), TEXT("DhakaLakesideStudy"));
        Game.scene.central.shopping = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalShopping"));
        Game.scene.central.freight = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalFreight"));
        Game.scene.central.study = StreetPass == 52 && FParse::Param(FCommandLine::Get(), TEXT("DhakaCentralStudy"));
        Game.scene.western.gardens = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalGardens"));
        Game.scene.western.trading = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalTrading"));
        Game.scene.western.study = StreetPass == 51 && FParse::Param(FCommandLine::Get(), TEXT("DhakaWesternStudy"));
        Game.scene.northwest.balconies = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalBalconies"));
        Game.scene.northwest.spans = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalSpans"));
        Game.scene.northwest.study = StreetPass == 50 && FParse::Param(FCommandLine::Get(), TEXT("DhakaNorthwestStudy"));
        Game.scene.historic.lanes = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalLanes"));
        Game.scene.historic.workshops = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalWorkshops"));
        Game.scene.historic.study = StreetPass == 49 && FParse::Param(FCommandLine::Get(), TEXT("DhakaHistoricStudy"));
        Game.scene.eastern.homes = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalHomes"));
        Game.scene.eastern.plots = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalPlots"));
        Game.scene.eastern.study = StreetPass == 48 && FParse::Param(FCommandLine::Get(), TEXT("DhakaEasternStudy"));
        Game.start(TCHAR_TO_UTF8(*(Runtime / TEXT("Dhaka.dhk"))),
                   SmokeFrame >= 0 ? "" : TCHAR_TO_UTF8(*(Saves / (FParse::Param(FCommandLine::Get(), TEXT("solo"))
                                                           ? TEXT("Solo.sav") : TEXT("Native.sav")))),
                   FParse::Param(FCommandLine::Get(), TEXT("home")));
        Replay.gateWalk = !ReplayCondition.IsEmpty() && !StreetPass && FParse::Param(FCommandLine::Get(), TEXT("DhakaGateWalk"));
        if (Replay.gateWalk)
            Replay.showHud = FParse::Param(FCommandLine::Get(), TEXT("DhakaReplayHUD"));
        Game.scene.originalUtilities = StreetPass == 39 && FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalUtilities"));
        Game.scene.originalEdges = StreetPass == 38 && FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalEdges"));
        if (StreetPass == 36 || StreetPass == 37 || StreetPass == 42 || StreetPass == 46 || (StreetPass >= 48 && StreetPass <= 57))
        {
            if (StreetPass == 37 && FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalMarket")))
                Game.city.shopHouses.clear();
            if ((StreetPass == 36 || StreetPass == 37) && FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalGates")))
                Game.city.apartmentGates.clear();
            if (FParse::Param(FCommandLine::Get(), TEXT("DhakaHideSigns")))
            {
                // Suppress lettering on the shared print atlas and each
                // building's sign band, leaving the geometry and HUD alone.
                for (auto& [Id, Mesh] : Game.city.meshes)
                {
                    const int Model = Dhaka::streetModel(Id);
                    for (size_t I = 0; I < Mesh.uv.size(); ++I)
                    {
                        auto& UV = Mesh.uv[I];
                        // The yard exposes both transit atlas panels and the
                        // separate front/back headers above the bus windows.
                        const auto Finish = Mesh.colors[I].A;
                        const bool BusPrint = (StreetPass >= 50 && StreetPass <= 57) && UV.X >= 0 &&
                                              ((Id >= 30 && Id <= 35) || (Id >= 630 && Id <= 635)) &&
                                              (Finish == 245 || Finish == 16 || Finish == 17);
                        if (BusPrint || Mesh.colors[I].A == 77 || (Model >= 1 && Model <= 16 && UV.X >= 0 &&
                            UV.Y > (Model <= 4 ? .862f : .749f)))
                        {
                            UV = {-2, 0};
                            Mesh.colors[I] = Dhaka::rgb(0x607877, 72);
                        }
                    }
                }
            }
        }
        if (ReplayCondition.IsEmpty() && SmokeFrame >= 0 && !AudioSmoke)
        {
            UE_LOG(LogTemp, Display, TEXT("Dhaka smoke save folder %s"), *Saves);
            Game.saves.saveFile = TCHAR_TO_UTF8(*(Saves / TEXT("DhakaSmoke.sav")));
            if (!Game.save() || !Game.restore())
                UE_LOG(LogTemp, Error, TEXT("Dhaka smoke save round trip failed"));
            Game.saves.saveFile.clear();
            if (CreatorPreview)
                Game.menus.setup.begin(Game);
        }
    }
    catch (const std::exception& Error)
    {
        UE_LOG(LogTemp, Error, TEXT("Dhaka startup error %s"), UTF8_TO_TCHAR(Error.what()));
        return false;
    }
    return true;
}

bool FDhakaStage::Start()
{
#if WITH_EDITOR && PLATFORM_MAC
    // Play In Editor can start repeatedly without going through Play.command or a build.
    if (GIsEditor)
    {
        const FString Project = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
        int32 Code = -1;
        FString Output, Error;
        if (!FPlatformProcess::ExecProcess(TEXT("/usr/bin/python3"), TEXT("bake.py"), &Code, &Output, &Error,
                                           *Project) || Code != 0)
        {
            UE_LOG(LogTemp, Error, TEXT("Dhaka bake failed (%d): %s %s"), Code, *Output, *Error);
            return false;
        }
    }
#endif
    Runtime = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Runtime"));
    if (Owner.GetNetMode() == NM_Client || Owner.Native)
    {
        // Only load geography and local decorative crowds. No Game::start,
        // local clock, save file or offline scripted commands on this path.
        OnlineView = MakeUnique<Dhaka::StreetClient>(Game);
        try
        {
            Game.loadData(TCHAR_TO_UTF8(*(Runtime / TEXT("Dhaka.dhk"))));
            Game.city.buildUmbrellas();
            Game.sim.culture = true;
            Game.shops.enableRoadTea();
        }
        catch (const std::exception& Error)
        {
            UE_LOG(LogTemp, Error, TEXT("Street load failed: %s"), UTF8_TO_TCHAR(Error.what()));
            return false;
        }
#if !UE_BUILD_SHIPPING
        FParse::Value(FCommandLine::Get(), TEXT("DhakaWalkTest="), WalkTest);
        if (WalkTest && !FApp::CanEverRender())
            return true;
#endif
    }
    Surface.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_Dhaka.M_Dhaka")));
    auto* Glass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_Glazing.M_Glazing"));
    if (!Glass)
        return false;
    Exterior.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_Exterior.M_Exterior")));
    GeneratedCast = !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginals")) &&
                    !FParse::Param(FCommandLine::Get(), TEXT("DhakaG2Cast"));
    Skin.Reset(LoadObject<UMaterialInterface>(nullptr, GeneratedCast ? TEXT("/Game/Dhaka/M_Cast.M_Cast")
                                                                  : TEXT("/Game/Dhaka/M_Person.M_Person")));
    Road.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_Road.M_Road")));
    ParticleMaterial.Reset(
        LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_WeatherParticles.M_WeatherParticles")));
    if (!Surface.IsValid() || !Exterior.IsValid() || !Skin.IsValid() || !Road.IsValid() || !ParticleMaterial.IsValid())
        return false;
    if (!OnlineView && !StartLocal())
        return false;
    TArray<uint8> Atlas;
    if (!FFileHelper::LoadFileToArray(Atlas, *(Runtime / TEXT("Interface.png"))) || Atlas.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("Missing Interface.png. Run prepare.py."));
        return false;
    }
    Game.city.images[Dhaka::Ui::InterfaceAtlas].bytes.assign(Atlas.GetData(), Atlas.GetData() + Atlas.Num());
    UE_LOG(LogTemp, Display, TEXT("Dhaka native simulation loaded %d residents including %d named profiles"),
           Game.city.censusPopulation + Game.city.fringePopulation, int32(Game.population.people.size()));
    if (!LoadPeople())
        return false;
    GConfig->GetInt(TEXT("Dhaka.Display"), TEXT("RenderScale"), SavedScale, GGameUserSettingsIni);
    const auto& Presets = Dhaka::RenderScales;
    if (std::find(Presets.begin(), Presets.end(), SavedScale) == Presets.end())
        SavedScale = 0;
    Game.renderScale = SavedScale;
    GConfig->GetBool(TEXT("Dhaka.Display"), TEXT("Performance"), SavedPerformance, GGameUserSettingsIni);
    if (SmokeFrame >= 0)
        SavedPerformance = FParse::Param(FCommandLine::Get(), TEXT("DhakaPerformance"));
    FString Profile;
    FParse::Value(FCommandLine::Get(), TEXT("DhakaProfile="), Profile);
    if (!ReplayCondition.IsEmpty() && Profile.IsEmpty())
        Profile = TEXT("M4");
    if (Profile == TEXT("M4") || Profile == TEXT("High"))
    {
        SavedPerformance = Profile == TEXT("M4");
        Game.renderScale = SavedScale = SavedPerformance ? 75 : 100;
    }
    else if (!Profile.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("Unknown DhakaProfile, expected M4 or High"));
        return false;
    }
    Game.performanceMode = SavedPerformance;
    GConfig->GetBool(TEXT("Dhaka.Audio"), TEXT("Ambience"), SavedAmbience, GGameUserSettingsIni);
    Game.ambience = SavedAmbience;
    auto LoadLevel = [](const TCHAR* Key, int& Value)
    {
        GConfig->GetInt(TEXT("Dhaka.Audio"), Key, Value, GGameUserSettingsIni);
        Value = FMath::Clamp(Value, 0, 100);
    };
    LoadLevel(TEXT("MusicVolume"), SavedLevels.music);
    LoadLevel(TEXT("DialogueVolume"), SavedLevels.dialogue);
    LoadLevel(TEXT("CityVolume"), SavedLevels.city);
    LoadLevel(TEXT("EffectsVolume"), SavedLevels.effects);
    Game.levels = SavedLevels;
    SetupWorld();
    if (GeneratedCast && FApp::CanEverRender() && !FParse::Param(FCommandLine::Get(), TEXT("DhakaFullPoses")))
        PrepareWalkerPoses();
    Materials.Add(-11, TStrongObjectPtr<UMaterialInterface>(UMaterialInstanceDynamic::Create(Glass, WorldRoot)));
    if (FApp::CanEverRender() && !OnlineView)
        PrepareStreet(true);
    if (SmokeFrame >= 0)
        CheckAnimation();
    return true;
}

void FDhakaStage::SetupWorld()
{
    UWorld* World = Owner.GetWorld();
    Camera = World->SpawnActor<ACameraActor>();
    Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    auto& Post = Camera->GetCameraComponent()->PostProcessSettings;
    BaseExposure = Post.AutoExposureBias;
    Post.bOverride_AutoExposureBias = true;
    Post.bOverride_AmbientOcclusionIntensity = true;
    Post.bOverride_ScreenSpaceReflectionIntensity = true;
    Post.bOverride_AmbientOcclusionRadius = true;
    // Street characters stand about 34 Unreal units tall. Keep the occlusion
    // close to the feet and wheels even when the camera pulls back.
    Post.bOverride_AmbientOcclusionRadiusInWS = true;
    Post.AmbientOcclusionRadiusInWS = true;
    Post.AmbientOcclusionRadius = 14.f;
    Post.bOverride_AmbientOcclusionBias = true;
    Post.AmbientOcclusionBias = .85f;
    Post.bOverride_AmbientOcclusionPower = true;
    Post.AmbientOcclusionPower = 1.45f;
    Post.bOverride_ScreenSpaceReflectionMaxRoughness = true;
    Post.ScreenSpaceReflectionMaxRoughness = .48f;
    Post.bOverride_ScreenSpaceReflectionQuality = true;
    Post.bOverride_BloomIntensity = true;
    Post.bOverride_ColorGain = true;
    Post.bOverride_ColorGainShadows = true;
    Post.bOverride_ColorGainHighlights = true;
    Post.bOverride_ColorSaturation = true;

    Owner.SetViewTarget(Camera);
    WorldRoot = World->SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(WorldRoot);
    WorldRoot->SetRootComponent(Root);
    Root->RegisterComponent();
    Road.Reset(UMaterialInstanceDynamic::Create(Road.Get(), WorldRoot));
    Sun = NewObject<UDirectionalLightComponent>(WorldRoot);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetAtmosphereSunLight(true);
    if (OnlineView)
        Sun->SetForwardShadingPriority(1);
    Sun->SetLightSourceSoftAngle(2.4f);
    Sun->SetShadowBias(.26f);
    Sun->SetCascadeTransitionFraction(.16f);
    Sun->SetShadowDistanceFadeoutFraction(.22f);
    Sun->ContactShadowLength = .028f;
    Sun->ContactShadowCastingIntensity = .56f;
    Sun->RegisterComponent();
    // A broad, diffuse sky fill keeps faces and dark outfits readable in
    // the gaps between streetlights. Channel 1 is reserved for people.
    PedestrianFill = NewObject<UDirectionalLightComponent>(WorldRoot);
    PedestrianFill->SetMobility(EComponentMobility::Movable);
    PedestrianFill->SetCastShadows(false);
    PedestrianFill->SetAtmosphereSunLight(false);
    PedestrianFill->SetVolumetricScatteringIntensity(0);
    PedestrianFill->SetLightingChannels(false, true, false);
    PedestrianFill->SetLightColor(FLinearColor(.69f, .81f, 1));
    PedestrianFill->SetSpecularScale(0);
    PedestrianFill->SetVisibility(false);
    PedestrianFill->RegisterComponent();
    auto* Atmosphere = NewObject<USkyAtmosphereComponent>(WorldRoot);
    Atmosphere->RegisterComponent();
    Sky = NewObject<USkyLightComponent>(WorldRoot);
    Sky->SetMobility(EComponentMobility::Movable);
    // Let the renderer spread sky updates across frames. Synchronous
    // recapture every 30 game minutes stalled normal-speed apartment play.
    Sky->SetRealTimeCapture(true);
    // Warm light reflected up from the paving and floor.
    Sky->SetLowerHemisphereColor(FLinearColor(.073f, .052f, .047f));
    Sky->RegisterComponent();
    Fog = NewObject<UExponentialHeightFogComponent>(WorldRoot);
    Fog->SetStartDistance(480);
    Fog->SetFogMaxOpacity(.62f);
    Fog->RegisterComponent();
    SetupWeather();
    if (FParse::Param(FCommandLine::Get(), TEXT("DhakaRecordAudio")))
        if (auto* Mixer = FAudioDeviceManager::GetAudioMixerDeviceFromWorldContext(&Owner))
            Mixer->StartRecording(nullptr, 60);
    // The wave retains the mixer while the audio thread drains on shutdown.
    // Stereo positioning is already relative to the player, independent of zoom.
    try
    {
        Ambience = MakeShared<Dhaka::Soundscape, ESPMode::ThreadSafe>(TCHAR_TO_UTF8(*(Runtime / TEXT("Ambience"))));
        auto* Component = NewObject<UAudioComponent>(WorldRoot);
        Component->bAutoActivate = false;
        Component->bAllowSpatialization = false;
        Component->RegisterComponent();
        auto* Wave = NewObject<UDhakaSoundscapeWave>(Component);
        Wave->Mixer = Ambience;
        Wave->NumChannels = 2;
        Wave->SetSampleRate(Dhaka::Soundscape::Rate);
        Wave->Duration = INDEFINITELY_LOOPING_DURATION;
        Component->SetSound(Wave);
        Component->Play();
    }
    catch (const std::exception& Error)
    {
        UE_LOG(LogTemp, Warning, TEXT("Dhaka ambience unavailable. Run prepare.py. %s"), UTF8_TO_TCHAR(Error.what()));
    }
    for (auto& Sound : Sounds)
    {
        Sound.Component = NewObject<UAudioComponent>(WorldRoot);
        Sound.Component->bAutoActivate = false;
        Sound.Component->bAllowSpatialization = false;
        Sound.Component->RegisterComponent();
    }
}

static FVector StageAxis(Dhaka::V3 P)
{
    return FVector(P.Z, P.X, P.Y);
}

void FDhakaStage::SetCamera(const Dhaka::Camera& V)
{
    Camera->SetActorLocationAndRotation(StageAxis(V.Position) * 100,
                                        FRotationMatrix::MakeFromXZ(StageAxis(V.Forward), StageAxis(V.Up)).Rotator());
    auto* Lens = Camera->GetCameraComponent();
    Lens->bOverrideAspectRatioAxisConstraint = true;
    Lens->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
    Lens->SetProjectionMode(V.Ortho ? ECameraProjectionMode::Orthographic : ECameraProjectionMode::Perspective);
    Lens->SetOrthoWidth(V.Width * 100.f);
    const float Aspect = float(Input.Width) / Input.Height;
    Lens->SetFieldOfView(
        2 * FMath::RadiansToDegrees(FMath::Atan(Aspect * FMath::Tan(FMath::DegreesToRadians(V.Fov * .5f)))));
    // Optional close-up of the actual animated household member. Use the
    // same lights, materials and exposure as the apartment shoulder camera.
    if (CastingPreview)
    {
        for (const auto& D : Game.scene.draws)
        {
            if (!D.character || D.actorKey.first != Dhaka::Role::Family || D.actorKey.second != Game.household.selected)
                continue;
            FVector Target = StageAxis(D.Origin + D.Y * 1.532f) * 100;
            FVector Aim = StageAxis(D.Z + D.X * (Game.household.selected ? .11f : -.08f)).GetSafeNormal();
            FVector Eye = Target - Aim * 132 + FVector(0,0,10);
            Camera->SetActorLocationAndRotation(Eye, (Target - Eye).Rotation());
            Lens->SetFieldOfView(2 * FMath::RadiansToDegrees(FMath::Atan(Aspect * .195f)));
            auto& Focus = Lens->PostProcessSettings;
            Focus.bOverride_DepthOfFieldFocalDistance = true;
            Focus.DepthOfFieldFocalDistance = 121;
            Focus.bOverride_DepthOfFieldFstop = true;
            Focus.DepthOfFieldFstop = 3.5f;
            break;
        }
    }
    const auto& Weather = Game.sim.weather;
    const float Minute = V.Minute + Game.sim.fraction;
    const float Noon = .5f * (Weather.sunrise + Weather.sunset);
    const float HalfDay = .5f * (Weather.sunset - Weather.sunrise);
    const float Offset = FMath::Abs(Minute - Noon);
    const float Phase = Offset <= HalfDay ? Offset / HalfDay : 1 + (Offset - HalfDay) / (720 - HalfDay);
    const float Elevation = FMath::Cos(Phase * HALF_PI) * Weather.sunHeight;
    const float Day = FMath::SmoothStep(-.2f, .22f, Elevation);
    const float High = FMath::SmoothStep(.04f, .74f, Elevation);
    const float Azimuth = 70 * FMath::Sin((Minute - Noon) * PI / 720);
    const float NewNight = 1 - FMath::SmoothStep(-.14f, .11f, Elevation);
    if (NewNight != Night)
    {
        Night = NewNight;
        for (auto& Pair : Materials)
            if (Pair.Key != -10)
                CastChecked<UMaterialInstanceDynamic>(Pair.Value.Get())->SetScalarParameterValue(TEXT("Night"), Night);
    }
    const bool Neutral = V.Ortho || Game.menus.panel == Dhaka::Panel::Wardrobe;
    if (Neutral)
        Exposure = {};
    Lens->PostProcessSettings.AutoExposureBias = BaseExposure + (Neutral ? 0.f :
        Exposure.update(Game.scene.frameDt, Night, Game.avatar.inside && !Game.household.blackout(),
                        bool(Game.avatar.room), Dhaka::Atmosphere::shopPower(Game.sim)));
    const bool Outdoors =
        Game.menus.panel != Dhaka::Panel::Wardrobe && !Game.avatar.inside && !Game.avatar.room &&
        (Game.avatar.tracked < 0 || Game.population.people[Game.avatar.tracked].activity == Dhaka::Travel || V.Ortho);
    // The cutaway rooms have no ceiling to bounce light onto a face.
    // Reuse the character-only channel, leaving outages and wide shots alone.
    const bool IndoorShoulder = Game.household.solo() && Game.avatar.shoulder &&
        Game.menus.panel != Dhaka::Panel::Wardrobe &&
        ((Game.avatar.inside && !Game.household.blackout() &&
          (!Game.household.family[Game.household.selected].current() || Game.avatar.home.hall())) ||
         (Game.avatar.room && !Game.avatar.room.table));
    const bool Window = IndoorShoulder || (Game.avatar.room && Game.avatar.room.table) ||
                        Game.menus.panel == Dhaka::Panel::Wardrobe;
    // The street occlusion radius spans most of a face in the flat.
    // Preserve some contact under the chin without blackening the eye sockets.
    const bool CloseView = Window || CastingPreview ||
        (!V.Ortho && Game.avatar.shoulder && (Game.avatar.inside || Game.avatar.room));
    Lens->PostProcessSettings.AmbientOcclusionIntensity = ReducedEffects ? 0.f : (CloseView ? .20f : .53f);
    const bool Street = Outdoors && !V.Ortho;
    StreetLighting = Street ? Dhaka::Atmosphere::streetLight(Day, High, Weather) : Dhaka::Atmosphere::StreetLight{};
    const auto& Light = StreetLighting;
    const bool Fill = (Outdoors || Window) && !V.Ortho;
    PedestrianFill->SetVisibility(Fill);
    if (Fill)
    {
        PedestrianFill->SetWorldRotation(FRotator(Window ? -14 : -29, Camera->GetActorRotation().Yaw + 24, 0));
        PedestrianFill->SetLightColor(Window ? FMath::Lerp(FLinearColor(1,.87f,.78f), FLinearColor(1,.91f,.85f), Day) :
            FMath::Lerp(FLinearColor(.79f, .81f, 1), FLinearColor(1, .89f, .82f), Day));
        PedestrianFill->SetIntensity(Window ? FMath::Lerp(1.38f, 1.88f, Day) :
            FMath::Lerp(.82f, .75f, Day) + .14f * Weather.cloud + .34f * Light.blueHour);
    }
    const float Cloud = Outdoors ? Weather.cloud : .32f;
    Sun->SetWorldRotation(FRotator(-10 - 60 * FMath::Abs(Elevation), Azimuth, 0));
    // A common world-space key for the painted colour planes. Leave cast
    // shadows and light visibility to Unreal, including under the awnings.
    const FVector Key = -Sun->GetForwardVector();
    PaintSun = FLinearColor(Key.X, Key.Y, Key.Z, .32f + .68f * Day * (1 - .7f * Cloud));
    auto Swatch = [](int RGB)
    {
        const auto C = Dhaka::rgb(RGB);
        const auto Linear = FLinearColor::FromSRGBColor(FColor(C.R, C.G, C.B));
        return Linear / FMath::Max3(Linear.R, Linear.G, Linear.B);
    };
    static const FLinearColor Ink = Swatch(Dhaka::Palette::Ink), River = Swatch(Dhaka::Palette::River);
    PaintShade = FMath::Lerp(Ink, River, Outdoors ? Weather.rain : 0.f);
    PaintShade.A = Outdoors ? Weather.wetness : 0.f;
    Sun->SetIntensity(FMath::Lerp(.46f, 3.55f + High * 1.58f, Day) * (1 - .68f * Cloud) *
                      (Window ? 1-.43f*Day : 1 + .11f * Light.sun) +
                      (Outdoors ? 4.8f * Weather.flash : 0));
    // Broaden shadows near the horizon and soften direct sun under cloud.
    const float Twilight = 4 * Day * (1 - Day);
    Sun->SetLightSourceAngle(3.6f + 2.4f * Twilight + 6 * Cloud + 2 * Light.lowSun);
    // Limit contrast in the cascaded shadow maps too. The contact map
    // still anchors feet and tyres even under a fully overcast sky.
    const float ShadeFill = Outdoors ? .06f + .31f * Cloud + .09f * Weather.haze : .13f + .22f * Cloud;
    Sun->SetShadowAmount(1.f - Day * ShadeFill - .08f * Light.blueHour);
    const auto Warm = FMath::Lerp(Window ? FLinearColor(1,.84f,.70f) : FLinearColor(1,.54f,.29f),
                                   FLinearColor(1, .88f, .72f), High);
    auto Direct = FMath::Lerp(FLinearColor(.47f, .55f, 1), Warm, Day);
    // Carry the last orange sunlight past the point where the blue
    // skylight takes over. Do not warm the lightning flash.
    Direct = FMath::Lerp(Direct, FLinearColor(1, .80f, .55f), .55f * Light.sun * High);
    Direct = FMath::Lerp(Direct, FLinearColor(1, .46f, .19f), Light.lowSun);
    Sun->SetLightColor(FMath::Lerp(Direct, FLinearColor(.61f, .77f, 1), Outdoors ? Weather.flash : 0));
    // Diffuse skylight replaces part of the direct light lost on overcast days.
    const float Ambient = Outdoors ? FMath::Lerp(2.22f, 1.52f, Day) * (1 + .20f * Cloud)
                                   : FMath::Lerp(1.85f, 1.24f, Day);
    // Bright rain clouds otherwise wash out light vehicles against flooded streets.
    Sky->SetIntensity(Ambient * (Outdoors ? 1.f - .32f * Day * Weather.rain : 1.f) +
                      (Outdoors ? .82f * Weather.flash : 0));
    const auto AmbientTint = FMath::Lerp(FLinearColor(.66f, .70f, 1), FLinearColor(1,.97f,.95f), Day);
    Sky->SetLightColor(FMath::Lerp(AmbientTint, FLinearColor(.68f, .82f, 1),
                                    .75f * Light.sun + .24f * Light.blueHour));
    SetWeatherLighting(Day, Twilight, Street);
    const float Hour = Minute / 60;
    if (!Sky->IsRealTimeCaptureEnabled() && FMath::Abs(Hour - LastSkyHour) > .5f)
    {
        Sky->RecaptureSky();
        LastSkyHour = Hour;
    }
}

void FDhakaStage::ReadLights()
{
    using Dhaka::Fixture;
    const float Service = Game.avatar.room ? Dhaka::Atmosphere::shopPower(Game.sim) : 0.f;
    // Scene::street sorts outdoor fixtures by distance, then appends any
    // interior light. Fade shadows before two lights trade places in the pool.
    const auto& Lights = Game.scene.lights;
    const size_t Limit = ReducedEffects ? 2 : 4;
    const float Cutoff = Lights.size() > Limit && (Lights[Limit].kind == Fixture::Street || Lights[Limit].kind == Fixture::Shop)
                             ? (Lights[Limit].position.flat() - Game.avatar.center).length()
                             : 12.f;
    int32 IndoorCount = 0, OutdoorCount = 0, ShadowCount = 0;
    auto Spot = [&](bool Shadows, const Dhaka::Atmosphere::Cone& Beam) -> USpotLightComponent*
    {
        auto& Pool = Shadows ? ShadowFixtures : StreetFixtures;
        auto& Count = Shadows ? ShadowCount : OutdoorCount;
        if (Count == Pool.Num())
        {
            auto* Cone = NewObject<USpotLightComponent>(WorldRoot);
            Cone->SetMobility(EComponentMobility::Movable);
            Cone->SetCastShadows(Shadows);
            Cone->SetShadowBias(.32f);
            Cone->ShadowResolutionScale = .5f;
            Cone->RegisterComponent();
            Pool.Add(Cone);
        }
        auto* Cone = Pool[Count++];
        Cone->SetWorldRotation(StageAxis(Beam.direction).Rotation());
        Cone->SetInnerConeAngle(Beam.inner);
        Cone->SetOuterConeAngle(Beam.outer);
        return Cone;
    };
    const float ShopStrength = Dhaka::Atmosphere::shopLight(Game.sim, Night);
    const Dhaka::V2 ToSun{PaintSun.G, -PaintSun.R};
    for (const auto& Source : Lights)
    {
        const auto& [P, Range, Kind, Atlas, Fade, WallNormal] = Source;
        const bool Street = Kind == Fixture::Street;
        const bool Shop = Kind == Fixture::Shop;
        const bool IsPoint = Kind == Fixture::Interior;
        const float Bounce = Shop && Atlas >= 1 && Atlas <= 16
            ? .52f * StreetLighting.reflected(WallNormal, ToSun) : 0.f;
        float Power = Shop ? ShopStrength : Night;
        FLinearColor Colour = Street ? FLinearColor(1, .8f, .53f) : FLinearColor(1, .68f, .43f);
        if (Game.avatar.room)
        {
            // The ceiling shades dim together. Keep a soft return for
            // anyone still at the till or walking back to the exit.
            Power = IsPoint ? FMath::Lerp(.4f, .72f + 2.45f * Service, Night)
                          : Service * FMath::Lerp(.08f, 1.f, Night);
            Colour = IsPoint ? FLinearColor(1, .83f, .69f) : FLinearColor(1, .69f, .39f);
        }
        else if (Kind == Fixture::Window)
            Colour = FLinearColor(.44f, .68f, 1);
        if ((Power + Bounce) * Fade <= 0)
            continue;
        if (Shop)
        {
            Colour = Atlas >= 8 && Atlas <= 10 ? FLinearColor(.68f, .85f, 1) : FLinearColor(1, .54f, .25f);
            if (Atlas >= 1 && Atlas <= 16)
                ReadTexture(Atlas); // An off-camera shop may still light the pavement.
            if (const auto* Sign = SignColours.Find(Atlas))
                Colour = FMath::Lerp(Colour, *Sign, .24f);
            // Reuse the pooled cone and its distance fade. Mix in linear
            // light before normalizing for the light component's RGB8 tint.
            if (const auto* Wall = WallColours.Find(Atlas); Wall && Bounce > 0)
            {
                const auto Light = Colour * Power + *Wall * Sun->GetLightColor() * Bounce;
                Power = FMath::Max3(Light.R, Light.G, Light.B);
                if (Power > 0)
                    Colour = FLinearColor(Light.R / Power, Light.G / Power, Light.B / Power);
            }
            if (Power <= 0) continue;
        }
        const auto Beam = Dhaka::Atmosphere::cone(Source, Night);
        auto Illuminate = [&](UPointLightComponent* Light, float Weight)
        {
            Light->SetVisibility(true);
            Light->SetUseInverseSquaredFalloff(IsPoint);
            Light->SetLightFalloffExponent(Shop ? 3.8f : Street ? 4.f : 2.4f);
            Light->SetLightColor(Colour);
            Light->SetSpecularScale(Shop ? .18f * ShopStrength / Power : Street ? .32f : IsPoint ? .48f : .23f);
            Light->SetSourceRadius(Street ? 18.f : Shop ? 22.f : IsPoint ? 7.f : 16.f);
            Light->SetSoftSourceRadius(Shop ? 28.f : Street ? 20.f : 9.f);
            Light->SetWorldLocation(StageAxis(P) * 100);
            Light->SetAttenuationRadius(Range * 100);
            Light->SetIntensity(Power * Fade * Weight * (IsPoint ? 36.f * Range * Range : Beam.intensity));
        };
        if (Street || Shop)
        {
            // Keep the same colour, reach and total power for all twelve
            // fixtures. Only the narrow transition band needs two cones.
            const float Distance = (P.flat() - Game.avatar.center).length();
            const float Shadow = FMath::SmoothStep(0.f, .45f, Cutoff - Distance) *
                                 (Shop ? FMath::SmoothStep(.04f, .55f, Night) : 1.f);
            if (Shadow > 0)
                Illuminate(Spot(true, Beam), Shadow);
            if (Shadow < 1)
                Illuminate(Spot(false, Beam), 1 - Shadow);
        }
        else if (!IsPoint)
            Illuminate(Spot(false, Beam), 1);
        else
        {
            if (IndoorCount == Fixtures.Num())
            {
                auto* Point = NewObject<UPointLightComponent>(WorldRoot);
                Point->SetMobility(EComponentMobility::Movable);
                Point->SetCastShadows(false);
                Point->RegisterComponent();
                Fixtures.Add(Point);
            }
            Illuminate(Fixtures[IndoorCount++], 1);
        }
    }
    for (int32 I = ShadowCount; I < ShadowFixtures.Num(); ++I)
        ShadowFixtures[I]->SetVisibility(false);
    for (int32 I = IndoorCount; I < Fixtures.Num(); ++I)
        Fixtures[I]->SetVisibility(false);
    for (int32 I = OutdoorCount; I < StreetFixtures.Num(); ++I)
        StreetFixtures[I]->SetVisibility(false);
}

void FDhakaStage::Play(const Dhaka::Audio& Cue)
{
    const auto& Name = Cue.name;
    if (Cue.Channel < 0 || Cue.Channel >= UE_ARRAY_COUNT(Sounds))
        return;
    auto& Sound = Sounds[Cue.Channel];
    Sound.Component->Stop();
    Sound.PCM.Reset();
    Sound.Seconds = 0;
    if (Name.empty())
        return;
    const FString File = Runtime / (FString(UTF8_TO_TCHAR(Name.c_str())) + TEXT(".pcm"));
    const int32 Channels = Cue.Loop ? 2 : 1;
    if (!FFileHelper::LoadFileToArray(Sound.PCM, *File) || Sound.PCM.IsEmpty() ||
        Sound.PCM.Num() % (Channels * sizeof(int16)))
    {
        UE_LOG(LogTemp, Warning, TEXT("Missing or invalid audio %s"), *File);
        return;
    }
    Sound.Seconds = Sound.PCM.Num() / (44100.f * Channels * sizeof(int16));
    USoundWaveProcedural* Wave;
    if (Cue.Loop)
    {
        auto* Music = NewObject<UDhakaMusicWave>(Sound.Component);
        Music->PCM = MoveTemp(Sound.PCM);
        Wave = Music;
    }
    else
    {
        Wave = NewObject<USoundWaveProcedural>(Sound.Component);
        Wave->QueueAudio(Sound.PCM.GetData(), Sound.PCM.Num());
    }
    Wave->NumChannels = Channels;
    Wave->SetSampleRate(44100);
    Wave->Duration = INDEFINITELY_LOOPING_DURATION;
    Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
    Sound.Gain = Cue.Volume;
    if (SmokeFrame >= 0)
        UE_LOG(LogTemp, Display, TEXT("Dhaka cue %s, %d channels, %.3f seconds"), *File, Channels, Sound.Seconds);
    Sound.Component->SetSound(Wave);
    Sound.Applied = CueGain(Cue.Channel);
    Sound.Component->SetVolumeMultiplier(Sound.Applied);
    Sound.Component->Play();
}

float FDhakaStage::CueGain(int32 Channel) const
{
    using Dhaka::Audio;
    const auto& Levels = Game.levels;
    float Level = Channel == Audio::Score ? Levels.music * (1 - .68f * Duck)
                  : Channel == Audio::Neighbour ? Levels.dialogue
                  : Channel == Audio::Thunder ? Levels.effects * (1 - .78f * Duck)
                  : Levels.effects;
    return Sounds[Channel].Gain * Level * .01f;
}

void FDhakaStage::UpdateAudio(float Dt)
{
    using Dhaka::Audio;
    const auto& Levels = Game.levels;
    if (Game.ambience != SavedAmbience || Levels != SavedLevels)
    {
        SavedAmbience = Game.ambience;
        SavedLevels = Levels;
        GConfig->SetBool(TEXT("Dhaka.Audio"), TEXT("Ambience"), SavedAmbience, GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Dhaka.Audio"), TEXT("MusicVolume"), Levels.music, GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Dhaka.Audio"), TEXT("DialogueVolume"), Levels.dialogue, GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Dhaka.Audio"), TEXT("CityVolume"), Levels.city, GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Dhaka.Audio"), TEXT("EffectsVolume"), Levels.effects, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    const bool Speaking = Sounds[Audio::Neighbour].Seconds > 0 && Levels.dialogue > 0;
    Duck += ((Speaking ? 1.f : 0.f) - Duck) * (1 - FMath::Exp(-Dt / (Speaking ? .055f : .36f)));
    for (int32 Channel = 0; Channel < Audio::Count; ++Channel)
    {
        auto& S = Sounds[Channel];
        if (S.Seconds <= 0)
            continue;
        float Gain = CueGain(Channel);
        if (S.Applied != Gain)
        {
            S.Component->SetVolumeMultiplier(Gain);
            S.Applied = Gain;
        }
    }
    if (Ambience)
        Ambience->update(Game, Dt, Duck);
}

void FDhakaStage::ApplyDisplaySettings()
{
    // Adapt the passes only. Keep the player's scale and saved profile
    // intact, and carry the street budget across vehicle entry and exit.
    const bool Street = !Game.avatar.inside && !Game.avatar.room && !Game.scene.camera.Ortho &&
                        Game.menus.panel == Dhaka::Panel::None && !MapOnly;
    // Readback and JPEG encoding are outside gameplay. Hold the requested
    // profile for the whole movie and measure performance in a separate run.
    StreetLoad.sample(Street && !Replay.showcase ? FApp::GetDeltaTime() : 0.);
    if (!AppliedPercent || Game.performanceMode != SavedPerformance)
        UE_LOG(LogTemp, Display, TEXT("Dhaka performance mode %s"), Game.performanceMode ? TEXT("on") : TEXT("off"));
    // Keep the cascade boundaries fixed through temporary load changes.
    // Redistributing the maps moves every shadow edge in the view at once.
    if (!AppliedPercent || Game.performanceMode != SavedPerformance)
    {
        Sun->SetDynamicShadowDistanceMovableLight(Game.performanceMode ? 3500 : (PLATFORM_MAC ? 5200 : 9500));
        Sun->SetDynamicShadowCascades(Game.performanceMode ? 2 : 3);
    }
    const bool Fast = Game.performanceMode || StreetLoad.busy;
    if (!AppliedPercent || Fast != ReducedEffects)
    {
        ReducedEffects = Fast;
        auto& Post = Camera->GetCameraComponent()->PostProcessSettings;
        Post.ScreenSpaceReflectionIntensity = Fast ? 0.f : 62.f;
        Post.BloomIntensity = Fast ? 0.f : .24f;
        UE_LOG(LogTemp, Display, TEXT("Dhaka reduced effects %s"), Fast ? TEXT("on") : TEXT("off"));
    }
    if (Game.renderScale != SavedScale || Game.performanceMode != SavedPerformance)
    {
        SavedScale = Game.renderScale;
        SavedPerformance = Game.performanceMode;
        GConfig->SetBool(TEXT("Dhaka.Display"), TEXT("Performance"), SavedPerformance, GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Dhaka.Display"), TEXT("RenderScale"), SavedScale, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    const int32 Percent = Dhaka::renderPercent(SavedScale, Input.Width, Input.Height);
    if (AppliedPercent == Percent)
        return;
    static auto* Scale = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    Scale->Set(float(Percent), ECVF_SetByGameSetting, TEXT("DhakaDisplay"));
    AppliedPercent = Percent;
    UE_LOG(LogTemp, Display, TEXT("Dhaka display %dx%d, 3D scale %g%% (setting %d)"),
           Input.Width, Input.Height, Scale->GetFloat(), SavedScale);
}

void FDhakaStage::Tick(float Dt)
{
    const int32 ViewFrames = StreetPass == 32 ? CrowdWarmup + CrowdFrames : BuildingFrames;
    static const bool PilotTiming = FParse::Param(FCommandLine::Get(), TEXT("DhakaPilotTiming"));
    if (Failed)
        return;
    if (OnlineView)
        return WalkFrame(Dt);
    const double StartSeconds = FPlatformTime::Seconds();
    Owner.GetViewportSize(Input.Width, Input.Height);
    if (Input.Width <= 0 || Input.Height <= 0)
        return;
    Input.Dt = Dt;
    for (auto& S : Sounds)
    {
        if (S.Seconds <= 0 || &S == &Sounds[Dhaka::Audio::Score])
            continue;
        // Allow the queued tail to reach the device before stopping the wave.
        auto* Wave = CastChecked<USoundWaveProcedural>(S.Component->GetSound());
        int32 Bytes = S.Component->IsPlaying() ? Wave->GetAvailableAudioByteCount() : 0;
        S.Seconds = Bytes ? Bytes / (44100.f * sizeof(int16)) + .09f : FMath::Min(.09f, S.Seconds) - Dt;
        if (S.Seconds <= 0)
            S.Component->Stop();
    }
    try
    {
        if (SmokeFrame < 0)
            Poll();
        else if (AudioSmoke)
        {
            ++SmokeFrame;
            Listening.input(Game, Input, Replay);
        }
        else if (!ReplayCondition.IsEmpty())
        {
            if (SmokeFrame == 0)
                Replay.begin(Game, TCHAR_TO_UTF8(*ReplayCondition));
            if (++SmokeFrame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (StreetPass)
            {
                const int32 Index = (SmokeFrame - 1) / ViewFrames;
                if (Index >= StreetPassViews(StreetPass, Game.city).Num())
                    Game.quit = true;
                else if ((SmokeFrame - 1) % ViewFrames == 0 && !(StreetPass == 44 && Index > 0 && Index < 4))
                {
                    const auto& View = StreetPassViews(StreetPass, Game.city)[Index];
                    Game.explore(Game.city.home);
                    // Step behind the lens for close inspections of low fixtures.
                    float StandOff = StreetPass >= 12 ? View.Size * 2.5f : .45f;
                    if (StreetPass >= 17)
                        StandOff += .32f; // Keep the player's umbrella behind the free camera.
                    Game.avatar.center = View.Map ? View.Target() - Dhaka::forward(View.Turn) * StandOff
                                                  : Dhaka::Banasree::street(View.X, 0);
                    Game.avatar.yaw = View.Map ? View.Turn : Dhaka::Banasree::axis(View.X).yaw() + View.Turn;
                    Game.avatar.zoom = View.Size;
                    if (View.Driver)
                    {
                        Game.avatar.driving = true;
                        Game.player.sedan.pos = Game.avatar.center = View.Target();
                        Game.player.sedan.dir = Dhaka::forward(Game.avatar.yaw);
                    }
                    if (View.Feet)
                    {
                        Game.avatar.center = View.Target();
                        Game.avatar.zoom = .56f;
                    }
                    if (View.Shoulder)
                    {
                        Game.avatar.center = View.Target();
                        Game.avatar.shoulder = View.Shoulder;
                        Game.avatar.shoulderOffset = float(View.Shoulder);
                        Game.avatar.shoulderTight = 1;
                        Game.avatar.armLength = 100;
                    }
                    if (StreetPass >= 14)
                    {
                        Game.transport.traffic.clear();
                        Game.transport.refreshIn = 0;
                    }
                    if (StreetPass >= 17)
                    {
                        const auto* Minutes = StreetPass == 30 ? WaterMinutes :
                                              StreetPass == 22 ? DistanceMinutes :
                                              StreetPass == 18 ? AtmosphereMinutes : LifeMinutes;
                        Game.sim.clock = StreetPass == 53 && ReplayCondition == TEXT("night") ? 1350 :
                                         StreetPass == 42 && ReplayCondition == TEXT("night") ? 1120 :
                                         StreetPass >= 37 ? (ReplayCondition == TEXT("rain") ? 67210 : 480) :
                                         StreetPass == 36 ? 480 : StreetPass == 32 ? (Index ? 1100 : 460) :
                                         StreetPass == 31 ? NightMinutes[Index / 2] :
                                         Minutes[Index / 2][ReplayCondition == TEXT("rain") ? 1 : 0];
                        if (StreetPass == 44 && Index < 8)
                            Game.sim.clock = ReplayCondition == TEXT("rain") ? 51205 : 805;
                        if (StreetPass >= 45)
                        {
                            if (StreetPass == 45)
                            {
                                const auto Hours = Dhaka::CityDay::forDay(0);
                                const int32 WeatherMinutes[] = {Hours.opens, FMath::RoundToInt(Dhaka::weatherAt(0).sunset),
                                                                Hours.closes + 21, 67210, 480};
                                Game.sim.clock = Index < 5 ? WeatherMinutes[Index] : Index == 10 ? WeatherMinutes[2] : 67210;
                            }
                            else if (StreetPass == 46 && (Index == 8 || Index == 9) && ReplayCondition == TEXT("day"))
                                Game.sim.clock = 805; // Match the markets during active lunchtime trading.
                            Game.sim.fraction = 0;
                            Game.sim.speed = 0;
                            Game.scene.animations.clear();
                        }
                        Game.sim.weather = Dhaka::weatherAt(Game.sim.clock);
                        Game.scene.seconds = StreetPass >= 18 ? 2.f : Index == 8 ? 3.69f : Index == 9 ? 1.12f : 0.f;
                        if (StreetPass == 44 && Index < 5)
                        {
                            // A cut from the moving departure to a frozen grip
                            // must not inherit the last walking heading.
                            Game.scene.animations.clear();
                            Game.sim.speed = Index == 0 ? 1 : 0;
                            Game.sim.fraction = 0;
                            const int Site = Game.city.guideDoor({LunchDistrict, false}).id;
                            Game.scene.seconds = (Index == 0 ? 17.15f : 15.1f) - Site % 11;
                        }
                        if (StreetPass == 42)
                            Game.scene.seconds = 8.1f - Game.city.guideDoor({Game.city.home, true}).id % 11;
                        if (StreetPass == 45 && View.Shoulder)
                        {
                            const auto* Stop = FindGuideStop(Game, {Game.city.home, true});
                            if (!Stop || !Stop->staffed)
                                throw std::runtime_error("Missing Shital counter in G45");
                            Dhaka::frameCounter(Game, *Stop, false, .32f);
                            Game.avatar.shoulder = View.Shoulder;
                            Game.avatar.shoulderOffset = View.Shoulder;
                        }
                        if (StreetPass == 32)
                        {
                            Game.sim.speed = 1;
                            Game.sim.fraction = 0;
                            Game.scene.seconds = Index ? 2.f : 13.3f;
                        }
                        Game.population.planDay();
                        Game.population.updatePeople();
                    }
                    if (StreetPass == 40 && (Index == 2 || Index == 5))
                        Dhaka::TrafficPreview::queue(Game, 3);
                    if (StreetPass == 14)
                    {
                        if (Index >= 3 && Index <= 5)
                            Dhaka::TrafficPreview::queue(Game, Index == 3 ? 3 : Index == 4 ? 5 : 11);
                        if (Index == 6)
                        {
                            const auto& School = Game.population.people.at(150).first;
                            Game.sim.clock = Game.sim.clock / 1440 * 1440 + School.end() - School.travel;
                            Game.population.updatePeople();
                        }
                    }
                }
                Input.Dt = .05f;
            }
            else if (AnimationPreview)
                Dhaka::AnimationPreview::input(Game, Input, Replay, AnimationFrame);
            else if (LineupPreview)
            {
                Input.Dt = .05f;
                Game.menus.open(Dhaka::Panel::Wardrobe);
                const int Shot = (SmokeFrame - 1) / 20;
                const int First = 4 * (FittingPreview ? Shot / 3 : Shot);
                if (ClothPreview)
                {
                    if (SmokeFrame > 140)
                        Game.quit = true;
                    else if (SmokeFrame > 20)
                        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                            FString::Printf(TEXT("Turn-%03d.png"), SmokeFrame - 21), false, false);
                }
                else if (RigPreview ? Shot >= 6 : First >= Dhaka::DesignCount)
                    Game.quit = true;
                else if (SmokeFrame % 20 == 16)
                {
                    const TCHAR* Poses[] = {TEXT("Walk"), TEXT("Sit"), TEXT("Order")};
                    const TCHAR* Pose = FittingPreview ? Poses[Shot % 3] : TEXT("Lineup");
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("%s-%02d.png"), RigPreview ? TEXT("Resident") : Pose, RigPreview ? Shot : First), false, false);
                }
            }
            else if (PortraitPreview)
            {
                // Use the same apartment and lighting as the shoulder replay.
                // Change only the selected model and its two garment colours.
                Input.Dt = .05f;
                Game.avatar.shoulder = 1;
                Game.avatar.homeYaw = -33;
                Game.avatar.homeZoom = 1.15f;
                const int Shot = (SmokeFrame - 1) / 20;
                if (Shot >= 8)
                    Game.quit = true;
                else
                {
                    const int Design = ExpressionPreview ? Shot / 4 : Shot / 2;
                    const int Member = Design % 2;
                    Game.household.selected = Member;
                    Game.household.looks[Member] = {Design / 2, ExpressionPreview ? 0 : Shot % 2, 0};
                    if (SmokeFrame % 20 == 16)
                        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                            (ExpressionPreview ? FString::Printf(TEXT("Expression-%02d-%d.png"), Design, Shot % 4) :
                            FString::Printf(TEXT("Portrait-%02d-%s.png"), Design,
                                Shot % 2 ? TEXT("teal") : TEXT("original"))), false, false);
                }
            }
            else
                Replay.input(Game, Input);
        }
        else if (RoomPreview)
        {
            using namespace Dhaka::InteriorPreview;
            const int Frame = SmokeFrame++;
            const int Index = Frame / Frames;
            Input.Dt = .05f;
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Index >= UE_ARRAY_COUNT(views))
                Game.quit = true;
            else if (Frame % Frames == 0)
                enter(Game, views[Index]);
            else if (Frame % Frames == Frames - 3)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Interior-%s.png"), UTF8_TO_TCHAR(views[Index].name)), false, false);
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaG10")))
        {
            using namespace Dhaka;
            // One pass per service, in archive order. Hold time and the
            // animation beat fixed across all 150 streets on both profiles.
            const bool Tea = !FParse::Param(FCommandLine::Get(), TEXT("DhakaKitchens"));
            constexpr int Frames = 12;
            int Index = SmokeFrame / Frames;
            int Frame = SmokeFrame++ % Frames;
            Input.Dt = .05f;
            if (SmokeFrame == 1)
            {
                Game.menus.setup.finish(Game);
                Game.toggleHome();
                if (!Tea)
                    while (Game.sim.clock < 810)
                        Game.minute();
                Game.population.updatePeople();
                Game.sim.speed = 0;
                Game.notices.news.clear();
            }
            if (SmokeFrame == 8)
                FAssetCompilingManager::Get().FinishAllCompilation();
            int District = 0;
            for (int Skip = Index; District < int(Game.city.places.size()); ++District)
                if (Game.city.places[District].kind == "district" && Skip-- == 0)
                    break;
            if (District == int(Game.city.places.size()))
                Game.quit = true;
            else if (Frame == 0)
            {
                const auto& Door = Game.city.guideDoor({District, Tea});
                const auto* Stop = Game.shops.busyStop(Door.id, Game.sim);
                if (!Stop || !Stop->staffed || Stop->district != District || Stop->tea != Tea)
                    throw std::runtime_error("Missing G10 service at " + Game.city.places[District].name);
                frameCounter(Game, *Stop, FParse::Param(FCommandLine::Get(), TEXT("DhakaOpposite")));
            }
            else if (Frame == Frames - 3)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("%s-%03d.png"), Tea ? TEXT("Tea") : TEXT("Kitchen"), Index), false, false);
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaLocalGuide")))
        {
            using namespace Dhaka;
            const int Frame = ++SmokeFrame;
            Input.Dt = .05f;
            auto& UI = Game.menus;
            auto& Avatar = Game.avatar;
            if (Frame == 1)
            {
                UI.setup.finish(Game);
                Game.toggleHome();
                Avatar.dest = Game.city.home;
                UI.open(Panel::Search);
                UI.open(Panel::LocalGuide);
            }
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame == 26 || Frame == 66 || Frame == 106 || Frame == 146)
            {
                const char* District = Frame == 26 ? "Banasree" : Frame == 66 ? "Rampura" : "Old Dhaka";
                int Minute = Frame == 26 ? 480 : Frame == 66 ? 810 : Frame == 106 ? 1230 : 1410;
                while (Game.sim.clock < Minute)
                    Game.minute();
                Game.population.updatePeople();
                UI.open(Panel::None);
                auto& Places = Game.city.places;
                auto Found = std::find_if(Places.begin(), Places.end(), [&](const Place& P) { return P.name == District; });
                if (Found == Places.end() || Found->kind != "district")
                {
                    UE_LOG(LogTemp, Error, TEXT("Missing guide district %s"), UTF8_TO_TCHAR(District));
                    Game.quit = true;
                    return;
                }
                Avatar.dest = int(Found - Places.begin());
                LocalStop Stop{Avatar.dest, Frame == 26};
                const auto& Door = Game.city.guideDoor(Stop);
                Avatar.yaw = Game.city.sites[Door.id].yaw;
                Avatar.center = Door.point - forward(Avatar.yaw) * .41f + forward(Avatar.yaw).side() * .21f;
                Avatar.heading = Avatar.yaw;
                Game.notices.news.clear();
                UI.waypoint = Door.point;
                UI.waypointName = Door.title;
                // Stay in front of the tree on the opposite pavement in Old Dhaka.
                Avatar.zoom = Frame >= 106 ? .56f : .66f;
                Avatar.armLength = 100;
                Game.scene.seconds = 7.f - Door.id % 11;
                UE_LOG(LogTemp, Display, TEXT("Local guide %s at %d, busy %d"), UTF8_TO_TCHAR(District), Minute,
                       Game.shops.localPick(Stop, Game.sim).busy);
            }
            if (Frame == 21 || Frame == 46 || Frame == 86 || Frame == 126 || Frame == 166)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("LocalGuide-%03d.png"), Frame), false, false);
            if (Frame == 172)
                Game.quit = true;
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaInfrastructure")))
        {
            const int Frame = ++SmokeFrame;
            Input.Dt = .05f;
            auto& UI = Game.menus;
            auto& Sim = Game.sim;
            if (Frame == 1)
            {
                UI.setup.finish(Game);
                Sim.speed = 0;
                Sim.clock = 1440 + 660;
                for (auto& Person : Game.population.people)
                    Person.journey = {};
                Game.transport.cycles.clear();
                Game.transport.buses.clear();
                Game.population.planDay();
                for (int I = 0; I < 80; ++I)
                    Game.minute();
                Game.population.updatePeople();
                Game.avatar.home.pos = {2, 0, 9};
            }
            const auto& Route = Game.city.suppliers[Game.city.home];
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame == 26 || Frame == 106)
            {
                UI.open(Dhaka::Panel::Services);
                UE_LOG(LogTemp, Display, TEXT("Infrastructure %d, water %d, rice %d, switched %d"), Sim.clock % 1440,
                       Game.household.water, Game.shops.remainingStock(Route.kitchen, Route.meal),
                       Game.household.supply[Game.city.home].diverted);
            }
            if (Frame == 46)
            {
                Game.toggleHome();
                Game.avatar.center = Game.transport.nearestSidewalk(Game.city.streets.at(Route.street).deliveryLane());
            }
            if (Frame == 66)
            {
                Game.avatar.center = Route.kitchen.point;
                Game.avatar.room = {Route.kitchen.id, Route.kitchen.sign, {2, 1.6f}};
            }
            if (Frame == 76 || Frame == 140)
                Game.event({Input.Width, Input.Height, 1, 6});
            if (Frame == 90)
            {
                UI.open(Dhaka::Panel::None);
                while (Sim.clock % 1440 < 970)
                    Game.minute();
                Game.population.updatePeople();
            }
            if (Frame == 126)
                UI.open(Dhaka::Panel::None);
            if (Frame == 166)
                Game.quit = true;
            if (Frame == 21 || Frame == 42 || Frame == 62 || Frame == 85 || Frame == 120 || Frame == 160)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Infrastructure-%03d.png"), Frame), false, false);
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaCulture")))
        {
            const int Frame = ++SmokeFrame;
            Input.Dt = .05f;
            auto& UI = Game.menus;
            auto& Sim = Game.sim;
            if (Frame == 1)
            {
                UI.setup.finish(Game);
                Game.explore(Game.city.home);
            }
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame == 26)
                UI.open(Dhaka::Panel::Events);
            if (Frame == 46)
                UI.open(Dhaka::Panel::Lines);
            if (Frame == 66 || Frame == 106 || Frame == 146)
            {
                // Independent snapshots of the same game year.
                int Day = Frame == 66 ? 245 : Frame == 106 ? 276 : 304;
                Sim.clock = Day * 1440 + (Frame == 146 ? 1080 : 1020);
                for (auto& Person : Game.population.people)
                    Person.journey = {};
                Game.transport.cycles.clear();
                Game.transport.hired.clear();
                Game.transport.traffic.clear();
                Game.transport.buses.clear();
                Game.population.nearby.clear();
                Game.population.planDay();
                Game.population.updatePeople();
                auto Spot = Game.city.gathering(Sim.today().festival, Game.city.places[Game.city.home].spawn);
                Game.explore(Spot.place);
                UI.open(Dhaka::Panel::Events);
            }
            if (Frame == 86 || Frame == 126 || Frame == 166)
            {
                UI.attend(Game.city.gathering(Sim.today().festival, Game.avatar.center));
                UE_LOG(LogTemp, Display, TEXT("Culture visit %d, time %d, wallet %d"), Frame,
                       Sim.clock % 1440, Game.household.budget.funds);
            }
            if (Frame % 20 == 2 && Frame > 10)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Culture-%03d.png"), Frame), false, false);
            if (Frame == 187)
                Game.quit = true;
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaSports")))
        {
            const int Frame = ++SmokeFrame;
            Input.Dt = .1f;
            auto& UI = Game.menus;
            auto& Match = UI.match;
            if (Frame == 1)
            {
                UI.setup.finish(Game);
                Game.explore(Game.city.home);
                UI.open(Dhaka::Panel::Recreation);
                for (int Id = 0; Id < int(Game.population.people.size()); ++Id)
                {
                    const auto& Person = Game.population.people[Id];
                    if (Person.age < 18 || Person.district != Game.city.home || Person.first.route || Person.nights)
                        continue;
                    Game.player.greetResident(Id);
                    Game.player.met.at({Game.household.selected, Id}).exchanged = Game.sim.clock;
                    if (UI.clubWait(Id) >= 0)
                        break;
                }
            }
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame == 25 || Frame == 120 || Frame == 175)
            {
                UI.open(Dhaka::Panel::Recreation);
                Match.sport = Frame == 25 ? Dhaka::Match::Cricket :
                              Frame == 120 ? Dhaka::Match::Carrom : Dhaka::Match::Badminton;
                int Guest = -1;
                if (Frame == 25)
                    for (const auto& Entry : Game.player.met)
                        if (UI.clubWait(Entry.first.second) >= 0)
                            Guest = Entry.first.second;
                UI.joinMatch(Guest);
            }
            if (UI.panel == Dhaka::Panel::Match)
            {
                if (Match.phase == Dhaka::Match::Ready && (Match.sport != Dhaka::Match::Carrom || Frame == 142))
                    Game.event({Input.Width, Input.Height, 1, 13});
                if (Match.phase == Dhaka::Match::Incoming && Match.ball().Y >= 377)
                    Game.event({Input.Width, Input.Height, 1, Match.sport == Dhaka::Match::Cricket ?
                        Match.lane + 2 : Match.opponent >= 250 ? 2 : 4});
            }
            for (int Shot : {20, 36, 112, 137, 148, 185, 220, 350})
                if (Frame == Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("Sports-%03d.png"), Frame), false, false);
            if (Frame == 355)
            {
                UE_LOG(LogTemp, Display, TEXT("Sports playtest cricket wins %d, badminton %d - %d"),
                    Game.household.sports[0].won, Match.score, Match.rival);
                Game.quit = true;
            }
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaWork")))
        {
            const int Frame = ++SmokeFrame;
            Input.Dt = .05f;
            auto& UI = Game.menus;
            auto& House = Game.household;
            auto& Room = Game.avatar.room;
            auto Choose = [&](Dhaka::Verb Verb)
            {
                const auto& Choices = Game.actions.menu.actions;
                for (int I = 0; I < int(Choices.size()); ++I)
                    if (Choices[I].verb == Verb)
                    {
                        Game.actions.choose(I);
                        return;
                    }
                UE_LOG(LogTemp, Error, TEXT("Work playtest missing action at frame %d"), Frame);
                Game.quit = true;
            };
            auto Tap = [&](float Y)
            {
                Dhaka::Request Click{};
                Click.X = Input.Width - 222 * UI.ui;
                Click.Y = Input.Height * .5f + (Y - 329) * UI.ui;
                Click.Kind = 2;
                Game.event(Click);
                Click.Kind = 4;
                Game.event(Click);
            };
            if (Frame == 1)
            {
                UI.setup.finish(Game);
                UI.open(Dhaka::Panel::Lease);
            }
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame == 20)
            {
                Game.toggleHome();
                UI.open(Dhaka::Panel::SideJobs);
            }
            if (Frame == 35)
            {
                auto Shop = UI.directory.at(0);
                UI.open(Dhaka::Panel::None);
                Game.avatar.center = Shop.point;
                Room = {Shop.id, Shop.sign, {0, -.5f}};
            }
            if (Frame == 38 || Frame == 82 || Frame == 88 || Frame == 109)
                Game.event({Input.Width, Input.Height, 1, 6});
            if (Frame == 50)
                Choose(Dhaka::Verb::LeaseStall);
            if (Frame == 54 || Frame == 57 || Frame == 60)
                Tap(Frame == 54 ? 310 : Frame == 57 ? 266 : 402);
            if (Frame == 80)
                UI.open(Dhaka::Panel::None);
            if (Frame == 84)
                Choose(Dhaka::Verb::ServeTea);
            if (Frame == 90)
                Choose(Dhaka::Verb::DeliveryList);
            if (Frame == 103)
            {
                Choose(Dhaka::Verb::Collect);
                Game.actions.exitBuilding();
                for (int Minute = 0; Minute < 60; ++Minute)
                    Game.minute();
                Game.avatar.center = UI.waypoint;
                Room = {House.parcel.site, House.parcel.sign, {0, -.5f}};
            }
            if (Frame == 118)
                Choose(Dhaka::Verb::Deliver);
            if (Frame == 125)
                UI.open(Dhaka::Panel::Budget);
            for (int Shot : {18, 32, 48, 77, 101, 116, 138})
                if (Frame == Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("Work-%03d.png"), Frame), false, false);
            if (Frame == 142)
            {
                UE_LOG(LogTemp, Display, TEXT("Work playtest deliveries %d, cups %d, staff wages %d, cash %d"),
                       House.deliveries, House.stall.sold, House.stall.wages, House.budget.funds);
                Game.quit = true;
            }
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaSocial")))
        {
            const int Frame = ++SmokeFrame;
            Input.Dt = .05f;
            auto& Room = Game.avatar.room;
            auto& Plan = Game.player.dinner;
            auto Choose = [&](Dhaka::Verb Verb)
            {
                const auto& Choices = Game.actions.menu.actions;
                for (int I = 0; I < int(Choices.size()); ++I)
                    if (Choices[I].verb == Verb &&
                        (Verb != Dhaka::Verb::Eat || Game.city.catalog[Choices[I].index].category == "meal"))
                    {
                        Game.actions.choose(I);
                        return;
                    }
                UE_LOG(LogTemp, Error, TEXT("Social playtest missing action at frame %d"), Frame);
            };
            if (Frame == 1)
            {
                Game.menus.setup.finish(Game);
                Game.toggleHome();
                Game.menus.open(Dhaka::Panel::Dinner);
                auto Venue = Game.menus.directory.front();
                Game.menus.open(Dhaka::Panel::None);
                Room = {Venue.id, Venue.sign, {-2.f, 1.6f}};
            }
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame == 12 || Frame == 59 || Frame == 78)
                Game.event({Input.Width, Input.Height, 1, 6});
            if (Frame == 14)
                Choose(Dhaka::Verb::Talk);
            if (Frame == 26)
                Choose(Dhaka::Verb::Well);
            if (Frame == 21)
                Choose(Dhaka::Verb::Greet);
            if (Frame == 33)
                Choose(Dhaka::Verb::Exchange);
            if (Frame == 36)
            {
                Game.menus.focus = Room.patron;
                Game.menus.open(Dhaka::Panel::Dinner);
            }
            if (Frame == 52)
            {
                // Stage owns the rendered labels now. Click the first restaurant row.
                Dhaka::Request Click{};
                Click.X = Input.Width - 222 * Game.menus.ui;
                Click.Y = Input.Height * .5f - 154 * Game.menus.ui;
                Click.Kind = 2;
                Game.event(Click);
                Click.Kind = 4;
                Game.event(Click);
                if (Plan.guest < 0)
                {
                    UE_LOG(LogTemp, Error, TEXT("Social invitation failed"));
                    Game.quit = true;
                }
            }
            if (Frame == 62)
                Choose(Dhaka::Verb::WaitDinner);
            if (Frame == 83)
                Choose(Dhaka::Verb::Eat);
            if (Frame == 100)
                Choose(Dhaka::Verb::Treat);
            for (int Shot : {31, 49, 75, 96, 116})
                if (Frame == Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("Social-%03d.png"), Frame), false, false);
            if (Frame == 120)
            {
                UE_LOG(LogTemp, Display, TEXT("Social playtest bill Tk %d"), Game.player.receipt.bill);
                Game.quit = true;
            }
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaFood")))
        {
            const int Frame = ++SmokeFrame;
            Input.Dt = .05f;
            auto& Actions = Game.actions;
            auto Choose = [&](Dhaka::Verb Verb, const char* Product = nullptr)
            {
                const auto& Choices = Actions.menu.actions;
                for (int I = 0; I < int(Choices.size()); ++I)
                    if (Choices[I].verb == Verb && (!Product || Game.city.catalog.at(Choices[I].index).id == Product))
                    {
                        Actions.choose(I);
                        return;
                    }
                UE_LOG(LogTemp, Error, TEXT("Food playtest missing action at frame %d"), Frame);
            };
            if (Frame == 1)
            {
                Game.menus.setup.finish(Game);
                Game.toggleHome();
            }
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame == 1 || Frame == 61)
            {
                const char* Kind = Frame == 1 ? "hotel" : "market";
                for (int I = 0; I < int(Game.city.sites.size()); ++I)
                {
                    int Model = Game.city.sites[I].model;
                    if (Model < 1 || Model > 16)
                        continue;
                    const auto& Signs = Game.city.stores[Model];
                    auto Sign = std::find_if(Signs.begin(), Signs.end(), [&](const Dhaka::Store& S) { return S.kind == Kind; });
                    if (Sign != Signs.end())
                    {
                        Game.avatar.room = {I, int(Sign - Signs.begin()), {-2.f, 1.6f}};
                        break;
                    }
                }
            }
            if (Frame == 14 || Frame == 66 || Frame == 90 || Frame == 105)
                Game.event({Input.Width, Input.Height, 1, 6});
            if (Frame == 30)
                Choose(Dhaka::Verb::Eat, "kacchi");
            if (Frame == 45)
                Choose(Dhaka::Verb::Serve);
            if (Frame == 81 || Frame == 89)
                Choose(Dhaka::Verb::Pack, Frame == 81 ? "rice" : "broiler");
            if (Frame == 91)
                Game.event({Input.Width, Input.Height, 1, 15});
            if (Frame == 101)
            {
                Game.toggleHome();
                Game.avatar.home.pos = {-3, 0, 2.45f};
            }
            if (Frame == 115)
                Choose(Dhaka::Verb::StoreFood);
            if (Frame == 131)
                Choose(Dhaka::Verb::Prepare);
            for (int Shot : {28, 43, 59, 79, 99, 113, 129, 150})
                if (Frame == Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("Food-%03d.png"), Frame), false, false);
            if (Frame == 155)
                Game.quit = true;
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaTransport")))
        {
            const int Frame = ++SmokeFrame;
            auto& Avatar = Game.avatar;
            auto& Car = Game.player.sedan;
            auto Key = [&](int Code) { Game.event({Input.Width, Input.Height, 1, Code}); };
            Input.Dt = .05f;
            Input.Vertical = Frame >= 26 && Frame < 55 ? 1 : 0;
            Input.Horizontal = Frame >= 35 && Frame < 39 ? 1 : 0;
            if (Frame == 1)
            {
                Game.menus.setup.finish(Game);
                Game.toggleHome();
                Avatar.yaw = (Car.pos - Avatar.center).yaw();
            }
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame == 25 || Frame == 105)
                Key(8);
            if (Frame == 120)
                Key(5);
            if (Frame == 130)
                Game.actions.choose(0);
            if (Frame == 145)
                Game.actions.choose(1);
            if (Frame == 180)
                Key(7);
            if (Frame == 195)
            {
                // Start the boarding scenario at the next stopped bus.
                auto& Bus = Game.transport.buses.front();
                // Advance the signal clock as well as the traffic simulation.
                for (int I = 0; I < 90 && Bus.driver.dwell < 10; ++I)
                    Game.minute();
                if (Bus.driver.dwell < 10)
                    UE_LOG(LogTemp, Error, TEXT("Transport replay missed the boarding window"));
                Dhaka::V2 Dir;
                const auto Stop = Game.city.busPosition(Bus, Dir);
                Avatar.center = Stop + Dir.side() * .46f;
                Avatar.yaw = (Stop - Avatar.center).yaw();
                Game.sim.speed = 0;
            }
            if (Frame == 208)
                Key(6);
            if (Frame == 220)
            {
                if (Game.actions.menu.actions.empty() || Game.actions.menu.actions.front().verb != Dhaka::Verb::Board)
                {
                    UE_LOG(LogTemp, Error, TEXT("Transport replay did not find the public bus"));
                }
                else
                    Game.actions.choose(0);
                Game.sim.speed = 2;
            }
            if (Frame == 270)
                Key(7);
            if (Frame == 305)
                Game.quit = true;
            for (int Shot : {23, 53, 116, 141, 163, 175, 206, 218, 237, 267, 286, 302})
                if (Frame == Shot)
                {
                    UE_LOG(LogTemp, Display, TEXT("Transport %d drive=%d speed=%.2f hire=%.1f bus=%d cash=%d"),
                           Frame, Avatar.driving, Car.driver.velocity, Avatar.travelled, Avatar.riding,
                           Game.household.budget.funds);
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("Transport-%03d.png"), Frame), false, false);
                }
        }
        else if (CreatorPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaHomeWalk")))
        {
            const int Frame = ++SmokeFrame;
            Input.Dt = .05f;
            if (Frame == 1)
                Game.menus.setup.finish(Game);
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            // Replay the native round trip through the normal tick and E handler.
            Input.Vertical = Input.Horizontal = 0;
            auto Walk = [&](int Start, int Count, int X, int Z)
            {
                if (Frame >= Start && Frame < Start + Count)
                {
                    if (Frame == Start)
                        Game.avatar.velocity = {};
                    Input.Horizontal = X;
                    Input.Vertical = Z;
                }
                if (Frame == Start + Count)
                    Game.avatar.velocity = {};
            };
            Game.avatar.homeYaw = Frame < 300 || (Frame >= 663 && Frame < 852) ? 0 : 180;
            Walk(15, 19, 1, 0);
            Walk(34, 54, 0, 1);
            Walk(88, 7, -1, 0);
            Walk(95, 20, 0, 1);
            Walk(120, 152, 0, 1);
            Walk(276, 6, 0, 1);
            Walk(301, 11, 0, 1);
            Walk(312, 28, -1, 0);
            Walk(340, 54, 0, 1);
            Walk(440, 13, 0, 1);
            Walk(500, 38, 0, 1);
            Walk(538, 26, 1, 0);
            Walk(564, 27, 0, 1);
            Walk(595, 26, 0, 1);
            Walk(621, 39, 1, 0);
            Walk(663, 39, 1, 0);
            Walk(702, 47, 0, 1);
            Walk(749, 26, 1, 0);
            Walk(775, 39, 0, 1);
            Walk(862, 56, 0, -1);
            Walk(918, 26, 1, 0);
            Walk(944, 138, 0, 1);
            Walk(1082, 39, 1, 0);
            for (int Tap : {118, 275, 300, 396, 456, 594, 817, 1124})
                if (Frame == Tap)
                {
                    UE_LOG(LogTemp, Display, TEXT("Home walk %d: %s"), Frame, UTF8_TO_TCHAR(Game.actions.prompt.title.c_str()));
                    Game.event({1180, 700, 1, 6});
                }
            for (int Shot : {13, 114, 122, 133, 155, 204, 270, 293, 309, 392, 477, 520, 590, 660, 810, 840, 910, 983, 1050, 1138})
                if (Frame == Shot)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("HomeWalk-%03d.png"), Frame), false, false);
            if (Frame == 1145)
                Game.quit = true;
        }
        else if (CreatorPreview)
        {
            ++SmokeFrame;
            Input.Dt = 1.f / 30;
            if (SmokeFrame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (SmokeFrame == 41)
                Game.menus.setup.step = Dhaka::CharacterSetup::Appearance;
            if (SmokeFrame == 71)
                Game.menus.setup.step = Dhaka::CharacterSetup::Address;
            if (SmokeFrame == 101)
                Game.menus.setup.finish(Game);
            if (SmokeFrame == 131)
                Game.toggleHome();
            const bool Interface = FParse::Param(FCommandLine::Get(), TEXT("DhakaG9"));
            if (Interface && SmokeFrame == 161)
                Game.menus.open(Dhaka::Panel::Settings);
            if (Interface && SmokeFrame == 191)
            {
                Game.menus.open(Dhaka::Panel::None);
                Game.menus.waypoint = Game.avatar.center;
                Game.menus.waypointName = Game.city.places[Game.city.home].name;
                Game.cityView();
            }
            if (SmokeFrame % 30 == 9 && SmokeFrame > 10)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Creator-%03d.png"), SmokeFrame), false, false);
            if (SmokeFrame == (Interface ? 225 : 165))
                Game.quit = true;
        }
        else if (LightingPreview)
        {
            ++SmokeFrame;
            Input.Dt = 1.f / 30;
            Game.sim.speed = 0;
            // On a cold editor cache, wait for the first street's shaders
            // before collecting day/night references.
            if (SmokeFrame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (SmokeFrame == 61 || SmokeFrame == 121 || SmokeFrame == 151)
            {
                if (SmokeFrame == 151)
                {
                    Game.avatar.zoom = .56f;
                    Game.avatar.yaw -= 28;
                }
                Game.sim.clock = SmokeFrame == 121 ? 480 : 1260;
                Game.population.updatePeople();
            }
            if (SmokeFrame == 91)
            {
                Game.avatar.zoom = 1.35f;
                Game.avatar.yaw += 28;
            }
            if (SmokeFrame == 211)
            {
                Game.avatar.zoom = .74f;
                Game.avatar.yaw += 36;
            }
            // Hold the same wet intersection through daylight, sunset and rain.
            if (SmokeFrame == 241 || SmokeFrame == 271 || SmokeFrame == 301)
            {
                Game.sim.clock = SmokeFrame == 241 ? 540 : SmokeFrame == 271 ? Game.sim.weather.sunset - 20 : 1260;
                Game.population.updatePeople();
            }
            if (SmokeFrame >= 59 && SmokeFrame % 30 == 29)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Lighting-%03d.png"), SmokeFrame), false, false);
            if (SmokeFrame == 335)
                Game.quit = true;
        }
        else if (StreetPreview)
        {
            using namespace Dhaka;
            const int32 Frame = SmokeFrame++;
            int32 Index = Frame / 40;
            if (Frame == 10)
                FAssetCompilingManager::Get().FinishAllCompilation();
            if (Frame >= TreeStart + 320)
                Game.quit = true;
            else if (Frame >= TreeStart)
            {
                // Hold time of day and camera still while sampling the same
                // wind field one second apart, first in sun, then in rain.
                if (Frame == TreeStart)
                    Game.explore(Game.city.home);
                Game.sim.clock = Frame < TreeStart + 160 ? 480 : 67149;
                Game.scene.seconds = (Frame - TreeStart) % 40 / 30.f;
                if (Frame % 40 == 7 || Frame % 40 == 37)
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("Planting-%03d.png"), Frame - TreeStart), false, false);
            }
            else if (Frame % 40 == 0)
            {
                Game.sim.speed = 0;
                PreviewSite = -1;
                float Best = 1.e6f;
                for (int I = 0; I < int(Game.city.sites.size()); ++I)
                {
                    const auto& S = Game.city.sites[I];
                    if (S.model != StreetViews[Index])
                        continue;
                    float Distance = (S.point - Game.city.places[Game.city.home].spawn).length();
                    if (Distance < Best)
                    {
                        Best = Distance;
                        PreviewSite = I;
                    }
                }
                if (PreviewSite >= 0)
                {
                    const auto& S = Game.city.sites[PreviewSite];
                    Game.avatar.center = S.point - forward(S.yaw) * .28f;
                    Game.avatar.yaw = S.yaw;
                }
            }
            else if (Frame % 40 == 37 && PreviewSite >= 0)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Street-%d.png"), StreetViews[Index]), false, false);
        }
        else if (FacadePreview)
        {
            Game.sim.speed = 0;
            ++SmokeFrame;
            if (SmokeFrame > 16 * 16)
                Game.quit = true;
            else if (SmokeFrame % 16 == 0)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Facade-%02d.png"), SmokeFrame / 16), false, false);
        }
        else if (DistrictPreview)
        {
            constexpr const char* Stops[] = {"Old Dhaka", "Gulshan", "Mirpur", "Dhanmondi", "Sadarghat",
                                             "Banasree", "Hatirjheel"};
            const int32 Frame = SmokeFrame++;
            const int32 Stop = Frame / DistrictFrames;
            const int32 Step = Frame % DistrictFrames;
            Input.Dt = 1.f / 30;
            if (Stop >= UE_ARRAY_COUNT(Stops))
                Game.quit = true;
            else if (Step == 0)
            {
                const auto& Places = Game.city.places;
                auto Found = std::find_if(Places.begin(), Places.end(),
                    [&](const Dhaka::Place& Place) { return Place.name == Stops[Stop]; });
                if (Found == Places.end())
                    throw std::runtime_error("Missing district preview location");
                Game.explore(int(Found - Places.begin()));
                Game.sim.speed = 0;
            }
            else if (Step == 50)
            {
                const auto& Name = Game.city.places[Game.avatar.dest].name;
                Game.avatar.zoom = Name == "Hatirjheel" || Name == "Mirpur" ? .62f : 1.12f;
                Game.avatar.yaw += Name == "Hatirjheel" ? -24 : 32;
            }
            else if (Step == 80)
            {
                // Use the street renderer's elevated view for the roofline.
                // Aim down the water between the two banks at Hatirjheel.
                Game.avatar.zoom = 3.6f;
                if (Game.city.places[Game.avatar.dest].name == "Gulshan")
                {
                    Game.avatar.yaw -= 32;
                    Game.avatar.zoom = 4.4f;
                }
                else if (Game.city.places[Game.avatar.dest].name == "Hatirjheel")
                {
                    Game.avatar.center = Game.avatar.center + Dhaka::V2{11, 3};
                    Game.avatar.yaw = 16;
                    Game.avatar.zoom = 5.4f;
                }
            }
            else if (Step == 36 || Step == 46 || Step == 76 || Step == 106)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("District-%d-%d.png"), Stop, Step), false, false);
        }
        else if (PhonePreview)
        {
            using Dhaka::Panel;
            constexpr Panel Screens[] = {Panel::None, Panel::Phone, Panel::Search, Panel::Messages, Panel::Budget,
                Panel::Lines, Panel::Careers, Panel::Marketplace, Panel::Plans, Panel::Contacts, Panel::Photo,
                Panel::Residents};
            const int32 Frame = ++SmokeFrame - 60;
            if (Frame == 0)
                Game.menus.noticeTime = 0;
            if (Frame >= 0 && Frame % 6 == 0 && Frame / 6 < UE_ARRAY_COUNT(Screens))
            {
                Game.menus.open(Screens[Frame / 6]);
                FScreenshotRequest::RequestScreenshot(
                    FPaths::ProjectSavedDir() / FString::Printf(TEXT("Phone-%02d.png"), Frame / 6), false, false);
            }
            if (Frame == 64)
                Game.menus.photoRequested = true;
            if (Frame == 78)
                Game.quit = true;
        }
        else if (WeatherPreview)
        {
            ++SmokeFrame;
            Input.Dt = 1.f / 30;
            // Usual simulation and materials, with a known monsoon front and winter dawn.
            if (SmokeFrame == 1 || SmokeFrame == 106 || SmokeFrame == 151 || SmokeFrame == 161)
            {
                Game.avatar.inside = false;
                Game.explore(Game.city.home);
                Game.sim.speed = SmokeFrame == 151 ? 0 : 1;
                Game.sim.clock = SmokeFrame == 1 ? 480 : SmokeFrame == 161 ? 230 * 1440 + 413
                             : SmokeFrame == 151 ? 56657 : 56654;
                Game.sim.fraction = SmokeFrame == 151 ? .26f : 0.f;
                if (SmokeFrame == 151)
                {
                    Game.avatar.center = {-184.47f, 482.4f};
                    Game.avatar.yaw = 78;
                    Game.avatar.zoom = .76f;
                }
                Game.notices.news.clear();
                Game.population.planDay();
                Game.population.updatePeople();
                Game.transport.traffic.clear();
                Game.population.nearby.clear();
                Game.transport.refreshIn = 0;
            }
            const TCHAR* Name = SmokeFrame == 105 ? TEXT("Fair") : SmokeFrame == 150 ? TEXT("Monsoon")
                              : SmokeFrame == 157 ? TEXT("Lightning") : SmokeFrame == 205 ? TEXT("Fog") : nullptr;
            if (Name)
            {
                const auto& Weather = Game.sim.weather;
                FScreenshotRequest::RequestScreenshot(
                    FPaths::ProjectSavedDir() / FString::Printf(TEXT("Weather-%s.png"), Name), false, false);
                UE_LOG(LogTemp, Display, TEXT("Dhaka %s rain %.2f puddles %.2f fog %.2f flash %.2f"),
                       Name, Weather.rain, Weather.puddles, Weather.fog, Weather.flash);
            }
            if (SmokeFrame == 210)
                Game.quit = true;
        }
        else if (CharacterPreview)
        {
            using namespace Dhaka;
            Input.Dt = 1.f / 30;
            ++SmokeFrame;
            if (SmokeFrame == 1)
            {
                Game.household.bag.push_back(0);
                Game.household.looks[0] = {0, 2, 2};
            }
            if (SmokeFrame == 60)
                Game.menus.open(Panel::Phone);
            if (SmokeFrame == 80)
                Game.menus.open(Panel::Wardrobe);
            if (SmokeFrame == 100)
            {
                Game.menus.open(Panel::None);
                Game.avatar.shoulder = 1;
            }
            if (SmokeFrame == 120)
            {
                Game.avatar.shoulder = 0;
                Game.household.bag.clear();
                Game.sim.speed = 0;
                // Compare all six vehicles on the same stretch of road.
                float Best = 1e9f;
                for (auto& Segment : Game.city.streets)
                {
                    V2 Mid = (Segment.start + Segment.end) * .5f;
                    float Distance = (Mid - Game.city.places[Game.city.home].spawn).length();
                    if (Distance < Best && Segment.width >= .73f && Segment.length > 5)
                    {
                        Best = Distance;
                        Game.avatar.center = Mid + Segment.along.side() * .48f;
                        Game.avatar.yaw = Segment.along.yaw() + 135;
                    }
                }
            }
            if (FleetPreview && SmokeFrame == FleetEnd - 20)
            {
                Game.sim.clock = 540;
                Game.sim.fraction = 0;
                Game.avatar.center = ferryPosition(10, 540);
                Game.avatar.yaw = -4;
            }
            if (TrafficPreview && SmokeFrame == (FleetPreview ? FleetEnd - 140 : 160))
                Game.avatar.yaw -= 95; // cull the street from the rear camera too
            if (TrafficPreview && SmokeFrame == (FleetPreview ? FleetEnd : 240))
                Game.quit = true;
            if (!TrafficPreview && SmokeFrame == 240)
            {
                V2 Direction = forward(Game.avatar.yaw - 135);
                Game.avatar.startTransfer(Transfer::ExitRickshaw,
                                          Game.avatar.center - Direction.side() * .41f + Direction * .07f, Direction);
            }
            if (!TrafficPreview && SmokeFrame == 285)
            {
                Game.transport.buses.push_back({Game.population.corridorRoute(0)});
                V2 Direction;
                V2 Stop = Game.city.busPosition(Game.transport.buses[0], Direction);
                Game.avatar.center = Stop + Direction.side() * .52f;
                Game.avatar.startTransfer(Transfer::EnterBus, Stop, Direction);
            }
            if (!TrafficPreview && SmokeFrame == 330)
            {
                Game.avatar.inside = true;
                Game.household.family[0].queue = {{Trip, 30, 0, Game.city.home, 6, false, true, true}};
                Game.menus.open(Panel::Encounter);
            }
            if (!TrafficPreview && SmokeFrame == 362)
            {
                Game.household.family[0].queue.clear();
                Game.menus.open(Panel::None);
                Game.avatar.inside = false;
                Game.avatar.bus = -1;
                Game.sim.speed = 1;
                auto Shop = std::find_if(Game.city.sites.begin(), Game.city.sites.end(),
                                         [](const Site& S) { return S.model == 1; });
                Game.avatar.room = {int(Shop - Game.city.sites.begin()), 0};
                Game.avatar.room.pos = {-2.f, 2.35f};
            }
            if (!TrafficPreview && SmokeFrame == 405)
                Game.scene.animations[{Role::Clerk, 0}].sortingTime = 0;
            if (!TrafficPreview && SmokeFrame == 445)
            {
                Game.avatar.room.pos = {-.25f, -.84f};
                Game.avatar.counterReach = true;
                Game.avatar.gesture = Clip::Order;
                Game.avatar.gestureYaw = 0;
                Game.avatar.interactionPoint = {-.25f, -1.35f};
                Game.avatar.gestureUntil = Game.scene.seconds + 1.45f;
            }
            if (!TrafficPreview && SmokeFrame == 465)
            {
                Game.avatar.room.table = -1;
                Game.avatar.room.pos = {-2.f, 1.2f};
            }
            if (!TrafficPreview && SmokeFrame >= 485 && SmokeFrame <= 565 && (SmokeFrame - 485) % 20 == 0)
            {
                constexpr const char* Shops[] = {"market", "home", "transit", "salon", "PHULBAGAN"};
                const char* Kind = Shops[(SmokeFrame - 485) / 20];
                for (int Model = 1; Model <= 16; ++Model)
                {
                    const auto& Signs = Game.city.stores[Model];
                    auto Sign = std::find_if(Signs.begin(), Signs.end(), [&](const Store& Shop)
                                             { return Shop.kind == Kind || Shop.name == Kind; });
                    if (Sign == Signs.end())
                        continue;
                    auto SiteIt = std::find_if(Game.city.sites.begin(), Game.city.sites.end(),
                                               [&](const Site& S) { return S.model == Model; });
                    if (SiteIt != Game.city.sites.end())
                    {
                        Game.avatar.room = {int(SiteIt - Game.city.sites.begin()), int(Sign - Signs.begin())};
                        break;
                    }
                }
            }
            if (!TrafficPreview && SmokeFrame == 582)
                Game.quit = true;
            if (SmokeFrame >= (TrafficPreview ? 139 : 59) && SmokeFrame % 20 == 19)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("%s-%03d.png"), TrafficPreview ? TEXT("Traffic") : TEXT("Character"), SmokeFrame), false, false);
        }
        else if (MotionPreview)
        {
            // Fixed steps keep foot contacts and transition frames comparable across builds.
            int32 Frame = ++SmokeFrame - 60;
            Input.Dt = 1.f / 30;
            Input.Jog = Frame >= 28 && Frame < 46;
            Input.Sprint = Frame >= 46 && Frame < 73;
            Input.Turn = Frame >= 87 && Frame < 105 ? 1 : 0;
            Input.Vertical = Frame >= 12 && Frame < 54 ? 1 : 0;
            Input.Horizontal = Frame >= 54 && Frame < 84 ? 1 : 0;
            if (Frame == 105)
            {
                Game.toggleHome();
                Game.avatar.homeZoom = 1.82f;
                Game.household.autonomy = false;
            }
            if (Frame == 124)
                Game.household.add(0, Game.household.make(Dhaka::Read));
            if (Frame >= 0 && Frame < 240)
            {
                FString Path = FPaths::ConvertRelativePathToFull(
                    FPaths::ProjectSavedDir() / FString::Printf(TEXT("Motion/Frame-%03d.png"), Frame));
                FScreenshotRequest::RequestScreenshot(Path, false, false);
            }
            if (Frame == 243)
                Game.quit = true;
        }
        else
        {
            ++SmokeFrame;
            if (SmokeFrame == 121)
                Game.toggleHome();
            if (SmokeFrame == 181)
                Game.avatar.homeZoom = 5.8f;
            if (SmokeFrame == 241)
            {
                Game.toggleHome();
                Game.avatar.zoom = 1480;
                Game.avatar.center = {102.4f, 166.4f};
            }
            if (SmokeFrame == 301)
            {
                Game.avatar.tracked = 0;
                Game.avatar.zoom = .7f;
                Game.avatar.yaw = 0;
            }
            if (SmokeFrame == 361)
            {
                Game.explore(Game.city.home);
                Game.sim.clock = 1260;
                Game.population.updatePeople();
            }
            if (SmokeFrame == 421 || SmokeFrame == 481)
            {
                Game.sim.clock = 540;
                Game.population.updatePeople();
                for (int I = 0; I < int(Game.city.places.size()); ++I)
                    if (Game.city.places[I].name == (SmokeFrame == 421 ? "Banani" : "Ramna"))
                        Game.explore(I);
                if (SmokeFrame == 481)
                    Game.avatar.zoom = 10;
            }
            if (SmokeFrame == 541)
            {
                // Close shore, opposite bank, and a fixed view of moving ripples.
                Game.avatar.center = {-184.47f, 482.4f};
                Game.avatar.yaw = 78;
                Game.avatar.zoom = .76f;
                Game.sim.clock = 990;
                Game.population.updatePeople();
            }
            if (SmokeFrame == 661)
            {
                // Pick a busy signalised crossroad from the loaded graph.
                size_t Best = 0;
                for (int I = 0; I < int(Game.city.signalAxis.size()); ++I)
                {
                    const auto Axis = Game.city.signalAxis[I];
                    if (!Axis.dot(Axis) || Game.city.arms[I].size() != 4)
                        continue;
                    const auto Point = Game.city.nodes[I] * Dhaka::Units;
                    const auto& Block = Game.city.blocks.at({int(std::floor(Point.X / 16)), int(std::floor(Point.Y / 16))});
                    if (Block.corridors.size() <= Best)
                        continue;
                    Best = Block.corridors.size();
                    Game.avatar.center = Point - Axis * 1.9f - Axis.side() * 1.24f;
                    Game.avatar.yaw = Axis.yaw() + 16;
                }
                Game.sim.clock = 540;
                Game.sim.fraction = 0;
                Game.avatar.zoom = 1.75f;
                Game.sim.speed = 1;
                Game.population.updatePeople();
            }
            if (SmokeFrame == 781)
            {
                Game.explore(Game.city.home);
                Game.sim.speed = 0;
                float Best = 1e9f;
                const auto Start = Game.avatar.center;
                for (auto& Site : Game.city.sites)
                {
                    if (Site.model != 5 || (Site.point - Start).length() >= Best)
                        continue;
                    Best = (Site.point - Start).length();
                    Game.avatar.center = Site.point - Dhaka::forward(Site.yaw) * (.5f * Site.d + .55f);
                    Game.avatar.yaw = Site.yaw;
                }
            }
            if (SmokeFrame == 841)
            {
                Game.sim.speed = 1;
                Game.actions.interact();
            }
            Input.Jog = SmokeFrame >= 901 && SmokeFrame <= 932;
            if (SmokeFrame >= 901 && SmokeFrame <= 932)
                Input.Vertical = 1;
            else if (SmokeFrame >= 933)
                Input.Vertical = 0;
            if (SmokeFrame == 961)
                Game.actions.interact();
            if (SmokeFrame == 1021)
            {
                if (Game.menus.panel == Dhaka::Panel::Interact && Game.actions.menu.actions.size() > 1 &&
                    Game.actions.menu.actions[1].verb == Dhaka::Verb::Pack)
                    Game.actions.choose(1);
                else
                    UE_LOG(LogTemp, Warning, TEXT("Dhaka smoke did not find tea counter"));
                Game.actions.openBag();
            }
            if (SmokeFrame == 1081)
            {
                Game.menus.open(Dhaka::Panel::None);
                Game.actions.exitBuilding();
            }
            if (SmokeFrame >= 661)
                Input.Dt = 1.f / 30;
            // Exclude scene changes, screenshot readback and initial shader warmup.
            if (SmokeFrame % 60 == 30)
                SampleStart = FPlatformTime::Seconds();
            if (SmokeFrame >= 120 && SmokeFrame % 60 == 0)
            {
                const double FrameMs = 1000 * (FPlatformTime::Seconds() - SampleStart) / 30;
                FString Path = FPaths::ConvertRelativePathToFull(
                    FPaths::ProjectSavedDir() / FString::Printf(TEXT("Dhaka-%d.png"), SmokeFrame));
                FScreenshotRequest::RequestScreenshot(Path, false, false);
                UE_LOG(LogTemp, Display, TEXT("Dhaka smoke frame %d, last 30 frames %.2f ms/frame"),
                       SmokeFrame, FrameMs);
            }
            if (SmokeFrame == 1141 || SmokeFrame == 1201 || SmokeFrame == 1261)
            {
                const int Model = SmokeFrame == 1141 ? 7 : SmokeFrame == 1201 ? 4 : 8;
                for (int I = 0; I < int(Game.city.sites.size()); ++I)
                    if (Game.city.sites[I].model == Model)
                    {
                        Game.actions.prompt = {Dhaka::Target::Store, I, 0, {}, 0, Game.city.shopAt(I, 0).name};
                        Game.actions.enterBuilding();
                        break;
                    }
            }
            if (SmokeFrame == 1321)
                Game.menus.open(Dhaka::Panel::Budget);
            if (SmokeFrame == 1385)
                Game.quit = true;
        }
        if (!PhotoPath.IsEmpty() && !FScreenshotRequest::IsScreenshotRequested())
        {
            const bool Saved = FPaths::FileExists(PhotoPath);
            Game.notices.news = Saved ? "Photo saved to Screenshots" : "Could not save photo";
            Game.menus.noticeTime = 3.5f;
            UE_LOG(LogTemp, Display, TEXT("Dhaka photo %s %s"), Saved ? TEXT("saved") : TEXT("failed"), *PhotoPath);
            PhotoPath.Reset();
        }
        Game.tick(Input);
        if (CreatorPreview && FScreenshotRequest::IsScreenshotRequested() &&
            FParse::Param(FCommandLine::Get(), TEXT("DhakaG10")))
        {
            using namespace Dhaka;
            const auto& Place = Game.city.places[Game.avatar.dest];
            const auto& C = Game.scene.camera;
            const auto& Door = Game.city.guideDoor({Game.avatar.dest, Game.sim.clock == 480});
            int Actors = 0;
            for (const auto& D : Game.scene.draws)
                if (D.character && D.actorKey.first == Role::Shop && D.actorKey.second / 2 == Door.id)
                    ++Actors;
            UE_LOG(LogTemp, Display, TEXT("G10 %s minute %d actors %d rain %.3f traffic %d eye %.4f %.4f %.4f forward %.4f %.4f %.4f"),
                   UTF8_TO_TCHAR(Place.name.c_str()), Game.sim.clock, Actors, Game.sim.weather.rain, int(Game.transport.traffic.size()),
                   C.Position.X, C.Position.Y, C.Position.Z, C.Forward.X, C.Forward.Y, C.Forward.Z);
        }
        if (RoomPreview && !Game.quit)
        {
            using namespace Dhaka::InteriorPreview;
            const auto& Shot = views[(SmokeFrame - 1) / Frames];
            compose(Game, Shot);
            if (FScreenshotRequest::IsScreenshotRequested())
            {
                const auto& V = Game.scene.camera;
                UE_LOG(LogTemp, Display, TEXT("Interior %s minute %d prompt %d seat %d eye %.4f %.4f %.4f"),
                       UTF8_TO_TCHAR(Shot.name), int(V.Minute), int(Game.actions.prompt.kind), Game.avatar.room.table,
                       V.Position.X, V.Position.Y, V.Position.Z);
            }
        }
        if (StreetPreview && SmokeFrame > TreeStart && !Game.quit)
        {
            // A small nursery on the terrain plane. Only these inspection
            // views replace the street draw list. Site selection stays intact.
            using namespace Dhaka;
            auto& Scene = Game.scene;
            std::erase_if(Scene.draws, [](const Draw& D) { return D.Id != 26; });
            // Consume recycles the last street's skeletal components when
            // their animation keys leave the scene.
            Scene.animations.clear();
            Scene.lights.clear();
            int Group = (SmokeFrame - 1 - TreeStart) / 40 % 4;
            bool Palms = Group == 1;
            constexpr int Groups[][4] = {
                {17, TreeMeshes[MangoTree], TreeMeshes[Debdaru], TreeMeshes[Krishnachura]},
                {18, TreeMeshes[TalPalm], TreeMeshes[Coconut]},
                {TreeMeshes[Banyan], TreeMeshes[Mahogany], TreeMeshes[Bakul]},
                {TreeMeshes[Krishnachura]}
            };
            V2 Centre = Game.avatar.center;
            int Count = Group == 3 ? 1 : Group ? 3 : 4;
            for (int I = 0; I < Count; ++I)
            {
                V2 Spot = Centre + V2{(I - .5f * (Count - 1)) * 2.f, 0};
                int Id = Groups[Group][I];
                Scene.draw(Id, at(Spot, TerrainHeight), 0, {.19f, .19f, .19f});
                Scene.draw(Id == TreeMeshes[Krishnachura] ? FallenFlowers : Verge,
                           at(Spot, TerrainHeight), 0, {.19f, .19f, .19f});
            }
            if (Group == 3)
                Scene.view(at(Centre, .1f), 0, 27, .33f, false);
            else
                Scene.view(at(Centre, Palms ? 1.2f : .95f), 0, 10, Palms ? 2.05f : 2.75f, false);
        }
        else if (StreetPreview && PreviewSite >= 0 && !Game.quit)
        {
            using namespace Dhaka;
            const auto& S = Game.city.sites[PreviewSite];
            Game.menus.labels.clear();
            // Handheld accessories need their carrier's skeleton. Hide both
            // halves of the pair while inspecting the placement.
            std::erase_if(Game.scene.draws, [&](const Draw& D)
            {
                return (D.character && (D.Origin.flat() - S.point).length() < .9f) ||
                       D.Id == GroceryBag || (D.Id >= 27 && D.Id <= 29) || (D.Id >= 903 && D.Id <= 906);
            });
            if (S.model == 22)
                Game.scene.view(at(S.point - forward(S.yaw) * (.5f * S.d), .94f), S.yaw + 34, -14, .95f, false);
            else
                Game.scene.view(at(S.point, .46f * S.h + PavingHeight), S.yaw + 19, 14,
                                std::max(.19f, .69f * S.h), false);
        }
        else if (FacadePreview && !Game.quit)
        {
            // Isolate each assembled shop from neighbouring lots.
            using namespace Dhaka;
            auto& Scene = Game.scene;
            Game.menus.labels.clear();
            std::erase_if(Scene.draws, [](const Draw& D) { return D.Id != 26 && D.Id < 1000; });
            Scene.lights.clear();
            Site Lot{};
            Lot.model = 1 + (SmokeFrame - 1) / 16;
            auto Center = at(Game.avatar.center);
            Scene.view(Center + V3{0, .76f, -1.5f}, 16, -6, 1.08f, false);
            auto Index = std::find_if(Game.city.sites.begin(), Game.city.sites.end(),
                                     [&](const Site& S) { return S.model == Lot.model; });
            if (Index != Game.city.sites.end())
            {
                Lot = *Index;
                Lot.point = Game.avatar.center;
                Lot.yaw = 0;
                Lot.w = Lot.d = 15 * .195f;
                Scene.drawBuilding(Lot, Game.city.buildings[Index - Game.city.sites.begin()], 0, 500, true);
            }
        }
        else if (DistrictPreview && !StreetPreview && !Game.quit && (SmokeFrame - 1) % DistrictFrames >= 80 &&
                 Game.city.places[Game.avatar.dest].name == "Hatirjheel")
        {
            // The roofline camera orbits a point in the lake. Don't draw
            // the camera's stand-in as a pedestrian standing on the water.
            Game.scene.animations.erase({Dhaka::Role::Player, Game.household.selected});
            std::erase_if(Game.scene.draws, [](const Dhaka::Draw& D)
            {
                return D.character && D.actorKey.first == Dhaka::Role::Player;
            });
        }
        else if (DistrictPreview && !StreetPreview && (SmokeFrame - 1) % DistrictFrames >= 25 &&
                 (SmokeFrame - 1) % DistrictFrames <= 36)
        {
            // Inspect the closest wall fitting in the actual street draw list.
            using namespace Dhaka;
            const Draw* Nearest = nullptr;
            float Best = 15;
            for (const auto& Part : Game.scene.draws)
            {
                if (Part.Id != Condenser && Part.Id != RustedCondenser)
                    continue;
                V2 Delta = (Part.Origin - Game.scene.camera.Position).flat();
                if (Delta.dot(Part.Z.flat()) > 0 && Delta.length() < Best)
                {
                    Nearest = &Part;
                    Best = Delta.length();
                }
            }
            // The closest condenser at Hatirjheel faces a narrow gap.
            // Inspect the shop from the lane so the lens stays outside.
            if (Game.city.places[Game.avatar.dest].name == "Hatirjheel")
            {
                Game.menus.labels.clear();
                Game.scene.view(at(Game.avatar.center, .52f), Game.avatar.yaw + 19, -8, .48f, false);
            }
            else if (Nearest)
            {
                Game.menus.labels.clear();
                Game.scene.view(Nearest->Origin, Nearest->Z.flat().yaw() + 21, -9, .56f, false);
            }
        }
        if (DistrictPreview && !StreetPreview && !FacadePreview && FScreenshotRequest::IsScreenshotRequested())
        {
            const auto& C = Game.scene.camera;
            UE_LOG(LogTemp, Display, TEXT("District %s frame %d minute %d rain %.3f traffic %d eye %.5f %.5f %.5f forward %.5f %.5f %.5f"),
                   UTF8_TO_TCHAR(Game.city.places[Game.avatar.dest].name.c_str()), (SmokeFrame - 1) % DistrictFrames,
                   Game.sim.clock, Game.sim.weather.rain, int32(Game.transport.traffic.size()),
                   C.Position.X, C.Position.Y, C.Position.Z, C.Forward.X, C.Forward.Y, C.Forward.Z);
        }
        if (ClothPreview && !Game.quit)
        {
            // Turn the same three models through a crosswind, hold the back
            // view through the gust, then return with the wind switched off.
            using namespace Dhaka;
            auto& Scene = Game.scene;
            std::erase_if(Scene.draws, [](const Draw& D) { return D.character; });
            const int Frame = SmokeFrame - 21;
            const float Turn = FMath::SmoothStep(0.f, 36.f, float(Frame)) +
                               FMath::SmoothStep(74.f, 112.f, float(Frame));
            const float Gust = FMath::SmoothStep(40.f, 51.f, float(Frame)) -
                               FMath::SmoothStep(59.f, 71.f, float(Frame));
            Game.sim.weather.wind = {Gust, 0};
            for (int I = 0; I < 3; ++I)
                Scene.actor({Role::Clerk, I}, I, {(I - 1) * .88f, 0, -1.6f}, 180 * Turn, 1, Clip::Idle);
            Scene.view({0, .91f, -1.6f}, 0, 5, 1.03f, false);
        }
        else if (RigPreview && !Game.quit)
        {
            using namespace Dhaka;
            auto& Scene = Game.scene;
            std::erase_if(Scene.draws, [](const Draw& D) { return D.character; });
            const int Shot = (SmokeFrame - 1) / 20;
            constexpr float Sizes[] = {8.5f, 5.f, 2.8f, 1.05f, .38f, .38f};
            const ActorKey Key{Role::Resident, 0};
            Scene.actor(Key, Game.population.people[0].design, {0, 0, -1.6f}, 12, 1, Clip::Idle, 0);
            // Hold the performance constant so only the rendering changes.
            auto& State = Scene.animations.at(Key);
            State.blink = State.eyeSide = State.headPitch = State.headYaw = State.activityTime = 0;
            State.smile = .5f;
            Scene.view({0, Shot < 4 ? .91f : 1.49f, -1.6f}, 0, 2, Sizes[Shot], false);
        }
        else if (LineupPreview)
        {
            // Fit four complete silhouettes in the wardrobe camera. Reuse
            // components between shots to exercise model and dye changes.
            using namespace Dhaka;
            auto& Scene = Game.scene;
            std::erase_if(Scene.draws, [](const Draw& D) { return D.character; });
            Scene.animations.erase({Role::Preview, Game.household.selected});
            const int Shot = (SmokeFrame - 1) / 20;
            const int First = 4 * (FittingPreview ? Shot / 3 : Shot);
            constexpr Clip Poses[] = {Clip::Walk, Clip::Sit, Clip::Order};
            const Clip Pose = FittingPreview ? Poses[Shot % 3] : Clip::Idle;
            const int Count = FMath::Min(4, DesignCount - First);
            for (int I = 0; I < Count; ++I)
            {
                float X = (I - (Count - 1) * .5f) * .78f;
                const ActorKey Key{Role::Clerk, I};
                Scene.actor(Key, First + I, {X, 0, -1.6f}, X * 12 + (FittingPreview ? 24 : 0), 1, Pose);
                if (FittingPreview)
                {
                    auto& State = Scene.animations.at(Key);
                    State.phase = I % 2 ? .75f : .25f;
                    State.activityTime = .8f;
                }
            }
            Scene.view({0, .91f, -1.6f}, 0, 5, FittingPreview ? 1.24f : 1.06f, false);
        }
        if (LightingPreview)
        {
            using namespace Dhaka;
            Game.menus.labels.clear();
            // Compare the same shot dry and after rain, then advance the taxi.
            if (SmokeFrame >= 151)
            {
                Game.sim.weather.wetness = 1;
                Game.sim.weather.puddles = .68f;
                if (SmokeFrame >= 301)
                {
                    Game.sim.weather.rain = .78f;
                    Game.sim.weather.cloud = .88f;
                }
            }
            if (SmokeFrame <= 90 || (SmokeFrame >= 151 && SmokeFrame <= 210))
            {
                const auto Facing = forward(Game.avatar.yaw);
                const float Distance = 2.6f - .033f * FMath::Max(0, SmokeFrame - 180);
                Game.scene.drawVehicle(37, Game.avatar.center + Facing * Distance + Facing.side() * .26f,
                                       Facing * -1, .87f, {}, 0);
            }
        }
        if (FleetPreview && SmokeFrame >= FleetEnd - 20)
        {
            using namespace Dhaka;
            Game.menus.labels.clear();
            std::erase_if(Game.scene.draws, [](const Draw& D)
            {
                // Held props need the same actors as in Stage::DrawInstance.
                return D.character || D.actorKey.first == Role::Shop || D.Id == GroceryBag ||
                       (D.Id >= 27 && D.Id <= 29) || (D.Id >= 903 && D.Id <= 906);
            });
            Game.scene.view(at(Game.avatar.center, .63f), Game.avatar.yaw, 12, 1.69f, false);
        }
        else if (CharacterPreview && SmokeFrame >= 120 && SmokeFrame < (FleetPreview ? FleetEnd : 240))
        {
            using namespace Dhaka;
            Game.menus.labels.clear();
            std::erase_if(Game.scene.draws, [](const Draw& D)
            {
                return D.character || D.actorKey.first == Role::Shop || D.Id == GroceryBag ||
                       D.Id == 21 || VehicleArt::accessory(D.Id) || (D.Id >= 27 && D.Id <= 49) ||
                       (D.Id >= 621 && D.Id <= Dhaka::SedanRightWheel) || (D.Id >= 903 && D.Id <= 908) || D.Id == ReverseLamp;
            });
            constexpr int Fleet[] = {TrafficMotorcycle, 30, 37, 36, TrafficMotorcycle, 30};
            constexpr int TransitFleet[] = {36, 30, 21, 36, 21, 30};
            bool Transit = TrafficPreview && FParse::Param(FCommandLine::Get(), TEXT("DhakaTransitSmoke"));
            int Index = (SmokeFrame - 120) / 20;
            Vehicle Car;
            Car.model = FleetPreview ? FleetViews[Index] :
                        TrafficPreview ? (Transit ? TransitFleet[Index] : Fleet[Index]) : 37 + Index;
            Car.driver.rolling = SmokeFrame * .008f;
            if (FleetPreview)
                Game.scene.seconds = .2f; // hold the visible half of the indicator cycle
            bool Rear = FleetPreview ? Index >= 15 : TrafficPreview && Index >= 2 && !(Transit && Index == 4);
            Car.driver.braking = Rear;
            if (FleetPreview && Rear && Car.model == 38)
                Car.driver.velocity = -1;
            Car.driver.indicator = TrafficPreview ? -1 : 0;
            auto Dir = forward(Game.avatar.yaw - (Rear ? 40 : 135));
            bool Ride = FleetPreview && Car.model == 21 && !Rear;
            auto Chassis = Game.scene.draws.size();
            Game.scene.drawVehicle(Car.model, Game.avatar.center, Dir, Car.scale(), Car.driver, Ride ? 0 : 9,
                                   false, FleetPreview && Index == 20);
            if (Ride)
            {
                // Keep the animation graph running while street traffic is paused.
                Game.scene.animationDt = Input.Dt;
                Rickshaw::rider(Game.scene, Chassis, {Role::Rider, -1}, Rickshaw::HireDriver, Clip::Pedal);
                Rickshaw::rider(Game.scene, Chassis, {Role::Clerk, -1}, 0, Clip::Sit);
            }
            float Size = Car.bus() ? .68f : Car.model == 21 || Car.model == 36 ? .32f :
                         Car.model == TrafficMotorcycle ? .29f : .446f;
            if (FParse::Param(FCommandLine::Get(), TEXT("DhakaDetailSmoke")))
                Game.scene.view(at(Game.avatar.center, Car.bus() ? .403f : .232f),
                                Game.avatar.yaw + 22, 7, Size*.56f, false);
            else
                Game.scene.view(at(Game.avatar.center, Car.bus() ? .33f : .20f),
                                Game.avatar.yaw, 14, Size, false);
        }
        if (CharacterPreview && !TrafficPreview && SmokeFrame >= 362)
        {
            using namespace Dhaka;
            Game.menus.labels.clear();
            auto& Scene = Game.scene;
            if (SmokeFrame < 420)
            {
                // Inspect the same pair in front of the counter, then follow
                // the clerk as the customers leave the frame.
                float Z = .65f - (SmokeFrame - 362) * .035f;
                bool Chat = SmokeFrame >= 390;
                Performance A{{1, 0}, Chat ? 0 : -1, false, true, Chat ? Gesture::None : Gesture::Phone};
                Performance B{{-1, 0}, Chat ? 0 : -1, true, false, Chat ? Gesture::None : Gesture::Wipe,
                              std::clamp((SmokeFrame - 368) / 22.f, 0.f, 1.f)};
                Scene.actor({Role::Walker, -1}, 9, {-.54f, 0, Z}, 0, 1, Clip::Walk, 0, A);
                Scene.actor({Role::Walker, -2}, 12, {.54f, 0, Z}, 0, 1, Clip::Walk, 1, B);
                if (FParse::Param(FCommandLine::Get(), TEXT("DhakaDetailSmoke")))
                {
                    // Include the chin when the walker looks down at a phone.
                    Scene.view({SmokeFrame < 401 ? -.54f : .54f, GeneratedCast ? 1.48f : 1.54f, Z},
                               0, 2, GeneratedCast ? .39f : .268f, false);
                }
                else
                    Scene.view({0, 1.15f, Z}, 0, 6, .96f, false);
            }
            else if (SmokeFrame < 445)
                Scene.view({.1f, 1.24f, 2.1f}, -19, 9, .74f, false);
            else if (SmokeFrame < 465)
                Scene.view({0, 1.24f, 1.65f}, -61, 12, .94f, false);
            else if (SmokeFrame < 485)
                Scene.view({-3.12f, .87f, -.95f}, -69, 17, 1.22f, false);
            else if (SmokeFrame >= 505)
                Scene.view({-3.12f, .88f, -.95f}, -69, 17, 1.4f, false);
            else
                Scene.view({-3.12f, 1.08f, -.95f}, -54, 20, .93f, false);
        }
        if (WeatherPreview && SmokeFrame >= 151 && SmokeFrame < 161)
            Game.scene.view(Dhaka::at(Game.avatar.center, .64f), Game.avatar.yaw, -8, Game.avatar.zoom, false);
        if (Game.menus.photoRequested)
        {
            Game.menus.photoRequested = false;
            if (PhotoPath.IsEmpty() && !FScreenshotRequest::IsScreenshotRequested())
            {
                PhotoPath = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir() /
                    FString::Printf(TEXT("Dhaka-%lld.png"), FDateTime::Now().GetTicks()));
                FScreenshotRequest::RequestScreenshot(PhotoPath, false, false);
                Game.menus.open(Dhaka::Panel::None);
            }
        }
        // At city scale the opaque Canvas map covers the entire scene.
        // Keep HUD/input and simulation running, skip the hidden 3D pass.
        const bool FullMap = !Game.avatar.inside && Game.menus.panel != Dhaka::Panel::Wardrobe && Game.avatar.zoom > 28;
        if (FullMap != MapOnly)
        {
            if (auto* Viewport = Owner.GetWorld()->GetGameViewport())
            {
                if (MapOnly || !Viewport->bDisableWorldRendering)
                {
                    MapOnly = FullMap;
                    Viewport->bDisableWorldRendering = MapOnly;
                }
            }
        }
        ApplyDisplaySettings();
        if (StreetPass && !Game.quit)
        {
            // Resolve the animation blend on recycled crowd meshes even
            // though the gallery holds the clock and traffic still.
            if (StreetPass >= 17)
                Game.scene.animationDt = Input.Dt;
            const int32 ViewIndex = (SmokeFrame - 1) / ViewFrames;
            const auto& View = StreetPassViews(StreetPass, Game.city)[ViewIndex];
            if (!View.Shoulder)
                Game.scene.view(Dhaka::at(View.Target(), View.Height),
                                Game.avatar.yaw, View.Pitch, View.Size, false);
            if (StreetPass == 43 && (ViewIndex < 11 || ViewIndex >= 23))
                VehicleStudy(Game, ViewIndex);
            if (StreetPass == 41 && ViewIndex < 13)
                ClothingStudy(Game, ViewIndex);
            if (StreetPass == 40 && ViewIndex < 11)
                NeighbourStudy(Game, ViewIndex);
            bool LoadingBay = false;
            if (StreetPass == 46 || (StreetPass >= 48 && StreetPass <= 57))
            {
                if (PilotTiming)
                {
                    CSV_CUSTOM_STAT_GLOBAL(DhakaPilotView, ViewIndex + 1, ECsvCustomStatOp::Set);
                    CSV_CUSTOM_STAT_GLOBAL(DhakaPilotFrame, (SmokeFrame - 1) % ViewFrames + 1, ECsvCustomStatOp::Set);
                }
                if (StreetPass == 46 && ViewIndex == 9 && !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalPilot")))
                    LoadingBay = PilotLoadingBay(Game.scene);
                // Live bus destinations are generated after the baked signs
                // have been masked. Suppress their separate mesh in this review.
                if (FParse::Param(FCommandLine::Get(), TEXT("DhakaHideSigns")))
                    std::erase_if(Game.scene.draws, [](const Dhaka::Draw& D) { return D.Id <= -100; });
            }
            // Keep the actual shop pair and their handoff. The first
            // ordinary morning had a passer between the lens and saucer.
            // Limit the clear sightline to these stills, never the replay.
            const bool ShopStudy = (StreetPass == 42 || (StreetPass == 44 && ViewIndex < 5)) &&
                                   !FParse::Param(FCommandLine::Get(), TEXT("DhakaShopCrowd"));
            if (ShopStudy || (StreetPass == 39 && (ViewIndex == 2 || ViewIndex == 5)))
            {
                // The two cabinet studies put the lens in the walking strip.
                // Exclude nearby carriers and their props from these stills
                // only. Keep the normal crowd for the street and car views.
                std::erase_if(Game.scene.draws, [&](const Dhaka::Draw& D)
                {
                    const bool Held = D.Id == Dhaka::GroceryBag || (D.Id >= 27 && D.Id <= 29) ||
                                      (D.Id >= 903 && D.Id <= 906);
                    if (ShopStudy && D.actorKey.first == Dhaka::Role::Shop)
                        return false;
                    if (!(D.character || Held) || (D.Origin.flat() - View.Target()).length() >= (ShopStudy ? 2.f : .8f))
                        return false;
                    // Consume keeps skeletal components alive by animation key.
                    if (D.character)
                        Game.scene.animations.erase(D.actorKey);
                    return true;
                });
            }
            if (View.Driver)
            {
                const auto& Sedan = Game.player.sedan;
                Game.scene.camera.Position = Dhaka::at(Sedan.pos + Sedan.dir.side() * .07f + Sedan.dir * .08f,
                                                       Game.city.streetHeight(Sedan.pos) + .21f);
            }
            const int32 TakeFrame = SmokeFrame - ViewIndex * ViewFrames - CrowdWarmup;
            const bool RecordCrowd = StreetPass == 32 && TakeFrame > 0;
            if (RecordCrowd || (StreetPass == 17 && SmokeFrame % ViewFrames == 0))
            {
                const auto Kind = RecordCrowd ? (ViewIndex ? Dhaka::StreetGroup::Adda : Dhaka::StreetGroup::Pupils)
                                              : Dhaka::StreetGroup::Kind(ViewIndex / 2);
                const bool RainOff = Game.sim.weather.rain >= .4f &&
                    (Kind == Dhaka::StreetGroup::Cricket || Kind == Dhaka::StreetGroup::Stroll);
                int32 Count = 0;
                for (const auto& D : Game.scene.draws)
                    if (D.character && D.actorKey.first == Dhaka::Role::StreetLife)
                    {
                        const auto& Group = Game.scene.streetGroup(D.actorKey.second / 2);
                        if (Group.kind == Kind && (Group.centre - View.Target()).length() < 1.1f)
                            ++Count;
                    }
                if (Count != (RainOff ? 0 : Kind == Dhaka::StreetGroup::Guard ? 1 : 2))
                    UE_LOG(LogTemp, Error, TEXT("G%d %s frame %d has %d participants"), StreetPass, View.Name,
                           SmokeFrame, Count);
            }
            if (RecordCrowd)
            {
                const int32 Frame = ViewIndex * CrowdFrames + TakeFrame;
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Motion/Frame-%03d.png"), Frame), false, false);
            }
            const bool Film = StreetPass == 44 && ViewIndex < 4 &&
                              FParse::Param(FCommandLine::Get(), TEXT("DhakaG44Motion"));
            if (Film)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() /
                    FString::Printf(TEXT("Motion/Frame-%03d.png"), SmokeFrame), false, false);
            if (SmokeFrame % ViewFrames == 0)
            {
                FString File = FString::Printf(TEXT("G%d-%s.png"), StreetPass, View.Name);
                if (StreetPass >= 15)
                {
                    const auto& C = Game.scene.camera;
                    const int32 Number = ViewIndex + 1;
                    File = FString::Printf(TEXT("G%d-%02d.png"), StreetPass, Number);
                    if (StreetPass == 31)
                        UE_LOG(LogTemp, Display, TEXT("G31 view %d open %d power %.4f"), Number,
                               int32(Game.sim.openNow()), Dhaka::Atmosphere::shopPower(Game.sim));
                    if (StreetPass == 45)
                    {
                        const Dhaka::LocalStop Guide = Number == 11 ? Dhaka::LocalStop{LunchDistrict, false} :
                                                                     Dhaka::LocalStop{Game.city.home, true};
                        const auto& Door = Game.city.guideDoor(Guide);
                        const auto* Stop = FindGuideStop(Game, Guide);
                        if (!Stop)
                            throw std::runtime_error("Missing guide frontage in G45");
                        const auto Facing = Dhaka::forward(Game.city.sites[Door.id].yaw);
                        const int32 Shutters = int32(std::count_if(Game.scene.draws.begin(), Game.scene.draws.end(), [&](const Dhaka::Draw& D)
                        {
                            return D.Id == Dhaka::CounterShutter && (D.Origin.flat() - Door.point).length() < Stop->width * .5f;
                        }));
                        const int32 Umbrellas = int32(std::count_if(Game.scene.draws.begin(), Game.scene.draws.end(), [](const Dhaka::Draw& D)
                        {
                            return D.Id >= 903 && D.Id <= 906;
                        }));
                        const int32 Drips = int32(std::count_if(Game.scene.runoff.begin(), Game.scene.runoff.end(), [&](const Dhaka::Monsoon::Runoff& Stream)
                        {
                            const auto Delta = Stream.lip.flat() - Door.point;
                            return std::abs(Delta.dot(Facing) + .189f) < .008f &&
                                   std::abs(Delta.dot(Facing.side())) < Stop->width * .5f;
                        }));
                        const auto& Prompt = Game.actions.prompt;
                        UE_LOG(LogTemp, Display, TEXT("G45 view %d open %d power %.4f shutters %d drips %d umbrellas %d guide %d"),
                               Number, int32(Game.sim.openNow()), Dhaka::Atmosphere::shopPower(Game.sim),
                               Shutters, Drips, Umbrellas, int32(Prompt.kind == Door.kind && Prompt.id == Door.id && Prompt.sign == Door.sign));
                    }
                    if (StreetPass == 30)
                    {
                        const float Depth = Game.city.waterDepth(View.Target(), Game.sim.weather);
                        UE_LOG(LogTemp, Display, TEXT("G30 view %d depth %.2f cm streams %d"),
                               Number, Depth, int32(Game.scene.runoff.size()));
                    }
                    if (StreetPass == 46)
                    {
                        const auto& Draws = Game.scene.draws;
                        const auto VisibleCast = std::count_if(Draws.begin(), Draws.end(), [](const Dhaka::Draw& D)
                        {
                            return D.character && D.actorKey.first != Dhaka::Role::Player;
                        });
                        UE_LOG(LogTemp, Display, TEXT("G46 view %d people %d loading %d area %s"),
                               Number, int32(VisibleCast), int32(LoadingBay), UTF8_TO_TCHAR(Game.city.areaName(View.Target()).c_str()));
                        if (PilotTiming)
                            UE_LOG(LogTemp, Display, TEXT("G47 lens %d up %.6f %.6f %.6f fov %.6f"), Number,
                                   C.Up.X, C.Up.Y, C.Up.Z, C.Fov);
                    }
                    UE_LOG(LogTemp, Display, TEXT("District %s frame %d minute %d rain %.3f traffic %d eye %.5f %.5f %.5f forward %.5f %.5f %.5f"),
                           View.Name, Number, Game.sim.clock, Game.sim.weather.rain, int32(Game.transport.traffic.size()),
                           C.Position.X, C.Position.Y, C.Position.Z, C.Forward.X, C.Forward.Y, C.Forward.Z);
                }
                if (StreetPass != 32 && !Film && !((StreetPass == 46 || (StreetPass >= 48 && StreetPass <= 57)) && PilotTiming))
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / File, StreetPass == 45 && View.Shoulder, false);
            }
        }
        else if (AnimationPreview)
        {
            const char* Shot = Dhaka::AnimationPreview::compose(Game, Replay, AnimationFrame);
            // Fit the ankle-length wrap to exactly the same evaluated poses.
            // Only replace the preview mesh, keeping replay inputs and actor keys.
            if (FParse::Param(FCommandLine::Get(), TEXT("DhakaG8Saree")))
                for (auto& D : Game.scene.draws)
                    if (D.character && D.actorKey.second == Game.household.selected &&
                        (D.actorKey.first == Dhaka::Role::Family || D.actorKey.first == Dhaka::Role::Player))
                        D.Id = 50;
            const bool Record = FParse::Param(FCommandLine::Get(), TEXT("DhakaG8Motion")) &&
                                Dhaka::AnimationPreview::recording(Replay, AnimationFrame);
            if (Record || Shot)
            {
                const FString File = Record ? FString::Printf(TEXT("Motion/Frame-%03d.png"), SmokeFrame)
                                            : FString::Printf(TEXT("Animation-%s.png"), UTF8_TO_TCHAR(Shot));
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / File, false, false);
            }
            if (Shot)
                UE_LOG(LogTemp, Display, TEXT("Dhaka G8 %s frame %d minute %d"), UTF8_TO_TCHAR(Shot),
                       SmokeFrame, int(Game.scene.camera.Minute));
        }
        else if (!ReplayCondition.IsEmpty() && !PortraitPreview && !StreetPass)
        {
            Replay.camera(Game);
            RecordStreetFrame(StartSeconds);
        }
        Consume();
        UpdateAudio(Dt);
    }
    catch (const std::exception& Error)
    {
        UE_LOG(LogTemp, Error, TEXT("Dhaka frame failed %s"), UTF8_TO_TCHAR(Error.what()));
        Failed = true;
        if (RoomPreview || AudioSmoke || !ReplayCondition.IsEmpty())
            UKismetSystemLibrary::QuitGame(&Owner, &Owner, EQuitPreference::Quit, false);
    }
}
void FDhakaStage::Stop()
{
    if (ShowcaseCapture.IsValid())
        UGameViewportClient::OnScreenshotCaptured().Remove(ShowcaseCapture);
    // Save synchronously before a scripted replay exits. Measure the floating
    // point master before conversion so the WAV cannot hide clipped peaks.
    if (FParse::Param(FCommandLine::Get(), TEXT("DhakaRecordAudio")))
        if (auto* Mixer = FAudioDeviceManager::GetAudioMixerDeviceFromWorldContext(&Owner))
        {
            float Channels = 0, Rate = 0, Peak = 0;
            const auto& Buffer = Mixer->StopRecording(nullptr, Channels, Rate);
            TArray<int16> PCM;
            PCM.Reserve(Buffer.Num());
            for (float Sample : Buffer)
            {
                Peak = FMath::Max(Peak, FMath::Abs(Sample));
                PCM.Add(int16(FMath::Clamp(Sample, -1.f, 1.f) * 32767));
            }
            if (PCM.Num() && Channels > 0 && Rate > 0)
            {
                TArray<uint8> Wav;
                SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num() * sizeof(int16),
                                  int32(Channels), int32(Rate));
                if (FFileHelper::SaveArrayToFile(Wav, *(FPaths::ProjectSavedDir() / TEXT("DhakaMix.wav"))))
                    UE_LOG(LogTemp, Display, TEXT("Dhaka master %.2f seconds, peak %.5f"), PCM.Num() / Channels / Rate, Peak);
            }
        }
    if (SmokeFrame >= 0 && Ambience)
        UE_LOG(LogTemp, Display, TEXT("Dhaka ambience rendered %llu stereo frames"), uint64(Ambience->framesRendered()));
    if (MapOnly)
        if (auto* Viewport = Owner.GetWorld()->GetGameViewport())
            Viewport->bDisableWorldRendering = false;
    if (AppliedPercent)
        IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->Unset(
            ECVF_SetByGameSetting, TEXT("DhakaDisplay"));
    if (!OnlineView && SmokeFrame < 0 && !Game.save())
        UE_LOG(LogTemp, Warning, TEXT("Could not write household save"));
    if (IsValid(WorldRoot))
        WorldRoot->Destroy();
    if (IsValid(Camera))
        Camera->Destroy();
}

// Store wall-clock intervals on the frame that was presented. Simulation dt
// is scripted, and screenshot readback must not inflate the timing budget.
void FDhakaStage::RecordStreetFrame(double Start)
{
    const FString Folder = FPaths::ProjectSavedDir() / TEXT("G1");
    if (ReplayStart == 0)
    {
        if (!IFileManager::Get().MakeDirectory(*Folder, true))
            throw std::runtime_error("Cannot create G1 output directory");
        if (Replay.showcase)
        {
            const FString Motion = Folder / TEXT("Motion");
            if (!IFileManager::Get().MakeDirectory(*Motion, true))
                throw std::runtime_error("Cannot create G19 motion directory");
            ShowcaseCapture = UGameViewportClient::OnScreenshotCaptured().AddLambda(
                [this, Motion](int32 Width, int32 Height, const TArray<FColor>& Pixels)
                {
                    TArray64<uint8> JPEG;
                    const FString Path = Motion / FString::Printf(TEXT("%04d.jpg"), Replay.frame);
                    if (!FImageUtils::CompressImage(JPEG, TEXT("jpg"), FImageView(Pixels.GetData(), Width, Height), 94) ||
                        !FFileHelper::SaveArrayToFile(JPEG, *Path))
                        UE_LOG(LogTemp, Error, TEXT("Cannot save %s"), *Path);
                });
        }
        ReplayRows.Reserve(512 * 1024);
        ReplayRows = TEXT("frame,leg,shot,minute,rain,wetness,puddles,fog,traffic,moving,people,")
                     TEXT("x,y,z,fx,fy,fz,ux,uy,uz,vfov,width,height,percent,performance,peak_bytes,");
        if (Replay.fixedShoulder)
            ReplayRows += TEXT("shoulder,hud,player_x,player_y,yaw,zoom,");
        ReplayRows += Replay.showcase ? TEXT("step_s,ms\n") : TEXT("ms\n");
        UE_LOG(LogTemp, Display, TEXT("G1 hardware %s / %s / %llu bytes"),
               *FPlatformMisc::GetCPUBrand(), *FPlatformMisc::GetPrimaryGPUBrand(),
               uint64(FPlatformMemory::GetConstants().TotalPhysical));
    }
    else
    {
        if (Replay.frame > SkipUntil && !Replay.showcase)
            ReplayRows.Appendf(TEXT("%.4f"), (Start - ReplayStart) * 1000);
        ReplayRows += TEXT("\n");
    }
    ReplayStart = Start;
    if (Game.quit)
    {
        if (!FFileHelper::SaveStringToFile(ReplayRows, *(Folder / TEXT("frames.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            throw std::runtime_error("Cannot write G1 frame data");
        UE_LOG(LogTemp, Display, TEXT("G1 complete %s, tea Tk %d, parked and home"), *ReplayCondition, Replay.paid);
        return;
    }
    if (Replay.frame <= 35 || Replay.shot)
        SkipUntil = Replay.frame + 3;
    const FString Shot = Replay.shot ? UTF8_TO_TCHAR(Replay.shot) : TEXT("");
    if (Replay.showcase && (!Replay.leftHandoff || Shot == TEXT("handoff")))
        FScreenshotRequest::RequestScreenshot(Folder / TEXT("motion.jpg"), false, false);
    else if (Replay.shot && !Replay.showcase && !FParse::Param(FCommandLine::Get(), TEXT("DhakaTimingOnly")))
        FScreenshotRequest::RequestScreenshot(Folder / (Shot + TEXT(".png")), false, false);
    const auto& W = Game.sim.weather;
    const auto& C = Game.scene.camera;
    const auto& Traffic = Game.transport.traffic;
    const int32 Moving = std::count_if(Traffic.begin(), Traffic.end(),
        [](const auto& V) { return V.driver.velocity > .1f; });
    const int32 Characters = std::count_if(Game.scene.draws.begin(), Game.scene.draws.end(),
        [](const auto& D) { return D.character; });
    static const auto* Scale = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
    ReplayRows.Appendf(TEXT("%d,%s,%s,%.5f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,")
                       TEXT("%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.2f,%d,%d,%.1f,%d,%llu,"),
                       Replay.frame, UTF8_TO_TCHAR(Replay.name()), *Shot, Game.sim.clock + double(Game.sim.fraction),
                       W.rain, W.wetness, W.puddles, W.fog, int32(Traffic.size()), Moving, Characters,
                       C.Position.X, C.Position.Y, C.Position.Z, C.Forward.X, C.Forward.Y, C.Forward.Z,
                       C.Up.X, C.Up.Y, C.Up.Z, C.Fov, Input.Width, Input.Height, Scale->GetFloat(),
                       int32(Game.performanceMode), uint64(FPlatformMemory::GetStats().PeakUsedPhysical));
    if (Replay.fixedShoulder)
        ReplayRows.Appendf(TEXT("%d,%d,%.6f,%.6f,%.5f,%.5f,"), Game.avatar.shoulder, int32(Replay.showHud),
                           Game.avatar.center.X, Game.avatar.center.Y, Game.avatar.yaw, Game.avatar.zoom);
    if (Replay.showcase)
        ReplayRows.Appendf(TEXT("%.4f,"), Input.Dt);
}
