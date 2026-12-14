#include "Stage.h"
#include "DhakaMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescriptionBuilder.h"
#include "MeshUVChannelInfo.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"

namespace
{
FVector Axis(Dhaka::V3 V)
{
    return FVector(V.Z, V.X, V.Y);
}
FColor ColorOf(Dhaka::Tint C)
{
    return FColor(C.R, C.G, C.B, C.A);
}
FVector2D UVOf(Dhaka::V2 P)
{
    return FVector2D(P.X, P.Y);
}
} // namespace

void FDhakaStage::SetBones()
{
    // Each row is one sample of 16 affine bone transforms in Unreal centimetres.
    Bones.Reset(UTexture2D::CreateTransient(48, 256, PF_A32B32G32R32F));
    auto& Bulk = Bones->GetPlatformData()->Mips[0].BulkData;
    auto* Dest = static_cast<FVector4f*>(Bulk.Lock(LOCK_READ_WRITE));
    for (size_t I = 0; I < Game.bones.size(); I += 4)
    {
        const auto* B = Game.bones.data() + I;
        *Dest++ = FVector4f{B[2].Z, B[0].Z, B[1].Z, 100 * B[3].Z};
        *Dest++ = FVector4f{B[2].X, B[0].X, B[1].X, 100 * B[3].X};
        *Dest++ = FVector4f{B[2].Y, B[0].Y, B[1].Y, 100 * B[3].Y};
    }
    Bulk.Unlock();
    Bones->Filter = TF_Nearest;
    Bones->SRGB = false;
    Bones->AddressX = TA_Clamp;
    Bones->AddressY = TA_Clamp;
    Bones->UpdateResource();
}

void FDhakaStage::ReadTexture(int32 Id)
{
    if (Images.Contains(Id))
        return;
    auto& Source = Game.images.at(Id);
    const int32 N = Source.side;
    UTexture2D* Texture = nullptr;
    if (!N)
    {
        TArray<uint8> Encoded;
        Encoded.Append(Source.bytes.data(), int32(Source.bytes.size()));
        Texture = FImageUtils::ImportBufferAsTexture2D(Encoded);
    }
    else
    {
        Texture = UTexture2D::CreateTransient(N, N, PF_R8G8B8A8);
        auto& Bulk = Texture->GetPlatformData()->Mips[0].BulkData;
        auto* Pixels = static_cast<uint8*>(Bulk.Lock(LOCK_READ_WRITE));
        for (int32 Y = 0; Y < N; ++Y)
            FMemory::Memcpy(Pixels + Y * N * 4, Source.bytes.data() + (N - Y - 1) * N * 4, N * 4);
        Bulk.Unlock();
        Texture->AddressX = TA_Clamp;
        Texture->AddressY = TA_Clamp;
        Texture->SRGB = true;
        Texture->UpdateResource();
    }
    if (!Texture)
        throw std::runtime_error("Invalid texture");
    Images.FindOrAdd(Id).Reset(Texture);
    Source.bytes.clear();
    Source.bytes.shrink_to_fit();
}

void FDhakaStage::ReadGeometry(int32 Id)
{
    const auto& Source = Game.meshes.at(Id);
    auto& M = Meshes.Add(Id);
    for (auto V : Source.verts)
        M.Points.Add(Axis(V) * 100);
    for (auto V : Source.normals)
        M.Normals.Add(Axis(V));
    for (auto C : Source.colors)
        M.Colors.Add(ColorOf(C));
    for (auto V : Source.uv)
        M.UV.Add(UVOf(V));
    for (auto V : Source.dye)
        M.Dye.Add(UVOf(V));
    M.Triangles.Append(Source.tris.data(), int32(Source.tris.size()));
    // Unreal flips backface lighting on two-sided materials. Match winding to
    // the supplied outward normals, including meshes with mixed authoring conventions.
    for (int32 I = 0; I < M.Triangles.Num(); I += 3)
    {
        int32 A = M.Triangles[I], B = M.Triangles[I + 1], C = M.Triangles[I + 2];
        auto Cross = FVector::CrossProduct(M.Points[B] - M.Points[A], M.Points[C] - M.Points[A]);
        if (FVector::DotProduct(Cross, M.Normals[A] + M.Normals[B] + M.Normals[C]) > 0)
            Swap(M.Triangles[I + 1], M.Triangles[I + 2]);
    }
    // UV1 holds the strip dimensions on roads and bone weights on people.
    for (auto V : Source.roadSize)
        M.AB.Add(UVOf(V));
    for (auto W : Source.weights)
    {
        // Leave half a unit between weights and the next bone ID for half-precision UVs.
        auto Pack = [](uint16 A) { return double(A >> 11) + double(A & 2047) / 4096.; };
        M.AB.Emplace(Pack(W[0]), Pack(W[1]));
        M.CD.Emplace(Pack(W[2]), Pack(W[3]));
    }
    if (Id == 26)
    {
        M.UV.Reset();
        for (auto V : M.Points)
            M.UV.Emplace(.5 + V.Y / 200, .5 + V.X / 200);
    }
    if (Dhaka::streetModel(Id) > 22)
        return;
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    FMeshDescriptionBuilder Builder;
    Builder.SetMeshDescription(&Description);
    Builder.SetNumUVLayers(1);
    auto Group = Builder.AppendPolygonGroup(TEXT("Surface"));
    TArray<FVertexInstanceID> Instances;
    for (int32 I = 0; I < M.Points.Num(); ++I)
    {
        auto Instance = Builder.AppendInstance(Builder.AppendVertex(M.Points[I]));
        Instances.Add(Instance);
        const auto Normal = M.Normals[I];
        FVector Tangent, Binormal;
        Normal.FindBestAxisVectors(Tangent, Binormal);
        Builder.SetInstanceTangentSpace(Instance, Normal, Tangent, 1);
        Builder.SetInstanceUV(Instance, M.UV.IsEmpty() ? FVector2D::ZeroVector : M.UV[I]);
        auto C = M.Colors[I];
        auto Linear = FLinearColor::FromSRGBColor(C);
        Builder.SetInstanceColor(Instance, FVector4f(Linear.R, Linear.G, Linear.B, Linear.A));
    }
    for (int32 I = 0; I < M.Triangles.Num(); I += 3)
        Builder.AppendTriangle(Instances[M.Triangles[I]], Instances[M.Triangles[I + 1]],
                               Instances[M.Triangles[I + 2]], Group);
    auto* Mesh = NewObject<UStaticMesh>(WorldRoot);
    // The fast runtime builder skips the editor pass that supplies UV density.
    // Use one facade atlas per mesh extent, in Unreal centimetres.
    auto& Slot = Mesh->GetStaticMaterials().Emplace_GetRef(Surface.Get(), TEXT("Surface"));
    Slot.UVChannelData = FMeshUVChannelInfo(100.f * FMath::Max3(Source.size.X, Source.size.Y, Source.size.Z));
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild = true;
    Params.bCommitMeshDescription = false;
    Params.bMarkPackageDirty = false;
    if (!Mesh->BuildFromMeshDescriptions({&Description}, Params))
        return;
    M.Instances = NewObject<UInstancedStaticMeshComponent>(WorldRoot);
    M.Instances->SetMobility(EComponentMobility::Movable);
    M.Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M.Instances->SetCanEverAffectNavigation(false);
    M.Instances->SetStaticMesh(Mesh);
    M.Instances->RegisterComponent();
}

void FDhakaStage::DrawInstance(const Dhaka::Draw& D)
{
    if (!Meshes.Contains(D.Id))
        ReadGeometry(D.Id);
    auto& M = Meshes.FindChecked(D.Id);
    const auto Forward = Axis(D.Z), Right = Axis(D.X), Up = Axis(D.Y);
    const FVector Scale(Forward.Size(), Right.Size(), Up.Size());
    const FTransform Transform(FRotationMatrix::MakeFromXZ(Forward, Up).ToQuat(), Axis(D.Origin) * 100, Scale);
    const int32 Model = Dhaka::streetModel(D.Id);
    const bool Outdoor = (Model >= 1 && Model <= 20) || (D.Ground && D.Texture == -2);
    // Exterior variants share a model-specific finish even without an atlas.
    const int32 Key = Outdoor ? 1000 + Model : D.pose >= 0 ? -10 : D.Texture;
    const bool IsRoad = D.Id >= 1000;
    if (!IsRoad && !Materials.Contains(Key))
    {
        auto* Parent = Outdoor ? Exterior.Get() : D.pose >= 0 ? Skin.Get() : Surface.Get();
        auto* Material = UMaterialInstanceDynamic::Create(Parent, WorldRoot);
        if (D.pose >= 0)
            Material->SetTextureParameterValue(TEXT("Bones"), Bones.Get());
        else
        {
            Material->SetScalarParameterValue(TEXT("Night"), Night);
            if (Outdoor)
                Material->SetScalarParameterValue(TEXT("Model"), float(Model));
            if (D.Texture)
            {
                ReadTexture(D.Texture);
                Material->SetTextureParameterValue(TEXT("Paint"), Images.FindChecked(D.Texture).Get());
            }
        }
        Materials.Add(Key, TStrongObjectPtr<UMaterialInterface>(Material));
    }
    auto* Material = IsRoad ? Road.Get() : Materials.FindChecked(Key).Get();
    if (M.Instances)
    {
        if (M.Transforms.IsEmpty())
            M.Instances->SetMaterial(0, Material);
        M.Transforms.Add(Transform);
        return;
    }
    const bool Fresh = M.Drawn == M.Pool.Num();
    if (Fresh)
    {
        auto* Part = NewObject<UProceduralMeshComponent>(WorldRoot);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(!D.Ground && D.Id < 1000);
        if (D.pose >= 0)
            Part->SetBoundsScale(3);
        Part->RegisterComponent();
        M.Pool.Add(Part);
        M.Dyes.Add(0);
    }
    int32 Slot = M.Drawn++;
    auto* Part = M.Pool[Slot];
    Part->SetVisibility(true);
    Part->SetWorldTransform(Transform);
    Part->SetMaterial(0, Material);
    if (D.pose >= 0)
        Part->SetCustomPrimitiveDataFloat(0, D.pose);
    uint64 DyeKey = (uint64(ColorOf(D.Cloth).ToPackedRGBA()) << 32) | ColorOf(D.Trim).ToPackedRGBA();
    if (!Fresh && DyeKey == M.Dyes[Slot])
        return;
    M.Dyes[Slot] = DyeKey;
    TArray<FColor> Colors;
    if (!M.Dye.IsEmpty() && D.Cloth.A)
    {
        Colors = M.Colors;
        for (int32 I = 0; I < Colors.Num(); I++)
        {
            if (M.Dye[I].X > .5)
                Colors[I] = ColorOf(D.Cloth);
            if (M.Dye[I].Y > .5)
                Colors[I] = ColorOf(D.Trim);
            Colors[I].A = M.Colors[I].A;
        }
    }
    Part->CreateMeshSection(0, M.Points, M.Triangles, M.Normals, M.UV, M.AB, M.CD, TArray<FVector2D>(),
                            Colors.IsEmpty() ? M.Colors : Colors, TArray<FProcMeshTangent>(), false);
}

void FDhakaStage::ReflectWater()
{
    if (Game.inside || Game.zoom > 28)
        return;
    auto* Terrain = CastChecked<UMaterialInstanceDynamic>(Materials.FindChecked(1026).Get());
    Terrain->SetScalarParameterValue(TEXT("FlowTime"), Game.seconds);
    const bool Visible = Game.waterInView();
    Terrain->SetScalarParameterValue(TEXT("MirrorEnabled"), Visible ? 1.f : 0.f);
    if (!Visible)
        return;
    if (!Reflection)
    {
        Reflection = NewObject<USceneCaptureComponent2D>(WorldRoot);
        Reflection->bCaptureEveryFrame = false;
        Reflection->bCaptureOnMovement = false;
        Reflection->CaptureSource = SCS_SceneColorHDRNoAlpha;
        Reflection->ShowFlags.SetDynamicShadows(false);
        Reflection->ShowFlags.SetScreenSpaceReflections(false);
        Reflection->ShowFlags.SetAmbientOcclusion(false);
        Reflection->ShowFlags.SetAntiAliasing(false);
        Reflection->MaxViewDistanceOverride = 4800;
        auto* Target = NewObject<UTextureRenderTarget2D>(Reflection);
        Target->InitCustomFormat(512, 320, PF_FloatRGBA, true);
        Reflection->TextureTarget = Target;
        // The single terrain plane covers both banks and water. Excluding it
        // keeps the reflected view unobstructed and avoids sampling itself.
        Reflection->HideComponent(Meshes.FindChecked(26).Pool[0]);
        Reflection->RegisterComponent();
        Terrain->SetTextureParameterValue(TEXT("MirrorMap"), Target);
    }
    // Match the main projection, reflecting the eye and pitch across the
    // horizontal water plane. The shader reverses the viewport's vertical UV.
    auto* Target = Reflection->TextureTarget.Get();
    int32 Height = FMath::Clamp(FMath::RoundToInt(512.f * Input.Height / Input.Width), 1, 1024);
    auto Eye = Camera->GetActorLocation();
    auto Angle = Camera->GetActorRotation();
    Eye.Z = 200 * Dhaka::TerrainHeight - Eye.Z;
    Angle.Pitch *= -1;
    const float Fov = Camera->GetCameraComponent()->FieldOfView;
    // Ripples still move every frame. Only reuse an image if the projection
    // is unchanged, so the opposite bank stays registered while walking.
    if (Game.seconds - LastReflectionTime < 1.f / 24 && Target->SizeY == Height &&
        Reflection->GetComponentLocation().Equals(Eye, .001) &&
        Reflection->GetComponentRotation().Equals(Angle, .001) && Fov == Reflection->FOVAngle)
        return;
    if (Target->SizeY != Height)
        Target->ResizeTarget(512, Height);
    LastReflectionTime = Game.seconds;
    Reflection->SetWorldLocationAndRotation(Eye, Angle);
    Reflection->FOVAngle = Fov;
    Reflection->CaptureScene();
}

void FDhakaStage::Consume()
{
    SetCamera(Game.camera);
    ReadLights();
    for (int32 Id : Game.release)
    {
        if (auto* M = Meshes.Find(Id))
            for (auto* Part : M->Pool)
                Part->DestroyComponent();
        Meshes.Remove(Id);
    }
    for (auto& Pair : Meshes)
    {
        Pair.Value.Drawn = 0;
        Pair.Value.Transforms.Reset();
    }
    for (const auto& D : Game.draws)
        DrawInstance(D);
    for (auto& Pair : Meshes)
    {
        auto& M = Pair.Value;
        for (int32 I = M.Drawn; I < M.Pool.Num(); I++)
            M.Pool[I]->SetVisibility(false);
        if (!M.Instances)
            continue;
        if (M.Transforms.Num() != M.Previous.Num())
        {
            M.Instances->ClearInstances();
            if (!M.Transforms.IsEmpty())
                M.Instances->AddInstances(M.Transforms, false, false, false);
        }
        else
        {
            bool Changed = false;
            for (int32 I = 0; I < M.Transforms.Num(); I++)
                if (!M.Transforms[I].Equals(M.Previous[I]))
                {
                    Changed = true;
                    break;
                }
            if (!Changed)
                continue;
            M.Instances->BatchUpdateInstancesTransforms(0, M.Transforms, false, true, true);
        }
        Swap(M.Previous, M.Transforms);
    }
    ReflectWater();
    Labels.Reset();
    for (const auto& D : Game.labels)
    {
        if (D.Texture)
            ReadTexture(D.Texture);
        auto& L = Labels.AddDefaulted_GetRef();
        L.Item = D;
        L.Text = UTF8_TO_TCHAR(D.caption.c_str());
    }
    for (const auto& Cue : Game.cues)
        Play(Cue);
    Game.cues.clear();
    if (Game.quit)
        UKismetSystemLibrary::QuitGame(&Owner, &Owner, EQuitPreference::Quit, false);
}
