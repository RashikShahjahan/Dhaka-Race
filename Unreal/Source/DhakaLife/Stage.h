#pragma once

#include "CoreMinimal.h"
#include "Banasree.h"
#include "Atmosphere.h"
#include "StreetDetail.h"
#include "AudioPreview.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/Texture2D.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"

class UInstancedStaticMeshComponent;
class ADhakaController;
class ADhakaHud;
struct FDhakaWalker;
struct FDhakaPocket;
class ACameraActor;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyLightComponent;
class UPointLightComponent;
class USpotLightComponent;
class USceneCaptureComponent2D;
class UAudioComponent;
class UProceduralMeshComponent;
class UMaterialInterface;
class UTexture2D;
namespace Dhaka { class Soundscape; }

class FDhakaStage
{
    struct FGeometry
    {
        TArray<FVector> Points, Normals;
        TArray<FColor> Colors;
        TArray<FVector2D> UV, AB;
        UInstancedStaticMeshComponent* Instances = nullptr;
        TArray<FTransform> Transforms, Previous;
        FVector Headlamp = FVector::ZeroVector;
        TArray<int32> Triangles;
        TArray<UProceduralMeshComponent*> Pool;
        int32 Drawn = 0;
        void DiscardBuffers()
        {
            Points.Empty();
            Normals.Empty();
            Colors.Empty();
            UV.Empty();
            AB.Empty();
            Triangles.Empty();
        }
    };
    struct FLabel
    {
        Dhaka::Overlay Item;
        FString Text;
    };
    struct FSound
    {
        UAudioComponent* Component = nullptr;
        TArray<uint8> PCM;
        float Seconds = 0, Gain = 0;
        float Applied = -1;
    };
    ADhakaController& Owner;
    Dhaka::Game Game;
    TUniquePtr<Dhaka::StreetClient> OnlineView;
    friend class ADhakaController;
    TArray<uint8> Incoming;
    int64 IncomingTick = -1;
    FGuid Order;
    int Orders = 0;
    bool Waiting = false;
    void BuyTea();
    bool ApproachCounter();
    void TestMarket();
    void TestCounter();
    void TestHomes();
    void TestTransit();
    void Ride(Dhaka::Transit::Action Action);
    uint16 OlderMove = 0, LastMove = 0;
    int32 WalkTest = 0;
    int64 Meeting = -1, Reunion = -1;
    bool Separated = false, Waved = false, TookPhoto = false;
    void WalkFrame(float Dt);
    void TestWalk();
    TStrongObjectPtr<UMaterialInterface> Skin, PlayerSkin;
    struct FPerson
    {
        class USkeletalMeshComponent* Mesh = nullptr;
        class UMaterialInstanceDynamic* Material = nullptr;
        bool Player = false;
        bool Unused = true;
        int32 Design = -1;
        int32 CastAge = 0;
        float Stance = 0, Build = 0;
        uint64 Colors = 0;
        float PendingPoseTime = 0;
        float TurnLag = 0;
        int32 WalkerPose = INDEX_NONE;
        Dhaka::Carry Carry = Dhaka::Carry::None;
        bool Bag = false;
        bool Saucer = false;
        bool Flexed[2]{};
        bool Expressive = false;
    };
    TStrongObjectPtr<UClass> PersonBlueprint;
    TArray<TStrongObjectPtr<USkeletalMesh>> Wardrobe, Leads;
    TStrongObjectPtr<USkeletalMesh> Streetwear[Dhaka::DesignCount];
    std::map<Dhaka::ActorKey, FPerson> People;
    TArray<FPerson> SparePeople;
    TArray<TArray<FTransform>> WalkerPoses;
    void PrepareWalkerPoses();
    USkeletalMeshComponent* NewPersonMesh();
    void PrepareCrowd(double Deadline);
    bool LoadPeople();
    void CheckAnimation();
    void DrawPerson(const Dhaka::Draw& D, const FTransform& Transform);
    Dhaka::Request Input;
    int32 SavedScale = 0, AppliedPercent = 0;
    bool SavedPerformance = false;
    bool SavedAmbience = true;
    Dhaka::AudioLevels SavedLevels;
    float Duck = 0;
    float CueGain(int32 Channel) const;
    void UpdateAudio(float Dt);
    void ApplyDisplaySettings();
    FString Runtime;
    FString PhotoPath;
    ACameraActor* Camera = nullptr;
    USceneCaptureComponent2D* Reflection = nullptr;
    Dhaka::StreetLoad StreetLoad;
    bool ReducedEffects = false;
    float LastReflectionTime = -1;
    float LastReflectionFlash = 0;
    uint64 LastReflectionFrame = 0;
    bool LastReflectionRiver = false;
    void UpdateReflections();
    AActor* WorldRoot = nullptr;
    UDirectionalLightComponent* Sun = nullptr;
    UDirectionalLightComponent* PedestrianFill = nullptr;
    USkyLightComponent* Sky = nullptr;
    UExponentialHeightFogComponent* Fog = nullptr;
    UProceduralMeshComponent* Clouds = nullptr;
    UProceduralMeshComponent* Precipitation = nullptr;
    class UMaterialInstanceDynamic* CloudMaterial = nullptr;
    TStrongObjectPtr<UMaterialInterface> ParticleMaterial;
    double LastWeatherSample = -1;
    int32 LastThunder = -1, BoltStrike = -1;
    FVector BoltOrigin = FVector::ZeroVector;
    FVector2D CloudDrift = FVector2D::ZeroVector;
    float PreviousWeatherTime = 0;
    TArray<FVector> WeatherVertices;
    TArray<FLinearColor> WeatherColors;
    void SetupWeather();
    void DrawWeather();
    void SetWeatherLighting(float Day, float Twilight, bool Outdoors);
    FLinearColor WindParameters() const;
    TStrongObjectPtr<UMaterialInterface> Surface;
    TStrongObjectPtr<UMaterialInterface> Exterior;
    TStrongObjectPtr<UMaterialInterface> Road;
    TMap<int32, TStrongObjectPtr<UTexture2D>> Images;
    struct FPortraitKey
    {
        int Design = -1, Hair = 0, Dye = 0, Outfit = -1;
        bool operator==(const FPortraitKey&) const = default;
    };
    FPortraitKey Portraits[2];
    TMap<int32, FGeometry> Meshes;
    TArray<int32> StreetMeshes, StreetTextures;
    TArray<Dhaka::Block*> StreetRoads;
    Dhaka::V2 PreviousStreetPosition{};
    bool StreetQueued = false;
    void PrepareStreet(bool Loading = false);
    TMap<int32, TStrongObjectPtr<UMaterialInterface>> Materials;
    TArray<FLabel> Labels;
    FSound Sounds[Dhaka::Audio::Count];
    TSharedPtr<Dhaka::Soundscape, ESPMode::ThreadSafe> Ambience;
    float Night = 0;
    Dhaka::Atmosphere::DoorwayExposure Exposure;
    float BaseExposure = 0;
    FLinearColor PaintSun, PaintShade;
    void SetPaint(class UMaterialInstanceDynamic* Material) const;
    Dhaka::Atmosphere::StreetLight StreetLighting{};
    TMap<int32, FLinearColor> SignColours, WallColours;
    TArray<UPointLightComponent*> Fixtures;
    TArray<USpotLightComponent*> StreetFixtures, ShadowFixtures;
    void ReadLights();
    TArray<USpotLightComponent*> Headlights;
    void UpdateHeadlights();
    TStrongObjectPtr<UTexture2D> ContactMap;
    void UpdateStreetContact();
    double InteractPressed = -1;
    FVector2D LastMouse = FVector2D::ZeroVector;
    bool Failed = false;
    bool MapOnly = false;
    int32 SmokeFrame = -1;
    bool AudioSmoke = false;
    Dhaka::AudioPreview Listening;
    FString ReplayCondition, ReplayRows;
    bool GeneratedCast = true;
    bool LineupPreview = false;
    bool RigPreview = false;
    bool ClothPreview = false;
    bool FittingPreview = false;
    bool PortraitPreview = false;
    bool CastingPreview = false;
    bool ExpressionPreview = false;
    Dhaka::StreetReplay Replay;
    FDelegateHandle ShowcaseCapture;
    double ReplayStart = 0;
    int32 SkipUntil = 0;
    void RecordStreetFrame(double Start);
    bool CharacterPreview = false, TrafficPreview = false, FleetPreview = false;
    bool MotionPreview = false;
    bool AnimationPreview = false;
    int32 AnimationFrame = 0;
    bool StreetPreview = false;
    int32 PreviewSite = -1;
    bool FacadePreview = false;
    static constexpr int32 LunchDistrict = 134; // Dasherkandi, G44 inspection only
    static constexpr int32 BuildingFrames = 36;
    int32 StreetPass = 0;
    bool OriginalPeople = false;
    bool DistrictPreview = false;
    bool PhonePreview = false;
    bool RoomPreview = false;
    bool CreatorPreview = false;
    bool WeatherPreview = false, LightingPreview = false;
    double SampleStart = 0;
    float LastSkyHour = -100;
    bool StartLocal();
    void SetupWorld();
    void ReadGeometry(int32 Id);
    void ReadTexture(int32 Id);
    void DrawInstance(const Dhaka::Draw& D);
    void SetCamera(const Dhaka::Camera& View);
    void Play(const Dhaka::Audio& Cue);
    void Poll();
    void Consume();

  public:
    explicit FDhakaStage(ADhakaController& InOwner) : Owner(InOwner) {}
    bool Start();
    void ReceiveStreet(int64 TickNumber, int64 Ack, const TArray<FDhakaWalker>& Players, const FDhakaPocket& Pocket);
    void Stop();
    void Tick(float Dt);
    void Paint(ADhakaHud& Hud);
};
