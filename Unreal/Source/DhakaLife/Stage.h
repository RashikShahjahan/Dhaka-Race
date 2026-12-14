#pragma once

#include "CoreMinimal.h"
#include "Life.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"

class UInstancedStaticMeshComponent;
class ADhakaController;
class ADhakaHud;
class ACameraActor;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyLightComponent;
class UPointLightComponent;
class USceneCaptureComponent2D;
class UAudioComponent;
class UProceduralMeshComponent;
class UMaterialInterface;
class UTexture2D;

class FDhakaStage
{
    struct FGeometry
    {
        TArray<FVector> Points, Normals;
        TArray<FColor> Colors;
        TArray<FVector2D> UV, Dye, AB, CD;
        UInstancedStaticMeshComponent* Instances = nullptr;
        TArray<FTransform> Transforms, Previous;
        TArray<uint64> Dyes;
        TArray<int32> Triangles;
        TArray<UProceduralMeshComponent*> Pool;
        int32 Drawn = 0;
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
        float Seconds = 0;
        bool Loop = false;
    };
    ADhakaController& Owner;
    Dhaka::Game Game;
    TStrongObjectPtr<UMaterialInterface> Skin;
    TStrongObjectPtr<UTexture2D> Bones;
    Dhaka::Request Input;
    int32 SavedScale = 0, AppliedPercent = 0;
    void ApplyRenderScale();
    FString Runtime;
    ACameraActor* Camera = nullptr;
    USceneCaptureComponent2D* Reflection = nullptr;
    float LastReflectionTime = -1;
    void ReflectWater();
    AActor* WorldRoot = nullptr;
    UDirectionalLightComponent* Sun = nullptr;
    USkyLightComponent* Sky = nullptr;
    UExponentialHeightFogComponent* Fog = nullptr;
    TStrongObjectPtr<UMaterialInterface> Surface;
    TStrongObjectPtr<UMaterialInterface> Exterior;
    TStrongObjectPtr<UMaterialInterface> Road;
    TMap<int32, TStrongObjectPtr<UTexture2D>> Images;
    TMap<int32, FGeometry> Meshes;
    TMap<int32, TStrongObjectPtr<UMaterialInterface>> Materials;
    TArray<FLabel> Labels;
    FSound Sounds[3];
    float Night = 0;
    TArray<UPointLightComponent*> Fixtures;
    void ReadLights();
    double LastClick = -1;
    FVector2D LastMouse = FVector2D::ZeroVector;
    bool Failed = false;
    int32 SmokeFrame = -1;
    double SampleStart = 0;
    float LastSkyHour = -100;
    void SetupWorld();
    void ReadGeometry(int32 Id);
    void ReadTexture(int32 Id);
    void DrawInstance(const Dhaka::Draw& D);
    void SetCamera(const Dhaka::Camera& View);
    void Play(const Dhaka::Audio& Cue);
    void Poll();
    void SetBones();
    void Consume();

  public:
    explicit FDhakaStage(ADhakaController& InOwner) : Owner(InOwner) {}
    bool Start();
    void Stop();
    void Tick(float Dt);
    void Paint(ADhakaHud& Hud);
};
