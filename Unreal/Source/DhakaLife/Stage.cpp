#include "Stage.h"
#include "Algo/Count.h"
#include "VehicleArt.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "CastPortrait.h"
#include "Apartment.h"
#include "StreetContact.h"
#include "StreetDetail.h"
#include "RoadEdges.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RHITypes.h"
#include "RoomLayout.h"
#include "Serving.h"
#include "Food.h"
#include "Components/SkeletalMeshComponent.h"
#include "DhakaMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescriptionBuilder.h"
#include "MeshUVChannelInfo.h"
#include "ProceduralMeshComponent.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"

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

void FDhakaStage::ReadTexture(int32 Id)
{
    if (GeneratedCast && (Id == -3 || Id == -4))
    {
        const int Member = -3 - Id;
        const auto& Home = Game.household;
        const auto& Look = Home.looks[Member];
        const FPortraitKey Key{Look.design, Look.hair, Look.dye, Home.outfit[Member]};
        if (Key != Portraits[Member] || !Images.Contains(Id))
        {
            Dhaka::Tint Fabric{}, Edge{};
            Game.scene.wardrobeColours(Member, Fabric, Edge);
            Game.city.images.at(Id) = Dhaka::Cast::portrait(Member, Look, Fabric, Edge);
            Images.Remove(Id);
            Portraits[Member] = Key;
        }
    }
    if (Images.Contains(Id))
        return;
    auto& Source = Game.city.images.at(Id);
    const int32 N = Source.side;
    UTexture2D* Texture = nullptr;
    if (!N)
    {
        FImage Image;
        if (!FImageUtils::DecompressImage(Source.bytes.data(), Source.bytes.size(), Image))
            throw std::runtime_error("Cannot decode texture");
        Texture = FImageUtils::CreateTexture2DFromImage(Image);
        if (Id >= 1 && Id <= 16)
        {
            // Sample the illuminated fascia once at import, in linear light.
            // Old Dhaka packs two signs into a narrower band (Exterior.ush).
            FLinearColor Sum = FLinearColor::Black;
            const float Top = Id <= 4 ? .068f : .097f;
            const float Height = Id <= 4 ? .067f : .15f;
            for (int32 Y = 0; Y < 8; ++Y)
                for (int32 X = 0; X < 32; ++X)
                    Sum += Image.GetOnePixelLinear(int32(Image.SizeX * ((X + .5f) / 32)),
                                                  int32(Image.SizeY * (Top + (Y + .5f) * Height / 8)));
            const float Peak = FMath::Max3(Sum.R, Sum.G, Sum.B);
            if (Peak > 0)
                SignColours.Add(Id, FLinearColor(Sum.R / Peak, Sum.G / Peak, Sum.B / Peak));

            // Average the masonry below the sign, avoiding the central
            // doorway. Bright painted surfaces return more light than glass.
            FLinearColor Wall = FLinearColor::Black;
            for (int32 Y = 0; Y < 12; ++Y)
                for (int32 X = 0; X < 24; ++X)
                {
                    const float U = (X + .5f) / 36 + (X >= 12 ? 1.f / 3 : 0.f);
                    Wall += Image.GetOnePixelLinear(int32(Image.SizeX * U),
                                                    int32(Image.SizeY * (.26f + (Y + .5f) * .055f)));
                }
            WallColours.Add(Id, Wall / (24.f * 12));
        }
    }
    else
    {
        Texture = UTexture2D::CreateTransient(N, N, PF_R8G8B8A8);
        auto& Bulk = Texture->GetPlatformData()->Mips[0].BulkData;
        auto* Pixels = static_cast<uint8*>(Bulk.Lock(LOCK_READ_WRITE));
        for (int32 Y = 0; Y < N; ++Y)
        {
            auto* Row = Pixels + Y * N * 4;
            if (Id == -2)
                Dhaka::terrainRow(Row, Game.city.water.data(), N, Y);
            else
                FMemory::Memcpy(Row, Source.bytes.data() + (N - Y - 1) * N * 4, N * 4);
        }
        Bulk.Unlock();
#if !WITH_EDITOR
        // The 4096² terrain map is uploaded once and never streamed or edited.
        // Let the upload take ownership of its 64 MiB buffer. The simulation
        // samples its own single-channel water mask.
        if (Id == -2)
            Bulk.SetBulkDataFlags(BULKDATA_AlwaysAllowDiscard);
#endif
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
    CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaReadGeometry);
    auto& Source = Game.city.meshes.at(Id);
    auto& M = Meshes.Add(Id);
    M.Points.Reserve(Source.verts.size());
    M.Normals.Reserve(Source.normals.size());
    M.Colors.Reserve(Source.colors.size());
    M.UV.Reserve(Source.uv.size());
    M.AB.Reserve(Source.roadSize.size());
    for (auto V : Source.verts)
        M.Points.Add(Axis(V) * 100);
    for (auto V : Source.normals)
        M.Normals.Add(Axis(V));
    // The retail shells carry task tubes under the fascia. Give them the
    // same closing fade as the display bulbs, away from the street lamps.
    const int32 StreetModel = Dhaka::streetModel(Id);
    const bool Display = (StreetModel >= 1 && StreetModel <= 7) ||
                         (Id >= Dhaka::HistoricCore::Tray && Id <= Dhaka::HistoricCore::Rack) ||
                         (Id >= Dhaka::FirstShopWindow && Id <= Dhaka::LastCounter);
    for (auto C : Source.colors)
    {
        if (Display && !C.A)
            C.A = 203;
        M.Colors.Add(ColorOf(C));
    }
    for (auto V : Source.uv)
        M.UV.Add(UVOf(V));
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
    // UV1 holds the strip dimensions on roads.
    for (auto V : Source.roadSize)
        M.AB.Add(UVOf(V));
    // The indoor camera sweeps the fitted walls and cupboards on every frame,
    // including return visits long after the rendering buffers were uploaded.
    // Evicted road tiles regenerate from street profiles.
    Dhaka::Mesh Bounds;
    Bounds.size = Source.size;
    Bounds.pivot = Source.pivot;
    if (Dhaka::RoomLayout::shell(Id))
    {
        Bounds.verts = std::move(Source.verts);
        Bounds.tris = std::move(Source.tris);
    }
    Source = std::move(Bounds);
    if (Id == 26)
    {
        M.UV.Reset();
        for (auto V : M.Points)
            M.UV.Emplace(.5 + V.Y / 200, .5 + V.X / 200);
    }
    // Tag only motor vehicle lenses for M_Dhaka, including distant bodies.
    // Other white lights (e.g. apartment lamps) also use alpha zero.
    const int32 Vehicle = Id >= 600 ? Id - 600 : Id;
    if (Vehicle >= 30 && Vehicle <= Dhaka::TrafficMotorcycle)
    {
        FBox Lenses(ForceInit);
        for (int32 I = 0; I < M.Colors.Num(); ++I)
        {
            auto& Tint = M.Colors[I];
            if (Tint.A == 0 && Tint.B > 160 && M.Points[I].X > 0)
            {
                Tint.A = 1;
                Lenses += M.Points[I];
            }
        }
        if (Lenses.IsValid)
            M.Headlamp = FVector(Lenses.Max.X + 1, 0, Lenses.GetCenter().Z);
    }
    // Batch traffic bodies, rolling axles, occupants and lamps as well as street furniture.
    if (!Dhaka::VehicleArt::accessory(Id) && !Dhaka::groundCover(Id) && !Dhaka::buildingModule(Id) && !Dhaka::streetAddition(Id) && Dhaka::streetModel(Id) > 23 && (Id < 30 || Id > 49) &&
        (Id < 621 || Id > Dhaka::SedanRightWheel) && (Id < 900 || Id > 908) && (Id < 991 || Id > 998) &&
        (Id < Dhaka::RoomLayout::Chair || Id > Dhaka::RoomLayout::TeaTable) &&
        (Id < Dhaka::Food::First || Id > Dhaka::Food::Last) &&
        (Id < Dhaka::Condenser || Id > Dhaka::FoodBox))
        return;
    FMeshDescription Description;
    FStaticMeshAttributes Attributes(Description);
    Attributes.Register();
    FMeshDescriptionBuilder Builder;
    Builder.SetMeshDescription(&Description);
    Builder.SetNumUVLayers(1);
    auto Group = Builder.AppendPolygonGroup(TEXT("Surface"));
    // Preserve the single opaque draw for distant traffic. Nearby glass is
    // a separate section sharing the same transform, suspension and wheels.
    const bool Glazed = ((Id >= 630 && Id <= 642) || Id == 907 || Id == 908) &&
        M.Colors.ContainsByPredicate([](FColor C) { return C.A == 201; });
    auto GlassGroup = Glazed ? Builder.AppendPolygonGroup(TEXT("Glazing")) : Group;
    TArray<FVertexInstanceID> Instances;
    Instances.Reserve(M.Points.Num());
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
                               Instances[M.Triangles[I + 2]], M.Colors[M.Triangles[I]].A == 201 ? GlassGroup : Group);
    auto* Mesh = NewObject<UStaticMesh>(WorldRoot);
    // The fast runtime builder skips the editor pass that supplies UV density.
    // Use one facade atlas per mesh extent, in Unreal centimetres.
    auto& Slot = Mesh->GetStaticMaterials().Emplace_GetRef(Surface.Get(), TEXT("Surface"));
    Slot.UVChannelData = FMeshUVChannelInfo(100.f * FMath::Max3(Source.size.X, Source.size.Y, Source.size.Z));
    if (Glazed)
    {
        auto& Pane = Mesh->GetStaticMaterials().Emplace_GetRef(Materials.FindChecked(-11).Get(), TEXT("Glazing"));
        Pane.UVChannelData = FMeshUVChannelInfo(100.f);
    }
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
    // Exterior.py bends only trees and awnings. Rigid facade modules
    // share that material but never need its wind deformation.
    const int32 Model = Dhaka::streetModel(Id);
    if (Dhaka::buildingModule(Id) || Dhaka::streetAddition(Id) ||
        (Model >= 8 && Model <= 16) || Model == 20)
        M.Instances->SetEvaluateWorldPositionOffset(false);
    M.Instances->SetStaticMesh(Mesh);
    M.Instances->RegisterComponent();
    M.DiscardBuffers();
}

// Spread the first street's runtime mesh builds over the walk downstairs.
// A shortcut outside can still use the regular on-demand load for any missing part.
void FDhakaStage::PrepareStreet(bool Loading)
{
    using namespace Dhaka;
    // Spread collision cooks across the approach to a block boundary.
    // Only warm a single missing owner. Consume hides it immediately and
    // the regular street cache handles eviction if the driver turns away.
    const V2 Position = Game.avatar.center;
    const V2 Travel = Position - PreviousStreetPosition;
    PreviousStreetPosition = Position;
    if (!Loading && Game.avatar.driving && !Game.avatar.previewing && !Game.scene.camera.Ortho &&
        Travel.length() > .0001f && Travel.length() < 1.f)
    {
        if (Block* Tile = nextRoadTile(Game.city.blocks, Position, Travel, Game.avatar.zoom))
        {
            CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaWarmRoad);
            Game.city.roadMesh(*Tile);
            Tile->lastDraw = Game.city.roadFrame - 1;
            Game.scene.cachedRoads.push_back(Tile);
            DrawInstance({Tile->road, 0, 1, {}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}});
        }
        return;
    }
    if (!Loading && (!Game.avatar.inside || !Game.household.solo() || Game.menus.panel != Panel::None))
        return;
    if (!StreetQueued)
    {
        const auto& CityData = Game.city;
        auto Queue = [&](int32 Id)
        {
            if (CityData.images.count(Id))
                StreetTextures.AddUnique(Id);
            if (CityData.meshes.count(Id))
                StreetMeshes.AddUnique(Id);
        };
        if (Loading)
        {
            // Building the shared meshes while the apartment is visible
            // can grow the Mac Metal heap by 512 MiB in one frame. Upload
            // these once during world loading, before the player can move.
            for (int32 Id = 1; Id <= 20; ++Id)
                if (CityData.images.count(Id))
                    StreetTextures.AddUnique(Id);
            StreetTextures.Add(-2);
            // A counter can introduce several detailed dishes in one frame.
            // Build their shared meshes before gameplay, including drinks
            // that first appear when the player sits down.
            for (int32 Id = Food::First; Id <= Food::Last; ++Id)
                Queue(Id);
            // Shared vehicles, trees, street furniture and shop fittings.
            for (const auto& Entry : CityData.meshes)
            {
                const int32 Id = Entry.first;
                if ((Id >= 30 && Id <= 49) || (Id >= 903 && Id <= GroceryBag) || (Id >= 621 && Id <= Dhaka::SedanRightWheel) ||
                    treeVariant(Id) || groundCover(Id) || (Id >= 717 && Id <= 720) || (Id >= 817 && Id <= 820) ||
                    streetAddition(Id) || (Id >= Condenser && Id <= ReverseLamp) || Id == SetbackSlab)
                    Queue(Id);
            }
        }
        else
        {
            StreetQueued = true;
            // Both queues pop from the end. Give the street priority over the
            // shared cafe props that would otherwise load together on entry.
            for (int32 Id : {RoomLayout::Chair, RoomLayout::Cup, RoomLayout::Teapot, RoomLayout::Succulent,
                             RoomLayout::Planter, RoomLayout::Foliage, RoomLayout::Jug, RoomLayout::CeramicVase,
                             RoomLayout::TeaTable})
                Queue(Id);
            const auto Home = Game.household.profile.entrance;
            std::vector<int> Fittings;
            const int32 X = FMath::FloorToInt(Home.X / 16), Y = FMath::FloorToInt(Home.Y / 16);
            for (int32 I = X - 2; I <= X + 2; ++I)
                for (int32 J = Y - 2; J <= Y + 2; ++J)
                {
                    auto BlockIt = CityData.blocks.find({I, J});
                    if (BlockIt == CityData.blocks.end())
                        continue;
                    for (auto* Tile : BlockIt->second.roadOwners)
                        StreetRoads.AddUnique(Tile);
                    for (int32 Index : BlockIt->second.sites)
                    {
                        prepareStreetFittings(Game.scene, Index, Fittings);
                        int32 Id = CityData.sites[Index].model;
                        if (Id > 22)
                            continue;
                        Queue(Id);
                        if (Id > 16)
                            continue;
                        auto Plan = CityData.buildings[Index];
                        if (auto Gate = CityData.apartmentGates.find(Index); Gate != CityData.apartmentGates.end())
                        {
                            Queue(Gate->second);
                            Queue(BalconyCage);
                            Queue(BalconyCloth);
                        }
                        Queue(700 + Id);
                        Queue(800 + Id);
                        for (int32 Level = 0; Level < 3; ++Level)
                        {
                            Queue(Plan.row(Level));
                            if (int32 Detail = Plan.roofDetail(Level))
                            {
                                Queue(Detail);
                                for (int32 Floor = 1; Floor < Plan.floors && Floor < 3; ++Floor)
                                    Queue(Plan.row(Level, Floor));
                            }
                        }
                        Queue(Plan.roof());
                        Queue(Plan.roof() + 10);
                    }
                }
            Queue(26);
            for (int32 Id : Fittings)
                Queue(Id);
        }
    }
    // Texture decoding and mesh creation each finish atomically on the game thread.
    const double Deadline = Loading ? TNumericLimits<double>::Max() : FPlatformTime::Seconds() + .0015;
    while (!StreetTextures.IsEmpty() && FPlatformTime::Seconds() < Deadline)
        ReadTexture(StreetTextures.Pop(EAllowShrinking::No));
    while (!StreetMeshes.IsEmpty() && FPlatformTime::Seconds() < Deadline)
    {
        const int32 Id = StreetMeshes.Pop(EAllowShrinking::No);
        if (!Meshes.Contains(Id))
            ReadGeometry(Id);
    }
    // Cook the collision of nearby road tiles in the same cache used by
    // Scene::street. Consume hides unused sections before the frame is sent.
    while (!StreetRoads.IsEmpty() && FPlatformTime::Seconds() < Deadline)
    {
        auto* Tile = StreetRoads.Pop(EAllowShrinking::No);
        if (Tile->road)
            continue;
        Game.city.roadMesh(*Tile);
        Game.scene.cachedRoads.push_back(Tile);
        DrawInstance({Tile->road, 0, 1, {}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}});
    }
    if (!Loading)
        PrepareCrowd(Deadline);
}

void FDhakaStage::DrawInstance(const Dhaka::Draw& D)
{
    const auto Forward = Axis(D.Z), Right = Axis(D.X), Up = Axis(D.Y);
    const FVector Scale(Forward.Size(), Right.Size(), Up.Size());
    FTransform Transform(FRotationMatrix::MakeFromXZ(Forward, Up).ToQuat(), Axis(D.Origin) * 100, Scale);
    if (D.character)
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaDrawPerson);
        DrawPerson(D, Transform);
        if (StreetPass == 44 && SmokeFrame <= 4 * BuildingFrames && D.actorKey.first == Dhaka::Role::Shop &&
            D.actorKey.second / 2 == Game.city.guideDoor({LunchDistrict, false}).id)
        {
            const auto& Motion = Game.scene.animations.at(D.actorKey);
            const auto* Mesh = People.at(D.actorKey).Mesh;
            const FVector Left = Mesh->GetSocketLocation(TEXT("foot_l")), RightFoot = Mesh->GetSocketLocation(TEXT("foot_r"));
            UE_LOG(LogTemp, Display, TEXT("G44 feet %d %d %.3f %d %d %d %.5f %.5f %.5f %.5f %.5f %.5f %.5f"),
                   SmokeFrame, D.actorKey.second % 2, Dhaka::handoffBeat(Game.scene.seconds, D.actorKey.second / 2),
                   int(Motion.clip), int(Motion.footing.feet[0].airborne), int(Motion.footing.feet[1].airborne),
                   Scale.Z, Left.X, Left.Y, Left.Z, RightFoot.X, RightFoot.Y, RightFoot.Z);
        }
        return;
    }
    if (D.actorKey.first == Dhaka::Role::Shop && (D.Id == Dhaka::RoomLayout::Cup || D.Id == Dhaka::FoodBox))
    {
        using namespace Dhaka::Serving;
        const int Site = D.actorKey.second / 2;
        const float Beat = Dhaka::handoffBeat(Game.scene.seconds, Site);
        // Both wrists have a fixed grip on opposite halves of the serving.
        // Transfer ownership only while the two socket offsets coincide.
        const auto Seller = People.at(D.actorKey).Mesh->GetSocketTransform(TEXT("hand_r"));
        const auto Buyer = People.at({Dhaka::Role::Shop, D.actorKey.second + 1}).Mesh->GetSocketTransform(TEXT("hand_r"));
        const FVector Grip = FVector(Side, -Thickness, -Palm) * 100;
        const FVector Offer = Seller.TransformPosition(Grip), Take = Buyer.TransformPosition(Grip);
        const bool Tea = AnimationPreview && Replay.leg == Dhaka::StreetReplay::Handoff &&
                         Replay.elapsed > 0 && !AnimationFrame && D.Id == Dhaka::RoomLayout::Cup &&
                         Site == Game.city.guideDoor({Game.city.home, true}).id;
        const bool Lunch = StreetPass == 44 && SmokeFrame <= 4 * BuildingFrames &&
                           D.Id == Dhaka::FoodBox && Site == Game.city.guideDoor({LunchDistrict, false}).id;
        if ((Tea || Lunch) && Beat >= Meet && Beat <= Release)
        {
            const FVector Centre = Transform.GetLocation();
            const double Miss = FMath::Max(FVector::Dist(Offer, Centre) / Seller.GetScale3D().Z,
                                           FVector::Dist(Take, Centre) / Buyer.GetScale3D().Z);
            const double Level = FMath::Min(-Seller.GetUnitAxis(EAxis::Y).Z, -Buyer.GetUnitAxis(EAxis::Y).Z);
            UE_LOG(LogTemp, Display, TEXT("Dhaka %s: beat %.3f, miss %.3f cm, up %.4f"),
                   Lunch ? TEXT("parcel") : TEXT("saucer"), Beat, Miss, Level);
            if (!(Miss < .5 && Level > .999))
                UE_LOG(LogTemp, Error, TEXT("Dhaka serving contact check failed"));
        }
        const FVector Centre = FMath::Lerp(Offer, Take, FMath::SmoothStep(Meet, Release, Beat));
        Transform.SetTranslation(Centre);
        if (D.Id == Dhaka::RoomLayout::Cup)
        {
            // TeaCup has a 7.4 cm rim. Project the same world-space disc
            // onto both palms, following the actual socket through transfer.
            const FLinearColor Disc(Centre.X, Centre.Y, Centre.Z, 7.4f * Scale.Z);
            for (int Offset : {0, 1})
            {
                auto& Person = People.at({Dhaka::Role::Shop, D.actorKey.second + Offset});
                Person.Material->SetVectorParameterValue(TEXT("Saucer"), Disc);
                Person.Saucer = true;
            }
        }
    }
    if (D.Id == Dhaka::Satchel || D.Id == Dhaka::Lanyard || D.Id == Dhaka::GuardCap)
    {
        auto* Wearer = People.at(D.actorKey).Mesh;
        Transform = Wearer->GetSocketTransform(D.Id == Dhaka::GuardCap ? TEXT("head") : TEXT("spine"));
    }
    if (D.Id == Dhaka::TeaGlass || D.Id == Dhaka::CricketBat)
    {
        auto* Holder = People.at(D.actorKey).Mesh;
        const auto Wrist = Holder->GetSocketLocation(TEXT("hand_r"));
        const FVector Grip = D.Id == Dhaka::TeaGlass ? FVector(-8, -2, -5) : FVector(-6, 0, 0);
        Transform.SetTranslation(Wrist + Holder->GetComponentTransform().TransformVector(Grip));
    }
    if (D.Id == 27)
    {
        auto* Reader = People.at(D.actorKey).Mesh;
        auto Hands = (Reader->GetSocketLocation(TEXT("hand_l")) + Reader->GetSocketLocation(TEXT("hand_r"))) * .5;
        Transform.SetTranslation(Hands + Reader->GetComponentTransform().TransformVector(FVector(-9, 0, 9.5)));
    }
    if (D.Id == 28 || D.Id == 29 || D.Id == Dhaka::GroceryBag)
    {
        auto* Carrier = People.at(D.actorKey).Mesh;
        const bool Phone = D.Id == 29;
        auto Hand = Carrier->GetSocketLocation(Phone ? TEXT("hand_r") : TEXT("hand_l"));
        const auto& Motion = Game.scene.animations.at(D.actorKey);
        double Swing = Motion.clip == Dhaka::Clip::Walk ? .24 * FMath::Sin(2 * UE_DOUBLE_PI * Motion.phase) : 0;
        Transform.SetTranslation(Hand + Transform.TransformVector(Phone ? FVector(-4, -2, 3) : FVector(0, 0, -6)));
        Transform.SetRotation(Transform.GetRotation() * FQuat(FVector::RightVector, Phone ? -.4 : Swing));
        if (StreetPass == 44 && SmokeFrame <= 4 * BuildingFrames && D.Id == Dhaka::GroceryBag &&
            D.actorKey == Dhaka::ActorKey(Dhaka::Role::Shop, 2 * Game.city.guideDoor({LunchDistrict, false}).id + 1))
        {
            const auto Grip = Hand + Carrier->GetComponentTransform().TransformVector(FVector(0, 0, -6));
            UE_LOG(LogTemp, Display, TEXT("G44 bag %d %.4f"), SmokeFrame,
                   FVector::Dist(Grip, Transform.GetLocation()) / Scale.Z);
        }
    }
    if (D.Id >= 903 && D.Id <= 906)
    {
        auto* Carrier = People.at(D.actorKey).Mesh;
        const auto Hand = Carrier->GetSocketLocation(TEXT("hand_r"));
        const auto Wind = WindParameters();
        const auto AwayFromFace = (Hand - Carrier->GetSocketLocation(TEXT("head"))).GetSafeNormal2D();
        const auto Upright = FVector(Wind.R * .16f, Wind.G * .16f, 1) + .27f * AwayFromFace;
        const float Open = FMath::SmoothStep(.10f, .27f, Game.sim.weather.rain);
        // Keep the grip at the wrist. Tip the player's canopy away from
        // the shoulder lens, lifting its near edge out of the sightline.
        const float Side = D.actorKey.first == Dhaka::Role::Player ? Game.avatar.shoulderOffset : 0;
        const FVector Tilt = Camera->GetActorRightVector() * (-.34f * Side);
        Transform.SetTranslation(Hand + Carrier->GetComponentTransform().TransformVector(FVector(-5, 0, -9)));
        Transform.SetRotation(FRotationMatrix::MakeFromZ(Upright + Tilt).ToQuat());
        const double SizeFactor = Carrier->GetComponentScale().Z / .195;
        double Spread = Open;
        if (Game.avatar.onFoot())
        {
            // Use the wrist pose for both passing umbrellas and our own
            // canopy when the shoulder tucks against a wall.
            const FVector Crown = Transform.TransformPositionNoScale(FVector(0, 0, 20 * SizeFactor));
            const FVector Offset = Crown - Camera->GetActorLocation();
            const double Depth = FVector::DotProduct(Offset, Camera->GetActorForwardVector());
            // Fold the canopy smoothly while it crosses the near plane.
            // Keep the shaft seated in the hand and distant umbrellas open.
            const double Reach = D.actorKey.first == Dhaka::Role::Player ? 24. : 39.;
            const double Radius = 19 * SizeFactor;
            if (Depth < Reach && Offset.SizeSquared() < FMath::Square(Reach + Radius))
            {
                const double Clearance = FMath::Max(Depth, Offset.Size() - Radius);
                Spread *= FMath::SmoothStep(10., Reach, Clearance);
                if (Spread < .01)
                    return;
            }
        }
        Transform.SetScale3D(FVector(Spread, Spread, .69) * SizeFactor);
    }
    if (!Meshes.Contains(D.Id))
        ReadGeometry(D.Id);
    auto& M = Meshes.FindChecked(D.Id);
    // One finish per instanced mesh. Resolve its shared atlas and material
    // once per batch, even for long rows of floors or trees.
    if (M.Instances && !M.Transforms.IsEmpty())
    {
        M.Transforms.Add(Transform);
        return;
    }
    const int32 Model = Dhaka::groundCover(D.Id) ? 17 :
        (Dhaka::streetAddition(D.Id) || Dhaka::buildingModule(D.Id)) ? Dhaka::Frontage : Dhaka::streetModel(D.Id);
    const bool Outdoor = Model == Dhaka::Frontage || (Model >= 1 && Model <= 20) || (D.Ground && D.Texture == -2);
    // Exterior variants share a model-specific finish even without an atlas.
    const bool VehicleFinish = Dhaka::VehicleArt::accessory(D.Id) || D.Id == 21 || D.Id == 23 || D.Id == 49 || D.Id == 907 || D.Id == 908 ||
        (D.Id >= 30 && D.Id <= 46) ||
        (D.Id >= 621 && D.Id <= Dhaka::CycleRiverDistant) || (D.Id >= 630 && D.Id <= 643) || (D.Id >= 650 && D.Id <= Dhaka::SedanRightWheel);
    const int32 Key = Outdoor ? 1000 + Model : VehicleFinish ? 3000 + D.Texture : D.Texture;
    const bool IsRoad = D.Id >= 1000;
    if (!IsRoad && !Materials.Contains(Key))
    {
        auto* Parent = Outdoor ? Exterior.Get() : Surface.Get();
        auto* Material = UMaterialInstanceDynamic::Create(Parent, WorldRoot);
        Material->SetScalarParameterValue(TEXT("Night"), Night);
        if (VehicleFinish)
            Material->SetScalarParameterValue(TEXT("Vehicle"), 1.f);
        if (Outdoor)
            Material->SetScalarParameterValue(TEXT("Model"), float(Model));
        if (D.Texture)
        {
            ReadTexture(D.Texture);
            Material->SetTextureParameterValue(TEXT("Paint"), Images.FindChecked(D.Texture).Get());
        }
        Materials.Add(Key, TStrongObjectPtr<UMaterialInterface>(Material));
    }
    auto* Material = IsRoad ? Road.Get() : Materials.FindChecked(Key).Get();
    if (M.Instances)
    {
        if (M.Instances->GetMaterial(0) != Material)
            M.Instances->SetMaterial(0, Material);
        M.Transforms.Add(Transform);
        return;
    }
    const bool Fresh = M.Drawn == M.Pool.Num();
    if (Fresh)
    {
        auto* Part = NewObject<UProceduralMeshComponent>(WorldRoot);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(IsRoad ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        if (IsRoad)
        {
            // Both road and river sample the planar capture. Omit road tiles
            // even when streamed in after the first wet frame.
            Part->SetHiddenInSceneCapture(true);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCollisionResponseToAllChannels(ECR_Ignore);
            Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        }
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(!D.Ground && D.Id < 1000 && D.Id != Dhaka::Apartment::Skyline);
        Part->RegisterComponent();
        M.Pool.Add(Part);
    }
    int32 Slot = M.Drawn++;
    auto* Part = M.Pool[Slot];
    // A road tile has exactly one immutable section and transform.
    if (IsRoad && !Fresh && Part->IsVisible())
        return;
    if (IsRoad && !Part->IsVisible())
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Part->SetVisibility(true);
    Part->SetWorldTransform(Transform);
    Part->SetMaterial(0, Material);
    if (Fresh)
    {
        TArray<FProcMeshTangent> Tangents;
        if (IsRoad)
        {
            Tangents.Reserve(M.Normals.Num());
            for (const FVector& N : M.Normals)
                Tangents.Emplace(N.Z > .5 ? FVector::ForwardVector : FVector::UpVector, false);
        }
        Part->CreateMeshSection(0, M.Points, M.Triangles, M.Normals, M.UV, M.AB, TArray<FVector2D>(),
                                TArray<FVector2D>(), M.Colors, Tangents, IsRoad);
        if (IsRoad)
            M.DiscardBuffers();
    }
}

void FDhakaStage::UpdateStreetContact()
{
    using namespace Dhaka;
    auto* Material = CastChecked<UMaterialInstanceDynamic>(Road.Get());
    if (Game.scene.camera.Ortho || Game.avatar.inside || Game.avatar.room || Game.avatar.zoom >= 10)
    {
        Material->SetVectorParameterValue(TEXT("ContactFrame"), FLinearColor::Transparent);
        return;
    }
    constexpr int N = StreetContact::Side;
    if (!ContactMap.IsValid())
    {
        ContactMap.Reset(UTexture2D::CreateTransient(N, N, PF_R8G8));
        ContactMap->SRGB = false;
        ContactMap->Filter = TF_Bilinear;
        ContactMap->AddressX = ContactMap->AddressY = TA_Clamp;
        ContactMap->UpdateResource();
        Material->SetTextureParameterValue(TEXT("ContactMap"), ContactMap.Get());
    }
    auto Field = MakeShared<StreetContact, ESPMode::ThreadSafe>(Game.avatar.center);
    if (const auto& Weather = Game.sim.weather; Weather.wetness > .15f)
    {
        constexpr float Half = StreetContact::Span * .5f;
        const V2 P = Field->centre;
        std::vector<int> Edges;
        for (int X = int(std::floor((P.X - Half) / 16)); X <= int(std::floor((P.X + Half) / 16)); ++X)
            for (int Y = int(std::floor((P.Y - Half) / 16)); Y <= int(std::floor((P.Y + Half) / 16)); ++Y)
                if (const auto Block = Game.city.blocks.find({X, Y}); Block != Game.city.blocks.end())
                    Edges.insert(Edges.end(), Block->second.edges.begin(), Block->second.edges.end());
        std::sort(Edges.begin(), Edges.end());
        Edges.erase(std::unique(Edges.begin(), Edges.end()), Edges.end());
        for (const int Edge : Edges)
            Field->repairs(Game.city.streets[Edge / 3], Weather);
    }
    for (const auto& D : Game.scene.draws)
    {
        V2 P = D.Origin.flat();
        if ((P - Field->centre).length() > 7)
            continue;
        if (D.character)
        {
            if (D.actorKey.first == Role::Rider || D.Origin.Y > .08f)
                continue;
            const auto* Mesh = People.at(D.actorKey).Mesh;
            const float Scale = D.Y.Y;
            V2 Facing = D.Z.flat().unit() * -1;
            Field->stamp(P, Facing, .69f * Scale, .81f * Scale, .34f);
            // Read the final pose after IK. A lifted shoe casts a weaker,
            // broader shadow, independent of the other foot on a kerb.
            for (FName Bone : {FName(TEXT("foot_l")), FName(TEXT("foot_r"))})
            {
                const FVector Foot = Mesh->GetSocketLocation(Bone);
                V2 Sole{float(Foot.Y * .01), float(-Foot.X * .01)};
                float Lift = FMath::Clamp((float(Foot.Z * .01) - Game.city.streetHeight(Sole)) / Scale - .089f, 0.f, .25f);
                Field->shoe(Sole, Facing, Scale, Lift);
            }
        }
        else if (D.Id == 621 || D.Id == CycleRiver || (D.Id >= 630 && D.Id <= 600 + TrafficMotorcycle))
        {
            const int ModelId = D.Id == CycleRiver ? 21 : D.Id - 600;
            const auto Size = Game.city.meshes.at(ModelId).size;
            const auto Facing = D.Z.flat().unit();
            float W = Size.X * D.X.flat().length(), L = Size.Z * D.Z.flat().length();
            Field->stamp(P, Facing, W * .81f, L * .73f, .74f);
            // drawVehicle banks and pitches the body independently of
            // the rigid axles. Rebuild their level basis before stamping.
            const float Scale = FMath::Sqrt(D.X.dot(D.X));
            const V2 Along = D.X.flat().unit().side() * -1;
            for (int I : {0, 1})
            {
                const auto& Axle = Game.city.meshes.at(axleMesh(ModelId, I));
                const V2 Hub = P + Along * (Scale * Axle.pivot.Z);
                const float Track = halfTrack(Axle) * Scale;
                const float Radius = .5f * Axle.size.Y * Scale;
                Field->tyre(Hub - Along.side() * Track, Along, Radius);
                if (Track > .01f)
                    Field->tyre(Hub + Along.side() * Track, Along, Radius);
            }
        }
        else if (D.Id == UtilityPole || (D.Id >= 900 && D.Id <= 902))
            Field->stamp(P, {1, 0}, .117f, .117f, .57f);
        else if (streetModel(D.Id) == 17 || streetModel(D.Id) == 18 || streetModel(D.Id) == 20)
        {
            int Model = streetModel(D.Id);
            const auto& Base = Game.city.streetBases[Model - 17];
            const auto& M = Game.city.meshes.at(Model);
            V2 Trunk = P + D.X.flat() * (M.pivot.X + Base.offset.X * M.size.X)
                         + D.Z.flat() * (M.pivot.Z + Base.offset.Y * M.size.Z);
            float Radius = Model == 20 ? .125f : .24f;
            Field->stamp(Trunk, {1, 0}, Radius, Radius, .61f);
        }
        else if (D.Id == 19 || D.Id == ParkedBike || D.Id == Bricks || D.Id == TeaCart ||
                 (D.Id >= Bicycle && D.Id <= NoticeBin) || neighbourhoodProp(D.Id) || skylineBase(D.Id) ||
                 (tradeWindow(D.Id) && FMath::IsNearlyEqual(D.Origin.Y, PavingHeight)))
        {
            const auto& M = Game.city.meshes.at(D.Id);
            V2 Base = P + D.X.flat() * M.pivot.X + D.Z.flat() * M.pivot.Z;
            Field->stamp(Base, D.Z.flat().unit(), M.size.X * D.X.flat().length() * .8f,
                         M.size.Z * D.Z.flat().length() * .88f, .55f);
        }
    }
    for (const auto& Stream : Game.scene.runoff)
    {
        const auto Ground = Stream.ground.flat();
        Field->stamp(Ground, {1, 0}, .105f, .105f, Stream.flow * .83f, true);
        Field->ring(Ground, Stream.phase, Stream.flow);
    }
    for (const auto& Splash : Game.scene.splashes)
        Field->ring(Splash.ground.flat(), Splash.age, .32f + .68f * Splash.strength);
    for (const auto& Jet : Game.player.spray)
    {
        V2 Wake = Jet.backward + Jet.outward * .52f;
        float Length = .05f + .21f * Jet.strength;
        Field->stamp(Jet.wheel + Wake * Length, Wake.unit(), .038f + .061f * Jet.strength,
                     Length * 1.3f, Jet.strength, true);
    }
    Material->SetVectorParameterValue(TEXT("ContactFrame"),
        FLinearColor(Field->centre.X, Field->centre.Y, 1.f / StreetContact::Span));
    static const FUpdateTextureRegion2D Region(0, 0, 0, 0, N, N);
    // The render thread owns this frame until the asynchronous upload finishes.
    constexpr int Stride = sizeof(StreetContact::Pixel);
    ContactMap->UpdateTextureRegions(0, 1, &Region, N * Stride, Stride, reinterpret_cast<uint8*>(Field->pixels.data()),
        [Field](uint8*, const FUpdateTextureRegion2D*) {});
}

void FDhakaStage::UpdateHeadlights()
{
    // One overlapping low beam per vehicle. Reuse lights across body types
    // and retire them when the vehicle leaves the draw list or dawn arrives.
    struct FBeam
    {
        FVector Origin;
        FRotator Rotation;
        float Distance;
    };
    TArray<FBeam, TInlineAllocator<32>> Beams;
    if (Night > 0 && !Game.scene.camera.Ortho)
    {
        const FVector Eye = Camera->GetActorLocation();
        for (int32 Id = 630; Id <= 600 + Dhaka::TrafficMotorcycle; ++Id)
        {
            const auto* Body = Meshes.Find(Id);
            if (!Body || Body->Headlamp.IsZero())
                continue;
            for (const auto& Transform : Body->Transforms)
            {
                const FVector Origin = Transform.TransformPosition(Body->Headlamp);
                const float Distance = FVector::Distance(Origin, Eye);
                if (Distance < 1100)
                    Beams.Add({Origin, FRotator(Transform.Rotator().Pitch - 9, Transform.Rotator().Yaw, 0), Distance});
            }
        }
        Beams.Sort([](const FBeam& A, const FBeam& B) { return A.Distance < B.Distance; });
    }
    const int32 Count = FMath::Min(Beams.Num(), ReducedEffects ? 2 : 6);
    while (Headlights.Num() < Count)
    {
        auto* Light = NewObject<USpotLightComponent>(WorldRoot);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetLightColor(FLinearColor(1, .86f, .63f));
        Light->SetSourceRadius(8);
        // The mirror already reflects the two emissive lenses. Suppress
        // the extra specular disc from the single pooled spotlight.
        Light->SetSpecularScale(.035f);
        Light->SetSoftSourceRadius(7);
        Light->SetInnerConeAngle(4);
        Light->SetOuterConeAngle(33);
        Light->SetAttenuationRadius(285);
        Light->RegisterComponent();
        Headlights.Add(Light);
    }
    for (int32 I = 0; I < Headlights.Num(); ++I)
    {
        auto* Light = Headlights[I];
        Light->SetVisibility(I < Count);
        if (I < Count)
        {
            const auto& Beam = Beams[I];
            Light->SetWorldLocationAndRotation(Beam.Origin, Beam.Rotation);
            Light->SetIntensity(1.22f * Night * (1 - FMath::SmoothStep(750.f, 1100.f, Beam.Distance)));
        }
    }
}

void FDhakaStage::UpdateReflections()
{
    CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaReflections);
    auto& Post = Camera->GetCameraComponent()->PostProcessSettings;
    Post.ScreenSpaceReflectionQuality = 70.f;
    if (Game.avatar.inside || Game.avatar.room || Game.menus.panel == Dhaka::Panel::Wardrobe || Game.avatar.zoom > 28)
    {
        LastReflectionTime = -1;
        return;
    }
    auto* Terrain = CastChecked<UMaterialInstanceDynamic>(Materials.FindChecked(1026).Get());
    auto* Street = CastChecked<UMaterialInstanceDynamic>(Road.Get());
    const bool Enabled = !Game.performanceMode && !Game.scene.camera.Ortho;
    const bool River = Enabled && Game.scene.waterInView();
    const auto& Weather = Game.sim.weather;
    // Daylight needs a capture only when pools have formed. Thin damp
    // asphalt uses sky lighting until shop signs come on.
    // Under pressure use the road shader's sky and ripple fallback instead
    // of rendering a second city view. A visible river still needs its view.
    const bool WetStreet = Enabled && (!ReducedEffects || River) && (Weather.puddles > .08f || (Night > 0 && Weather.wetness > .01f));
    // The mirror already supplies the glossy road image. Keep screen-space
    // highlights without tracing the extra rough reflection rays as well.
    if (WetStreet)
        Post.ScreenSpaceReflectionQuality = 50.f;
    Terrain->SetScalarParameterValue(TEXT("MirrorEnabled"), River ? 1.f : 0.f);
    Street->SetScalarParameterValue(TEXT("MirrorEnabled"), WetStreet ? 1.f : 0.f);
    if (!River && !WetStreet)
    {
        LastReflectionTime = -1;
        return;
    }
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
        Reflection->HideComponent(Precipitation);
        Reflection->RegisterComponent();
        Terrain->SetTextureParameterValue(TEXT("MirrorMap"), Target);
        Street->SetTextureParameterValue(TEXT("MirrorMap"), Target);
    }
    // Match the main projection. The shader reverses the viewport's vertical UV.
    auto* Target = Reflection->TextureTarget.Get();
    int32 Height = FMath::Clamp(FMath::RoundToInt(512.f * Input.Height / Input.Width), 1, 1024);
    auto Eye = Camera->GetActorLocation();
    auto Angle = Camera->GetActorRotation();
    // Keep the river plane exact on the waterfront. Elsewhere use a
    // plane between the sidewalk and the road crown.
    const double Plane = River ? Dhaka::TerrainHeight : .5 * (Dhaka::PavingHeight + .033);
    Eye.Z = 200 * Plane - Eye.Z;
    Angle.Pitch *= -1;
    const float Fov = Camera->GetCameraComponent()->FieldOfView;
    // The test taxi moves while the simulation clock is paused.
    const float Now = LightingPreview ? SmokeFrame / 30.f : Game.scene.seconds;
    const float Age = Now - LastReflectionTime;
    if (LastReflectionTime >= 0 && Age >= 0 && River == LastReflectionRiver &&
        Weather.flash == LastReflectionFlash && Target->SizeY == Height && Fov == Reflection->FOVAngle)
    {
        const auto PreviousEye = Reflection->GetComponentLocation();
        const auto PreviousAngle = Reflection->GetComponentRotation();
        if (Age < 1.f / 24 && PreviousEye.Equals(Eye, .001) && PreviousAngle.Equals(Angle, .001))
            return;
        // Road.ush perturbs and blurs the mirror. Allow a single frame of
        // reuse for small movements, with fresh ripples and SSR every frame.
        // Keep the far bank registered exactly whenever water is visible.
        if (!River && GFrameCounter == LastReflectionFrame + 1 &&
            Dhaka::reuseStreetFrame(FApp::GetDeltaTime(), Age) &&
            FVector::DistSquared(PreviousEye, Eye) <= 3.5 * 3.5 && PreviousAngle.Equals(Angle, .2))
            return;
    }
    if (Target->SizeY != Height)
        Target->ResizeTarget(512, Height);
    LastReflectionTime = Now;
    LastReflectionFrame = GFrameCounter;
    LastReflectionFlash = Weather.flash;
    LastReflectionRiver = River;
    Reflection->SetWorldLocationAndRotation(Eye, Angle);
    Reflection->FOVAngle = Fov;
    CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaCaptureMirror);
    Reflection->CaptureScene();
}

void FDhakaStage::Consume()
{
    CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaConsume);
    CSV_CUSTOM_STAT_GLOBAL(DhakaStreetBusy, int32(StreetLoad.busy), ECsvCustomStatOp::Set);
    PrepareStreet();
    for (auto It = People.begin(); It != People.end();)
    {
        if (Game.scene.animations.count(It->first))
        {
            ++It;
            continue;
        }
        // DrawPerson can immediately reuse this component for another
        // pedestrian. Hiding it now would dirty even a matching outfit.
        SparePeople.Add(It->second);
        It = People.erase(It);
    }
    SetCamera(Game.scene.camera);
    for (int32 Id : Game.scene.release)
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
    for (const auto& D : Game.scene.draws)
        DrawInstance(D);
    // Only components still unclaimed after this frame's draws leave
    // the scene. Previously hidden spares need no render state change.
    for (const auto& Spare : SparePeople)
        if (Spare.Mesh->IsVisible())
            Spare.Mesh->SetVisibility(false);
    UpdateStreetContact();
    ReadLights();
    UpdateHeadlights();
    // Scratch space shared across batches for this frame.
    TArray<FTransform> Added;
    TArray<int32> Removed;
    for (auto& Pair : Meshes)
    {
        auto& M = Pair.Value;
        for (int32 I = M.Drawn; I < M.Pool.Num(); I++)
        {
            if (Pair.Key >= 1000 && M.Pool[I]->IsVisible())
                M.Pool[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M.Pool[I]->SetVisibility(false);
        }
        if (!M.Instances)
            continue;
        // Preserve the instance buffer when the visible set changes.
        // Draw order can change too, so patch the shared range by slot
        // before adding or removing the tail. Never retain hidden copies.
        const int32 OldCount = M.Previous.Num(), NewCount = M.Transforms.Num();
        const int32 Common = FMath::Min(OldCount, NewCount);
        bool Patched = false;
        Dhaka::patchInstances(Common,
            [&](int32 I) { return M.Transforms[I].Equals(M.Previous[I]); },
            [&](int32 First, int32 Count)
            {
                const TArrayView<const FTransform> Changed(M.Transforms.GetData() + First, Count);
                M.Instances->BatchUpdateInstancesTransforms(First, Changed, false, false, true);
                Patched = true;
            });
        if (!Patched && OldCount == NewCount)
            continue;
        if (!NewCount)
            M.Instances->ClearInstances();
        else if (!OldCount)
            M.Instances->AddInstances(M.Transforms, false, false, false);
        else if (NewCount > OldCount)
        {
            Added.Reset();
            Added.Append(M.Transforms.GetData() + OldCount, NewCount - OldCount);
            M.Instances->AddInstances(Added, false, false, false);
        }
        else if (NewCount < OldCount)
        {
            Removed.Reset(OldCount - NewCount);
            for (int32 I = OldCount - 1; I >= NewCount; --I)
                Removed.Add(I);
            M.Instances->RemoveInstances(Removed, true);
        }
        Swap(M.Previous, M.Transforms);
    }
    static const bool PilotGeometry = FParse::Param(FCommandLine::Get(), TEXT("DhakaPilotGeometry"));
    if (StreetPass == 46 && PilotGeometry && !Game.quit)
    {
        // Count staged mesh sections whose bounds intersect the main camera.
        // Occlusion, GPU instance rejection, extra passes and weather are outside this count.
        const auto& View = Game.scene.camera;
        const FVector Eye = Axis(View.Position) * 100;
        const FVector Forward = Axis(View.Forward), Up = Axis(View.Up);
        const FVector Right = FVector::CrossProduct(Forward, Up);
        const double Vertical = FMath::Tan(FMath::DegreesToRadians(View.Fov * .5));
        const double Horizontal = Vertical * Input.Width / Input.Height;
        const double VerticalRadius = FMath::Sqrt(1 + Vertical * Vertical);
        const double HorizontalRadius = FMath::Sqrt(1 + Horizontal * Horizontal);
        auto InView = [&](const FBoxSphereBounds& Bounds)
        {
            const FVector Offset = Bounds.Origin - Eye;
            const double Depth = FVector::DotProduct(Offset, Forward);
            return Depth >= -Bounds.SphereRadius &&
                FMath::Abs(FVector::DotProduct(Offset, Up)) <= Depth * Vertical + Bounds.SphereRadius * VerticalRadius &&
                FMath::Abs(FVector::DotProduct(Offset, Right)) <= Depth * Horizontal + Bounds.SphereRadius * HorizontalRadius;
        };
        int32 Sections = 0, Triangles = 0;
        for (auto& Pair : Meshes)
        {
            auto& Mesh = Pair.Value;
            if (Mesh.Instances && !Mesh.Previous.IsEmpty())
            {
                const UStaticMesh* Asset = Mesh.Instances->GetStaticMesh();
                const auto& LOD = Asset->GetRenderData()->LODResources[0];
                const auto Bounds = Asset->GetBounds();
                const int32 Visible = Algo::CountIf(Mesh.Previous, [&](const FTransform& Instance)
                {
                    return InView(Bounds.TransformBy(Instance));
                });
                if (Visible)
                {
                    Sections += LOD.Sections.Num();
                    Triangles += int32(LOD.GetNumTriangles()) * Visible;
                }
            }
            for (int32 Index = 0; Index < Mesh.Drawn; ++Index)
            {
                auto* Part = Mesh.Pool[Index];
                if (const auto* Section = Part->GetProcMeshSection(0); Section && InView(Part->Bounds))
                {
                    ++Sections;
                    Triangles += Section->ProcIndexBuffer.Num() / 3;
                }
            }
        }
        for (const auto& [Key, Person] : People)
        {
            const auto* Mesh = Person.Mesh;
            const auto* Data = Mesh->GetSkeletalMeshRenderData();
            const int32 LOD = Mesh->GetPredictedLODLevel();
            if (Data && Data->LODRenderData.IsValidIndex(LOD) && InView(Mesh->Bounds))
                for (const auto& Section : Data->LODRenderData[LOD].RenderSections)
                {
                    ++Sections;
                    Triangles += Section.NumTriangles;
                }
        }
        CSV_CUSTOM_STAT_GLOBAL(DhakaFrustumSections, Sections, ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(DhakaFrustumTriangles, Triangles, ECsvCustomStatOp::Set);
    }
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaWeather);
        DrawWeather();
    }
    UpdateReflections();
    Labels.Reset(int32(Game.menus.labels.size()));
    for (auto& D : Game.menus.labels)
    {
        if (D.Texture)
            ReadTexture(D.Texture);
        auto& L = Labels.AddDefaulted_GetRef();
        if (!D.caption.empty())
            L.Text = UTF8_TO_TCHAR(D.caption.c_str());
        L.Item = std::move(D);
    }
    for (const auto& Cue : Game.notices.cues)
        Play(Cue);
    Game.notices.cues.clear();
    if (Game.quit)
        UKismetSystemLibrary::QuitGame(&Owner, &Owner, EQuitPreference::Quit, false);
}
