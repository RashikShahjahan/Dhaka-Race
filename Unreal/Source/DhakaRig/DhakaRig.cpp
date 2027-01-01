#include "DhakaRig.h"
#include "Studio.h"
#include "Leads.h"
#include "../DhakaLife/Cast.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/Skeleton.h"
#include "AnimGraphNode_BlendListByInt.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SequenceEvaluator.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "EdGraphSchema_K2.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/AnimBlueprintFactory.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescriptionBuilder.h"
#include "SkeletalMeshAttributes.h"
#include "StaticToSkeletalMeshConverter.h"
#include "UObject/SavePackage.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DhakaRig)

namespace
{
const TCHAR* Joints[] = {TEXT("pelvis"), TEXT("spine"), TEXT("head"), TEXT("eyes"),
    TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("lowerarm_l"), TEXT("lowerarm_r"),
    TEXT("hand_l"), TEXT("hand_r"), TEXT("thigh_l"), TEXT("thigh_r"),
    TEXT("calf_l"), TEXT("calf_r"), TEXT("foot_l"), TEXT("foot_r")};
const TCHAR* Actions[] = {TEXT("Idle"), TEXT("Walk"), TEXT("Sleep"), TEXT("Sit"), TEXT("Desk"),
    TEXT("Reach"), TEXT("Read"), TEXT("Talk"), TEXT("StandTalk"), TEXT("Pedal"),
    TEXT("Wave"), TEXT("CheckRoad"), TEXT("Browse"), TEXT("Order")};
static_assert(UE_ARRAY_COUNT(Actions) == int(Dhaka::Clip::Count));

FVector Axis(Dhaka::V3 V) { return {V.Z, V.X, V.Y}; }

UPackage* Package(const FString& Name)
{
    return CreatePackage(*(TEXT("/Game/Dhaka/People/") + Name));
}

template<class T>
T* Asset(const FString& Name)
{
    UPackage* Pkg = Package(Name);
    // An existing skeleton can already reference the preview mesh. Load its
    // complete package before replacing this object on a wardrobe rebuild.
    if (FPackageName::DoesPackageExist(Pkg->GetName()))
        Pkg->FullyLoad();
    return NewObject<T>(Pkg, FName(Name), RF_Public | RF_Standalone);
}

void Save(UObject* Object)
{
    FAssetCompilingManager::Get().FinishAllCompilation();
    FAssetRegistryModule::AssetCreated(Object);
    auto* Pkg = Object->GetOutermost();
    const FString Path = FPackageName::LongPackageNameToFilename(Pkg->GetName(), FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    if (!UPackage::SavePackage(Pkg, Object, *Path, Args))
        throw std::runtime_error("Saving rig asset failed");
}

void DescribeOutfit(FMeshDescription& Desc, const Dhaka::Mesh& Src, const FReferenceSkeleton& Ref,
                    FName Slot, bool HasUV)
{
    FSkeletalMeshAttributes Attr(Desc);
    Attr.Register();
    for (int I = 0; I < Ref.GetNum(); ++I)
    {
        auto Id = Attr.CreateBone();
        Attr.GetBoneNames()[Id] = Ref.GetBoneName(I);
        Attr.GetBoneParentIndices()[Id] = Ref.GetParentIndex(I);
        Attr.GetBonePoses()[Id] = Ref.GetRefBonePose()[I];
    }
    FMeshDescriptionBuilder Builder;
    Builder.SetMeshDescription(&Desc);
    Builder.SetNumUVLayers(HasUV ? 2 : 1);
    auto Group = Builder.AppendPolygonGroup(Slot);
    auto Weights = Attr.GetVertexSkinWeights();
    TArray<FVertexInstanceID> Corners;
    for (size_t I = 0; I < Src.verts.size(); ++I)
    {
        auto Vertex = Builder.AppendVertex(Axis(Src.verts[I]) * 100);
        TArray<UE::AnimationCore::FBoneWeight, TInlineAllocator<4>> Influences;
        for (uint16 Raw : Src.weights[I])
            if (Raw & 2047)
                Influences.Emplace(1 + (Raw >> 11), float(Raw & 2047) / 2047);
        if (Influences.IsEmpty())
            Influences.Emplace(1, 1.f);
        Weights.Set(Vertex, MakeArrayView(Influences));
        auto Corner = Builder.AppendInstance(Vertex);
        Corners.Add(Corner);
        FVector N = Axis(Src.normals[I]).GetSafeNormal(), T, B;
        N.FindBestAxisVectors(T, B);
        Builder.SetInstanceTangentSpace(Corner, N, T, 1);
        auto C = Src.colors[I];
        auto Linear = FLinearColor::FromSRGBColor(FColor(C.R, C.G, C.B));
        Builder.SetInstanceColor(Corner, FVector4f(Linear.R, Linear.G, Linear.B, float(C.A)/255));
        auto Dye = Src.dye.empty() ? Dhaka::V2{} : Src.dye[I];
        Builder.SetInstanceUV(Corner, FVector2D(Dye.X, Dye.Y));
        if (HasUV)
            Builder.SetInstanceUV(Corner, FVector2D(Src.uv[I].X, Src.uv[I].Y), 1);
    }
    for (size_t I = 0; I < Src.tris.size(); I += 3)
    {
        int A = Src.tris[I], B = Src.tris[I+1], C = Src.tris[I+2];
        auto Cross = FVector::CrossProduct(Axis(Src.verts[B] - Src.verts[A]), Axis(Src.verts[C] - Src.verts[A]));
        if (FVector::DotProduct(Cross, Axis(Src.normals[A] + Src.normals[B] + Src.normals[C])) > 0)
            Swap(B, C);
        Builder.AppendTriangle(Corners[A], Corners[B], Corners[C], Group);
    }
}

USkeletalMesh* SaveOutfit(const Dhaka::Mesh& Src, const FString& Name, USkeleton* Rig, UMaterialInterface* Skin,
                          bool HasUV = false, const Dhaka::Mesh* Distant = nullptr)
{
    const auto& Ref = Rig->GetReferenceSkeleton();
    const FName Slot(TEXT("Wardrobe"));
    FMeshDescription Full, Far;
    DescribeOutfit(Full, Src, Ref, Slot, HasUV);
    if (Distant)
        DescribeOutfit(Far, *Distant, Ref, Slot, HasUV);
    auto* Mesh = Asset<USkeletalMesh>(Name);
    Mesh->SetSkeleton(Rig);
    Mesh->SetHasVertexColors(true);
    FStaticToSkeletalMeshConverter::FInitializationParams Settings;
    FSkeletalMaterial Material(Skin, Slot, Slot);
    Settings.Materials = MakeArrayView(&Material, 1);
    Settings.bRecomputeTangents = false;
    const FMeshDescription* Lods[] = {&Full, &Far};
    const int32 Count = Distant ? 2 : 1;
    if (!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(
        Mesh, MakeArrayView(Lods, Count), Ref, Settings) || Mesh->GetLODNum() != Count)
        throw std::runtime_error("Skeletal mesh build failed");
    if (Distant)
    {
        // Screen size includes the expanded bounds used for animated limbs.
        auto* Info = Mesh->GetLODInfo(1);
        Info->ScreenSize.Default = .42f;
        Info->LODHysteresis = .05f;
    }
    Save(Mesh);
    return Mesh;
}

USkeletalMesh* Outfit(const Dhaka::Mesh& Source, int Number, USkeleton* Rig, UMaterialInterface* Skin,
                      bool Lead = false)
{
    const auto Src = Lead ? Dhaka::Leads::build(Source, Number,
        TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(FPaths::ProjectIntermediateDir() / TEXT("Leads"))))
        : Dhaka::Portrait::sculpt(Source, Number);
    const FString Name = FString::Printf(TEXT("SK_%s_%02d"), Lead ? TEXT("Lead") : TEXT("Person"), Number);
    return SaveOutfit(Src, Name, Rig, Skin, Lead);
}

UAnimSequence* Sequence(const Dhaka::Game& Game, USkeleton* Rig, int Id)
{
    auto* Seq = Asset<UAnimSequence>(FString(TEXT("A_")) + Actions[Id]);
    Seq->SetSkeleton(Rig);
    auto& Controller = Seq->GetController();
    Controller.OpenBracket(FText::FromString(TEXT("Studio motion")), false);
    Controller.InitializeModel();
    const auto Action = Dhaka::Clip(Id);
    const bool Travel = Action == Dhaka::Clip::Walk || Action == Dhaka::Clip::Pedal;
    const int Frames = Travel ? 64 : 192;
    Controller.SetFrameRate(FFrameRate(Travel ? 64 : 32, 1), false);
    Controller.SetNumberOfFrames(Frames, false);
    TArray<FVector3f> Positions[17], Scales[17];
    TArray<FQuat4f> Rotations[17];
    for (int F = 0; F <= Frames; ++F)
    {
        float Phase = float(F % Frames) / Frames;
        auto Pose = Dhaka::sample(Game, Action, Phase, Phase * Dhaka::tau);
        FTransform Global[17];
        Global[0] = FTransform::Identity;
        for (int I = 0; I <= 16; ++I)
        {
            FTransform Local = FTransform::Identity;
            if (I)
            {
                auto& J = Pose[I-1];
                FMatrix M = FMatrix::Identity;
                M.SetAxis(0, Axis(J.z));
                M.SetAxis(1, Axis(J.x));
                M.SetAxis(2, Axis(J.y));
                M.SetOrigin(Axis(J.point(Dhaka::bind[I-1])) * 100);
                Global[I] = FTransform(M);
                Local = Global[I].GetRelativeTransform(Global[Dhaka::parent[I-1]+1]);
            }
            Positions[I].Add(FVector3f(Local.GetTranslation()));
            Rotations[I].Add(FQuat4f(Local.GetRotation()));
            Scales[I].Add(FVector3f(Local.GetScale3D()));
        }
    }
    for (int I = 0; I <= 16; ++I)
    {
        FName Bone = Rig->GetReferenceSkeleton().GetBoneName(I);
        Controller.AddBoneCurve(Bone, false);
        if (!Controller.SetBoneTrackKeys(Bone, Positions[I], Rotations[I], Scales[I], false))
            throw std::runtime_error("Animation track failed");
    }
    Controller.NotifyPopulated();
    Controller.CloseBracket(false);
    Save(Seq);
    return Seq;
}

template<typename T>
T* Node(UEdGraph* Graph, int X, int Y, FName Variable = NAME_None)
{
    FGraphNodeCreator<T> Creator(*Graph);
    T* Result = Creator.CreateNode();
    Result->NodePosX = X;
    Result->NodePosY = Y;
    if constexpr (std::is_same_v<T, UK2Node_VariableGet>)
        Result->VariableReference.SetSelfMember(Variable);
    Creator.Finalize();
    return Result;
}

void Link(UEdGraphNode* From, FName Out, UEdGraphNode* To, FName In)
{
    auto* A = From->FindPin(Out, EGPD_Output);
    auto* B = To->FindPin(In, EGPD_Input);
    if (!A || !B || !From->GetSchema()->TryCreateConnection(A, B))
    {
        UE_LOG(LogTemp, Error, TEXT("Rig failed to link %s to %s"), *Out.ToString(), *In.ToString());
        throw std::runtime_error("AnimGraph connection failed");
    }
}

void Blueprint(USkeleton* Rig, USkeletalMesh* Preview, TArray<UAnimSequence*>& Clips)
{
    UAnimBlueprintFactory* Factory = NewObject<UAnimBlueprintFactory>();
    Factory->ParentClass = UDhakaAnim::StaticClass();
    Factory->TargetSkeleton = Rig;
    Factory->PreviewSkeletalMesh = Preview;
    const FString Name(TEXT("ABP_Person"));
    auto* BP = CastChecked<UAnimBlueprint>(static_cast<UFactory*>(Factory)->FactoryCreateNew(
        UAnimBlueprint::StaticClass(), Package(Name), FName(Name), RF_Public | RF_Standalone, nullptr, GWarn));
    UEdGraph* Graph = nullptr;
    for (UEdGraph* G : BP->FunctionGraphs)
        if (G->GetFName() == UEdGraphSchema_K2::GN_AnimGraph)
            Graph = G;
    if (!Graph)
        throw std::runtime_error("No AnimGraph");
    TArray<UAnimGraphNode_Root*> Roots;
    Graph->GetNodesOfClass(Roots);
    auto* Blend = Node<UAnimGraphNode_BlendListByInt>(Graph, -720, -360);
    for (int I = 2; I < Clips.Num(); ++I)
        Blend->Node.AddPose();
    Blend->ReconstructNode();
    Link(Node<UK2Node_VariableGet>(Graph, -1000, -950, TEXT("Action")), TEXT("Action"), Blend, TEXT("ActiveChildIndex"));
    for (int I = 0; I < Clips.Num(); ++I)
    {
        int Y = -800 + I * 176;
        auto* Eval = Node<UAnimGraphNode_SequenceEvaluator>(Graph, -1180, Y);
        Eval->Node.SetSequence(Clips[I]);
        FName Input(I == int(Dhaka::Clip::Walk) || I == int(Dhaka::Clip::Pedal) ? TEXT("StrideTime") : TEXT("ActivityTime"));
        Link(Node<UK2Node_VariableGet>(Graph, -1480, Y+42, Input), Input, Eval, TEXT("ExplicitTime"));
        Link(Eval, TEXT("Pose"), Blend, FName(*FString::Printf(TEXT("BlendPose_%d"), I)));
        auto* Duration = Blend->FindPinChecked(FName(*FString::Printf(TEXT("BlendTime_%d"), I)));
        float Seconds = I == int(Dhaka::Clip::Sleep) ? .65f : I < 2 || I >= int(Dhaka::Clip::Wave) ? .16f : .38f;
        Blend->GetSchema()->TrySetDefaultValue(*Duration, FString::SanitizeFloat(Seconds));
    }
    auto* Feet = Node<UAnimGraphNode_DhakaFeet>(Graph, -340, 0);
    Link(Blend, TEXT("Pose"), Feet, TEXT("Source"));
    Link(Feet, TEXT("Pose"), Roots[0], TEXT("Result"));
    FKismetEditorUtilities::CompileBlueprint(BP);
    if (BP->Status == BS_Error)
        throw std::runtime_error("Animation Blueprint compilation failed");
    Save(BP);
}
}

UDhakaRigCommandlet::UDhakaRigCommandlet() { IsEditor = true; LogToConsole = true; }
int32 UDhakaRigCommandlet::Main(const FString& Params)
{
    try
    {
        if (FParse::Param(*Params, TEXT("Cast")))
        {
            auto* Rig = LoadObject<USkeleton>(nullptr, TEXT("/Game/Dhaka/People/SKEL_Person.SKEL_Person"));
            auto* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_Cast.M_Cast"));
            if (!Rig || Rig->GetReferenceSkeleton().GetNum() != 17 || !Skin)
                throw std::runtime_error("Missing shared skeleton or cast material");
            for (int I = 0; I < Dhaka::DesignCount; ++I)
            {
                if (Dhaka::Cast::everyday(I) != Dhaka::Cast::Cut::Original)
                {
                    const auto Street = Dhaka::Cast::build(I, true, true);
                    SaveOutfit(Dhaka::Cast::build(I, false, true), FString::Printf(TEXT("SK_Cast_%02d_Day"), I),
                               Rig, Skin, true, &Street);
                }
                if (FParse::Param(*Params, TEXT("StreetOnly")))
                    continue;
                const auto Distant = Dhaka::Cast::build(I, true);
                SaveOutfit(Dhaka::Cast::build(I), FString::Printf(TEXT("SK_Cast_%02d"), I), Rig, Skin, true, &Distant);
            }
            UE_LOG(LogTemp, Display, TEXT("Generated %d original characters"), Dhaka::DesignCount);
            return 0;
        }
        Dhaka::Game Game;
        Game.loadData(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Runtime/Dhaka.dhk"))));
        auto* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_Person.M_Person"));
        if (!Skin)
            throw std::runtime_error("Missing M_Person");
        // Rebuild the wardrobe independently of actions and the shared skeleton.
        const bool Wardrobe = FParse::Param(*Params, TEXT("Wardrobe"));
        const bool Originals = FParse::Param(*Params, TEXT("Originals"));
        const bool Leads = FParse::Param(*Params, TEXT("Leads"));
        if (Leads || Wardrobe || Originals || FParse::Param(*Params, TEXT("Vendors")))
        {
            auto* Rig = LoadObject<USkeleton>(nullptr, TEXT("/Game/Dhaka/People/SKEL_Person.SKEL_Person"));
            if (!Rig || Rig->GetReferenceSkeleton().GetNum() != 17)
                throw std::runtime_error("Missing or incompatible character rig");
            if (Leads)
            {
                auto* Player = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_Player.M_Player"));
                if (!Player)
                    throw std::runtime_error("Missing M_Player");
                for (int I = 0; I < 2; ++I)
                    Outfit(Game.city.meshes.at(50 + I), I, Rig, Player, true);
                UE_LOG(LogTemp, Display, TEXT("Built Maya and Rafi on the Studio rig"));
                return 0;
            }
            const int FirstDesign = Wardrobe || Originals ? 0 : Dhaka::FirstVendor;
            const int EndDesign = Originals ? 4 : Dhaka::DesignCount;
            for (int I = FirstDesign; I < EndDesign; ++I)
                Outfit(Game.city.meshes.at(50 + I), I, Rig, Skin);
            UE_LOG(LogTemp, Display, TEXT("Imported skeletal designs"));
            return 0;
        }
        // Rebuild the graph and add missing actions without rewriting the wardrobe.
        if (FParse::Param(*Params, TEXT("UpdateActions")))
        {
            auto* First = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Dhaka/People/SK_Person_00.SK_Person_00"));
            if (!First || !First->GetSkeleton())
                throw std::runtime_error("Missing character rig");
            auto* Skeleton = First->GetSkeleton();
            TArray<UAnimSequence*> Clips;
            for (int I = 0; I < int(Dhaka::Clip::Count); ++I)
            {
                FString Name = FString(TEXT("A_")) + Actions[I];
                FString Path = TEXT("/Game/Dhaka/People/") + Name;
                auto* Existing = FPackageName::DoesPackageExist(Path)
                    ? LoadObject<UAnimSequence>(nullptr, *(Path + TEXT(".") + Name)) : nullptr;
                Clips.Add(Existing ? Existing : Sequence(Game, Skeleton, I));
            }
            Blueprint(Skeleton, First, Clips);
            return 0;
        }
        auto* Rig = Asset<USkeleton>(TEXT("SKEL_Person"));
        {
            FReferenceSkeletonModifier Edit(Rig);
            Edit.Add(FMeshBoneInfo(TEXT("root"), TEXT("root"), INDEX_NONE), FTransform::Identity);
            for (int I = 0; I < 16; ++I)
            {
                FName Name(Joints[I]);
                int Parent = Dhaka::parent[I];
                auto Offset = Dhaka::bind[I] - (Parent < 0 ? Dhaka::V3{} : Dhaka::bind[Parent]);
                Edit.Add(FMeshBoneInfo(Name, Name.ToString(), Parent + 1), FTransform(Axis(Offset) * 100));
            }
        }
        auto* First = Outfit(Game.city.meshes.at(50), 0, Rig, Skin);
        Rig->MergeAllBonesToBoneTree(First);
        Rig->SetPreviewMesh(First);
        Save(Rig);
        TArray<UAnimSequence*> Clips;
        for (int I = 0; I < int(Dhaka::Clip::Count); ++I)
            Clips.Add(Sequence(Game, Rig, I));
        Blueprint(Rig, First, Clips);
        for (int I = 1; I < Dhaka::DesignCount; ++I)
            Outfit(Game.city.meshes.at(50 + I), I, Rig, Skin);
        UE_LOG(LogTemp, Display, TEXT("Saved 58 skeletal meshes, 14 sequences and ABP_Person"));
        return 0;
    }
    catch (const std::exception& E)
    {
        UE_LOG(LogTemp, Error, TEXT("Dhaka rig: %s"), UTF8_TO_TCHAR(E.what()));
        return 1;
    }
}
