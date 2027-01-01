#include "Stage.h"
#include "Camera/CameraActor.h"
#include "DhakaAnim.h"
#include "DhakaPersonMesh.h"
#include "Cast.h"
#include "CastPose.h"
#include "CastTraits.h"
#include "Stairs.h"
#include "StreetDetail.h"
#include "Misc/App.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProfilingDebugging/CsvProfiler.h"

bool FDhakaStage::LoadPeople()
{
    PlayerSkin.Reset(GeneratedCast ? Skin.Get()
                                   : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Dhaka/M_Player.M_Player")));
    if (!PlayerSkin.IsValid())
        return false;
    PersonBlueprint.Reset(LoadClass<UDhakaAnim>(nullptr, TEXT("/Game/Dhaka/People/ABP_Person.ABP_Person_C")));
    if (!PersonBlueprint.IsValid())
        return false;
    const bool Control = StreetPass == 41 && FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginalClothes"));
    for (int I = 0; I < Dhaka::DesignCount; ++I)
    {
        const FString Name = FString::Printf(TEXT("SK_%s_%02d"), GeneratedCast ? TEXT("Cast") : TEXT("Person"), I);
        const FString Path = TEXT("/Game/Dhaka/People/") + Name + TEXT(".") + Name;
        auto* Mesh = LoadObject<USkeletalMesh>(nullptr, *Path);
        if (!Mesh || Mesh->GetRefSkeleton().GetNum() != 17 || !Mesh->GetSkeleton() ||
            (I && Mesh->GetSkeleton() != Wardrobe[0]->GetSkeleton()))
        {
            UE_LOG(LogTemp, Error, TEXT("Missing or incompatible Dhaka character mesh %s"), *Path);
            return false;
        }
        Wardrobe.Emplace(Mesh);
        if (GeneratedCast && !Control && Dhaka::Cast::everyday(I) != Dhaka::Cast::Cut::Original)
        {
            const FString StreetPath = TEXT("/Game/Dhaka/People/") + Name + TEXT("_Day.") + Name + TEXT("_Day");
            auto* Variant = LoadObject<USkeletalMesh>(nullptr, *StreetPath);
            if (!Variant || Variant->GetSkeleton() != Mesh->GetSkeleton() || Variant->GetRefSkeleton().GetNum() != 17)
            {
                UE_LOG(LogTemp, Error, TEXT("Missing or incompatible street clothing %s"), *StreetPath);
                return false;
            }
            Streetwear[I].Reset(Variant);
        }
        Game.city.meshes.erase(50 + I);
    }
    if (!GeneratedCast && !FParse::Param(FCommandLine::Get(), TEXT("DhakaOriginals")))
    {
        for (int I = 0; I < 2; ++I)
        {
            FString Path = FString::Printf(TEXT("/Game/Dhaka/People/SK_Lead_%02d.SK_Lead_%02d"), I, I);
            auto* Mesh = LoadObject<USkeletalMesh>(nullptr, *Path);
            if (!Mesh || Mesh->GetSkeleton() != Wardrobe[0]->GetSkeleton() || Mesh->GetRefSkeleton().GetNum() != 17)
            {
                UE_LOG(LogTemp, Error, TEXT("Missing or incompatible Dhaka lead %s"), *Path);
                return false;
            }
            Leads.Emplace(Mesh);
        }
    }
    UE_LOG(LogTemp, Display, TEXT("Dhaka loaded %d skeletal designs using %s"), Wardrobe.Num(), *PersonBlueprint->GetName());
    return true;
}

USkeletalMeshComponent* FDhakaStage::NewPersonMesh()
{
    auto* Mesh = NewObject<UDhakaPersonMesh>(WorldRoot);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Mesh->SetBoundsScale(1.6f);
    Mesh->SetLightingChannels(true, true, false);
    return Mesh;
}

static void SetCarryTargets(FDhakaBody& Body, bool Bag, Dhaka::Carry Carry)
{
    if (Bag)
    {
        Body.Grip[0] = 1;
        Body.Target[0] = FVector(-5 - 8 * FMath::Sin(2 * UE_DOUBLE_PI * Body.Phase), -36, 89);
    }
    if (Carry != Dhaka::Carry::None)
    {
        Body.Phone = Carry == Dhaka::Carry::Phone;
        Body.Grip[1] = 1;
        Body.Wrist[1] = Body.Phone ? 1.9 : 1.55;
        Body.Target[1] = Body.Phone ? FVector(-35, 12, 129) : FVector(-23, 23, 116);
    }
}

void FDhakaStage::PrepareWalkerPoses()
{
    // Sample the cooked graph once on level pavement, including the cast
    // proportions and two-handed IK. No extra components survive loading.
    using namespace Dhaka::WalkerPoses;
    auto* Mesh = NewPersonMesh();
    Mesh->SetVisibility(false);
    Mesh->SetSkeletalMesh(Wardrobe[0].Get());
    Mesh->SetAnimInstanceClass(PersonBlueprint.Get());
    Mesh->RegisterComponent();
    Mesh->SetComponentTickEnabled(false);
    auto* Anim = CastChecked<UDhakaAnim>(Mesh->GetAnimInstance());
    Anim->Grounded = true;
    WalkerPoses.SetNum(Count);
    for (bool Walk : {false, true})
        for (bool Bag : {false, true})
            for (bool Umbrella : {false, true})
                for (int I = 0; I < Samples; ++I)
                {
                    const float Cycle = float(I) / Samples;
                    Anim->Action = int32(Walk ? Dhaka::Clip::Walk : Dhaka::Clip::Idle);
                    Anim->StrideTime = Walk ? Cycle : 0;
                    Anim->ActivityTime = Cycle * 6;
                    auto& Body = Anim->Body;
                    Body = {};
                    Body.GeneratedCast = true;
                    Body.Walk = float(Walk);
                    Body.Phase = Anim->StrideTime;
                    Body.Lean = .03f;
                    SetCarryTargets(Body, Bag, Umbrella ? Dhaka::Carry::Umbrella : Dhaka::Carry::None);
                    // Settle the blend before saving the first sample.
                    Mesh->TickAnimation(I ? 1.f / Samples : .4f, false);
                    Mesh->RefreshBoneTransforms();
                    WalkerPoses[index(Walk, Bag, Umbrella, Cycle)] = Mesh->GetComponentSpaceTransforms();
                }
    Mesh->DestroyComponent();
}

void FDhakaStage::PrepareCrowd(double Deadline)
{
    // Fill the existing spare pool gradually on the way downstairs. Register
    // hidden and unticked so there are no people to render or simulate yet.
    for (int32 I = 0; I < 2 && People.size() + SparePeople.Num() < Dhaka::Scene::crowdLimit &&
                      FPlatformTime::Seconds() < Deadline; ++I)
    {
        const int32 Outfit = Dhaka::Scene::outfits[SparePeople.Num() % UE_ARRAY_COUNT(Dhaka::Scene::outfits)];
        auto& Spare = SparePeople.AddDefaulted_GetRef();
        auto* Mesh = Spare.Mesh = NewPersonMesh();
        Spare.Design = 50 + Outfit;
        Spare.Material = UMaterialInstanceDynamic::Create(Skin.Get(), Mesh);
        Mesh->SetVisibility(false);
        Mesh->SetSkeletalMesh(Wardrobe[Outfit].Get());
        Mesh->SetMaterial(0, Spare.Material);
        Mesh->SetAnimInstanceClass(PersonBlueprint.Get());
        Mesh->RegisterComponent();
        Mesh->SetComponentTickEnabled(false);
    }
}

void FDhakaStage::DrawPerson(const Dhaka::Draw& D, const FTransform& Transform)
{
    auto& Person = People[D.actorKey];
    const auto& Motion = Game.scene.animations.at(D.actorKey);
    const bool Fresh = !Person.Mesh;
    if (Fresh && !SparePeople.IsEmpty())
    {
        // A camera reversal can replace the whole crowd in one frame. Reuse
        // matching outfits first so the skinned render resources stay put.
        int32 Index = SparePeople.IndexOfByPredicate([&](const FPerson& Spare) { return Spare.Design == D.Id; });
        if (Index == INDEX_NONE)
            Index = SparePeople.Num() - 1;
        Person = SparePeople[Index];
        SparePeople.RemoveAtSwap(Index, 1, EAllowShrinking::No);
    }
    if (!Person.Mesh)
    {
        Person.Mesh = NewPersonMesh();
        Person.Mesh->RegisterComponent();
    }
    const auto ActorRole = D.actorKey.first;
    // Both members can be on screen together. Keep the same face when
    // switching control in the flat, even for the unselected member.
    const bool Player = ActorRole == Dhaka::Role::Player || ActorRole == Dhaka::Role::Remote ||
        ActorRole == Dhaka::Role::Preview ||
        (ActorRole == Dhaka::Role::Family &&
         (D.actorKey.second == Game.household.selected || Leads.IsValidIndex(D.Id - 50))) ||
        (ActorRole == Dhaka::Role::Outing && D.actorKey.second == 0);
    const bool Lead = Player && Leads.IsValidIndex(D.Id - 50);
    if (!Person.Material || Player != Person.Player)
    {
        Person.Player = Player;
        Person.Material = UMaterialInstanceDynamic::Create(Player ? PlayerSkin.Get() : Skin.Get(), Person.Mesh);
        Person.Design = -1;
    }
    // The shared pose and deferred paths also need this frame's light.
    SetPaint(Person.Material);
    // A pooled mesh can change roles or finish an exchange this frame.
    // Only a visible cup drawn after both people can restore the shadow.
    if (Person.Saucer)
    {
        Person.Material->SetVectorParameterValue(TEXT("Saucer"), FLinearColor::Transparent);
        Person.Saucer = false;
    }
    auto* Mesh = Person.Mesh;
    const FTransform Previous = Mesh->GetComponentTransform();
    Mesh->SetWorldTransform(Transform);
    const int Design = D.Id - 50;
    const bool Layered = Streetwear[Design].IsValid() && Dhaka::Cast::streetLayers(ActorRole, D.castAge);
    auto* Outfit = Layered ? Streetwear[Design].Get() : (Lead ? Leads : Wardrobe)[Design].Get();
    const bool SameMesh = Mesh->GetSkeletalMeshAsset() == Outfit;
    const bool Changed = Fresh || Person.Design != D.Id || !SameMesh;
    if (Changed)
    {
        CSV_SCOPED_TIMING_STAT_GLOBAL(DhakaChangeOutfit);
        // Pool reuse must not carry over another walker's proportions or textile.
        const auto CrowdRole = D.actorKey.first;
        const bool Crowd = CrowdRole == Dhaka::Role::Walker || CrowdRole == Dhaka::Role::Resident ||
                           CrowdRole == Dhaka::Role::Shop || CrowdRole == Dhaka::Role::Customer ||
                           CrowdRole == Dhaka::Role::StreetLife;
        const uint32 Seed = Dhaka::weatherSeed(D.actorKey.second);
        const auto Trait = [Seed](uint32 Shift) { return float((Seed >> Shift) & 255) / 255.f; };
        Person.Material->SetVectorParameterValue(TEXT("Variation"), Crowd ?
            FLinearColor(Trait(0) - .5f, Trait(8) - .5f, Trait(16) - .5f, Trait(24)) :
            FLinearColor::Transparent);
        Person.Design = D.Id;
        if (!SameMesh)
            Mesh->SetSkeletalMesh(Outfit);
        Mesh->SetMaterial(0, Person.Material);
        if (Mesh->GetAnimClass() != PersonBlueprint.Get())
            Mesh->SetAnimInstanceClass(PersonBlueprint.Get());
        else if (SameMesh && !Person.Unused)
            // Only a previously drawn component can have a stale pose.
            Mesh->InitAnim(true);
        Person.Unused = false;
        Mesh->SetComponentTickEnabled(false);
        Mesh->SetVisibility(true);
    }
    // Reset pooled materials even on a same-design swap, before either
    // shared-pose fast path. A zero profile leaves player dyes intact.
    const int Age = OriginalPeople || Player ? 0 : D.castAge;
    if (GeneratedCast && (Changed || Person.CastAge != Age))
    {
        const auto T = Dhaka::Cast::traits(D.actorKey.second, Age, D.Id - 50);
        Person.CastAge = Age;
        Person.Stance = T.lean;
        Person.Build = T.build;
        Person.Material->SetVectorParameterValue(TEXT("Features"), FLinearColor(T.silver, T.brow, T.beard, T.maturity));
        Person.Material->SetVectorParameterValue(TEXT("Contour"), FLinearColor(T.jaw, T.frame, T.hairline, 0));
    }
    auto Color = [](Dhaka::Tint C) { return FColor(C.R, C.G, C.B, C.A); };
    uint64 Colors = (uint64(Color(D.Cloth).ToPackedRGBA()) << 32) | Color(D.Trim).ToPackedRGBA();
    if (Changed || Person.Colors != Colors)
    {
        Person.Material->SetVectorParameterValue(TEXT("Cloth"), FLinearColor::FromSRGBColor(Color(D.Cloth)));
        Person.Material->SetVectorParameterValue(TEXT("Trim"), FLinearColor::FromSRGBColor(Color(D.Trim)));
        Person.Colors = Colors;
    }
    auto* Anim = CastChecked<UDhakaAnim>(Mesh->GetAnimInstance());
    // Paired performances supply their own gestures. The looping StandTalk
    // arm sweep would otherwise play over the listener and serving poses.
    const auto Action = Motion.acting.paired && Motion.clip == Dhaka::Clip::StandTalk ?
                        Dhaka::Clip::Idle : Motion.clip;
    const bool NewAction = Changed || Anim->Action != int32(Action);
    // Keep movement and socket attachments at full rate. Stagger expensive
    // foot traces and bone evaluation for small background walkers.
    // Never defer two frames, a new outfit, a prop change or an interaction.
    const auto& Scene = Game.scene;
    const float Pending = Changed ? 0.f : Person.PendingPoseTime;
    Person.PendingPoseTime = 0;
    bool Background = false;
    const bool WasDistant = Person.WalkerPose != INDEX_NONE;
    int32 Pose = INDEX_NONE;
    bool Defer = false;
    const float Depth = (D.Origin - Scene.camera.Position).dot(Scene.camera.Forward);
    const float Span = 2 * Depth * FMath::Tan(FMath::DegreesToRadians(.5f * Scene.camera.Fov));
    const float Pixels = !Scene.camera.Ortho && Span > 0 ? Scene.screen.Y * 1.8f * D.Y.Y / Span : MAX_flt;
    const float Detail = Dhaka::Cast::detail(Pixels, Player);
    if (ActorRole == Dhaka::Role::Walker && !NewAction &&
        (Motion.clip == Dhaka::Clip::Walk || Motion.clip == Dhaka::Clip::Idle) &&
        Motion.carry == Person.Carry && Motion.bag == Person.Bag &&
        Game.menus.panel == Dhaka::Panel::None && !Scene.camera.Ortho)
    {
        Background = StreetLoad.busy && Pixels < 112;
        if (!WalkerPoses.IsEmpty())
            Pose = Dhaka::WalkerPoses::select(ActorRole, Motion, Pixels, WasDistant);
        Defer = !WasDistant && Pending == 0 && ((Scene.roadFrame + D.actorKey.second) & 1) &&
                Dhaka::deferWalkerPose(FApp::GetDeltaTime(), Scene.animationDt, Motion.phase - Anim->StrideTime,
                                       Pixels, StreetLoad.busy);
    }
    if (WasDistant != (Pose != INDEX_NONE))
    {
        // Fine finger, hair and fabric displacement is subpixel at this size.
        Mesh->SetEvaluateWorldPositionOffset(WasDistant);
        Mesh->SetForcedLOD(WasDistant ? 0 : 2);
        Mesh->UpdateLODStatus();
    }
    if (Pose != INDEX_NONE)
    {
        CSV_CUSTOM_STAT_GLOBAL(DhakaSharedPoses, 1, ECsvCustomStatOp::Accumulate);
        if (Person.WalkerPose != Pose)
            CastChecked<UDhakaPersonMesh>(Mesh)->PublishWalkerPose(WalkerPoses[Pose]);
        Person.WalkerPose = Pose;
        if (!WasDistant)
        {
            Person.Material->SetVectorParameterValue(TEXT("Expression"), FLinearColor::Transparent);
            Person.Expressive = false;
            Person.Material->SetVectorParameterValue(TEXT("HeadUp"), FLinearColor::Transparent);
            Person.Material->SetVectorParameterValue(TEXT("HeadSide"), FLinearColor::Transparent);
        }
        Person.Material->SetVectorParameterValue(TEXT("Gaze"), FLinearColor(0, 0, 0, 1 - Night));
        Person.Material->SetScalarParameterValue(TEXT("Wetness"), Motion.clothes.wet);
        Person.Material->SetScalarParameterValue(TEXT("Mud"), Motion.clothes.mud);
        return;
    }
    Person.WalkerPose = INDEX_NONE;
    if (Defer)
    {
        CSV_CUSTOM_STAT_GLOBAL(DhakaDeferredPoses, 1, ECsvCustomStatOp::Accumulate);
        Person.PendingPoseTime = Scene.animationDt;
        return;
    }
    Person.Carry = Motion.carry;
    Person.Bag = Motion.bag;
    Anim->Action = int32(Action);
    Anim->ActivityTime = Motion.activityTime;
    Anim->StrideTime = Motion.phase;
    using namespace Dhaka;
    auto& Body = Anim->Body;
    const FDhakaBody PreviousBody = Body;
    Body = {};
    Body.GeneratedCast = GeneratedCast;
    Body.Phase = Motion.phase;
    if (Motion.clip != Clip::Sit && Motion.clip != Clip::Pedal)
    {
        Body.Jog = Motion.jog;
        Body.Sprint = Motion.sprint;
        Body.Pivot = Motion.pivot;
        Body.Walk = Motion.walk;
        Body.Stairs = Motion.stairs;
    }
    if (Body.Stairs > 0)
    {
        for (int Side = 0; Side < 2; ++Side)
        {
            const auto Foot = Stairs::foot(Motion.origin, Motion.yaw, Motion.walk, Side);
            Body.Sole[Side] = Transform.InverseTransformPosition(
                100 * FVector(Foot.sole.Z, Foot.sole.X, Foot.sole.Y));
            // The sole is centred 4.7 cm in front of the ankle joint.
            Body.Sole[Side].X += 4.7;
        }
    }
    if (Motion.footing.active && Detail > 0)
    {
        Body.FootWeight = Detail * (1 - Motion.jog);
        Body.Bank = Motion.footing.bank * Detail;
        Body.Drive = Motion.footing.drive * Detail;
        for (int Side : {0, 1})
        {
            const auto& Foot = Motion.footing.feet[Side];
            const FVector Ground(-100. * Foot.point.Y, 100. * Foot.point.X, Transform.GetLocation().Z);
            Body.Ankle[Side] = Transform.InverseTransformPosition(Ground);
            Body.Ankle[Side].Z = 100 * Foot.lift;
            Body.FootYaw[Side] = FMath::DegreesToRadians(FMath::UnwindDegrees(Foot.yaw - Motion.yaw));
        }
    }
    Body.TurnPhase = Motion.turnPhase;
    Body.Blink = Motion.blink;
    Body.Lean = Motion.lean + Detail * (Motion.acting.lean + Dhaka::Cast::stance(Motion, Person.Stance));
    Body.Shift = Detail * Motion.acting.shift;
    // Keep the dish hand and the tea glass under prop IK. Walking pairs
    // already have a right-arm target and only need finger articulation.
    const bool FreeLeft = ActorRole == Role::Shop || ActorRole == Role::StreetLife;
    if ((Motion.clip == Clip::Sit || Motion.clip == Clip::StandTalk) &&
        (FreeLeft ? !Motion.bag : Motion.carry == Carry::None && !Motion.reach))
        Body.Gesture[FreeLeft ? 0 : 1] = Detail * Motion.acting.gesture;
    Body.Swing = Motion.swing;
    // At the transfer both partners turn slightly out towards the pavement.
    // Keep their gaze on the saucer as the wrists come together.
    const float Turn = GeneratedCast && ActorRole == Role::Shop && Motion.clip == Clip::StandTalk
                           ? (D.actorKey.second % 2 ? -.52f : .16f) * Motion.reach
                           : 0.f;
    Body.HeadYaw = Motion.headYaw + Turn;
    // The fitted heads sit chin-up on the shared neck. Correct their
    // resting angle on the joint so hair, earrings and the hands follow.
    const float ChinDrop = Lead ? (D.Id == 50 ? .079f : .105f) : 0.f;
    Body.HeadPitch = Motion.headPitch - ChinDrop;
    Body.EyeSide = FMath::Clamp(Motion.eyeSide + Turn * .46f, -.28f, .28f);
    Body.EyeUp = Motion.eyeUp;
    Body.Step = Motion.step;
    Body.Waving = GeneratedCast && Motion.clip == Clip::Wave;
    Body.Seated = GeneratedCast && Motion.clip == Clip::Sit;
    SetCarryTargets(Body, Motion.bag, Motion.carry);
    if (ActorRole == Dhaka::Role::Player && Motion.carry == Dhaka::Carry::Umbrella)
    {
        // Leave a clear strip towards the counter while the shoulder
        // camera tucks in. The prop still follows the posed wrist.
        const auto Right = Transform.GetRotation().UnrotateVector(Camera->GetActorRightVector());
        Body.Target[1] -= Right * (10 * Game.avatar.shoulderOffset * Game.avatar.shoulderTight);
    }
    if (Motion.carry == Carry::None && Motion.reach > 0)
    {
        Body.Grip[1] = Motion.reach;
        Body.Wiping = Motion.wiping;
        Body.PalmUp = ActorRole == Role::Shop && Motion.clip == Clip::StandTalk;
        Body.Wrist[1] = Body.PalmUp ? UE_DOUBLE_PI * .5 : 1.45;
        Body.Target[1] = FVector(Motion.hand.Z, Motion.hand.X, Motion.hand.Y) * 100;
        if (GeneratedCast && Body.Wiping)
            Body.Target[1] += FVector(-7, 0, 6);
    }
    // Raising the phone continues while the city clock is paused. Keep
    // contact targets locked through the stride once the hand has arrived.
    if (!Fresh && !WasDistant && Game.scene.frameDt > 0 && Motion.reach == 0)
    {
        double Weight = 1 - FMath::Exp(-17. * (Game.scene.frameDt + Pending));
        for (int Side = 0; Side < 2; ++Side)
        {
            if (!Body.Grip[Side])
            {
                Body.Target[Side] = PreviousBody.Target[Side];
                if (Side == 1)
                {
                    Body.Wiping = PreviousBody.Wiping;
                    Body.PalmUp = PreviousBody.PalmUp;
                }
                Body.Wrist[Side] = PreviousBody.Wrist[Side];
            }
            Body.Grip[Side] = FMath::Lerp(PreviousBody.Grip[Side], Body.Grip[Side], Weight);
        }
        Body.Phone = FMath::Lerp(PreviousBody.Phone, Body.Phone, float(Weight));
    }
    const bool Street = D.actorKey.first != Role::Family && D.actorKey.first != Role::Preview &&
                        !Game.avatar.inside && !Game.avatar.room &&
                        (D.actorKey.first != Role::Resident || Game.population.people[D.actorKey.second].activity == Travel);
    Person.Material->SetVectorParameterValue(TEXT("Wind"), (Street || ClothPreview) ? WindParameters() : FLinearColor::Transparent);
    Person.Material->SetScalarParameterValue(TEXT("FlowTime"), Game.scene.seconds);
    Person.Material->SetScalarParameterValue(TEXT("Wetness"), Motion.clothes.wet);
    Person.Material->SetScalarParameterValue(TEXT("Mud"), Motion.clothes.mud);
    const bool WasGrounded = Anim->Grounded;
    Anim->Grounded = Motion.clip != Clip::Pedal && Motion.clip != Clip::Sleep && Motion.recline < .01f;
    if (Anim->Grounded)
    {
        // The cycle passenger's local floor is the footboard. Projecting
        // through it onto the asphalt would also drag the hips off the seat.
        const bool LocalFloor = Body.Stairs > 0 || (Game.avatar.transfer && D.actorKey.first == Role::Player) ||
                                (Street && Motion.clip == Clip::Sit);
        const double Scale = Transform.GetScale3D().Z;
        const double Base = Transform.GetLocation().Z;
        const bool Reset =
            Changed || WasDistant || !WasGrounded || FVector::Dist(Previous.GetLocation(), Transform.GetLocation()) > 60 * Scale;
        const double Alpha = Reset ? 1 : 1 - FMath::Exp(-28. * (Game.scene.animationDt + Pending));
        for (int Side = 0; Side < 2; ++Side)
        {
            // An explicit floor moves and banks with the component. Never
            // filter the old road height into a seat or a stair target.
            auto& Contact = Anim->Contacts[Side];
            if (LocalFloor)
            {
                Contact = {};
                continue;
            }
            // Trace beneath the current plant, including the trailing foot
            // at a kerb. The previous graph sample is a frame behind.
            FVector Foot = Mesh->GetSocketLocation(Side ? TEXT("foot_r") : TEXT("foot_l"));
            if (Body.FootWeight > 0)
                Foot = FMath::Lerp(Foot, Transform.TransformPosition(Body.Ankle[Side]), Body.FootWeight);
            double Floor =
                Street ? 100 * Game.city.streetHeight({float(Foot.Y / 100), float(-Foot.X / 100)}) : Base;
            FVector Normal = FVector::UpVector;
            FVector Origin(Foot.X, Foot.Y, Base);
            FHitResult Hit;
            const FVector Offset(0, 0, Scale * 26);
            // For small background walkers the analytical street surface
            // already gives both foot heights. Trace the exact mesh nearby.
            if (!Background && WorldRoot->GetWorld()->LineTraceSingleByChannel(Hit, Origin + Offset, Origin - Offset,
                                                                ECC_Visibility) &&
                Hit.ImpactNormal.Z > .68 && (!Street || Hit.ImpactPoint.Z >= Floor))
            {
                Floor = Hit.ImpactPoint.Z;
                Normal = Hit.ImpactNormal;
            }
            // Filter in world space. Stepping onto a curb moves the component
            // immediately, while the trailing foot can still be on the road.
            const double OldFloor = Previous.GetLocation().Z + Contact.Height * Previous.GetScale3D().Z;
            const FVector OldNormal = Previous.TransformVectorNoScale(Contact.Normal);
            Contact.Height = FMath::Clamp((FMath::Lerp(OldFloor, Floor, Alpha) - Base) / Scale, -24., 24.);
            Contact.Normal = Transform.InverseTransformVectorNoScale(FMath::Lerp(OldNormal, Normal, Alpha)).GetSafeNormal();
        }
    }
    // Drive once from simulation time, before reading hand sockets for props.
    float Delta =
        (ActorRole == Role::Player || (ActorRole == Role::Family && Game.household.solo() && Game.avatar.home.hall())) &&
        Game.scene.frameDt > 0 ? Game.scene.frameDt : Game.scene.animationDt + Pending;
    // A rider can appear already aboard, including while the clock is
    // paused. Complete the graph's .38 s blend before the first draw so
    // a recycled standing pose cannot intersect the canopy. Keep the
    // ordinary blend for a passenger actually climbing onto the bench.
    if (Street && NewAction && (Motion.clip == Clip::Pedal || Motion.clip == Clip::Sit) &&
        !(Game.avatar.transfer && ActorRole == Role::Player))
        Delta = .4f;
    // A newly visible guard or walking pair may reuse a seated component.
    // Settle its initial pose without skipping later waves and changes of pace.
    if (Fresh && ActorRole == Role::StreetLife)
        Delta = .4f;
    if (WasDistant && !Changed && !NewAction)
        Delta = .4f;
    // Component ticking is disabled. Consume the renderer's screen-size
    // selection here before refreshing the bones for the selected LOD.
    if (StreetPass == 40 && (ActorRole == Role::Resident || ActorRole == Role::Customer))
    {
        const int Shot = (SmokeFrame - 1) / BuildingFrames + 1;
        Mesh->SetForcedLOD(Shot == 10 ? 2 : Shot == 11 ? 1 : 0);
        if (SmokeFrame % BuildingFrames == 0 && Shot <= 11)
            UE_LOG(LogTemp, Display, TEXT("G40 view %d resident %d design %d age %d pixels %.1f detail %.3f LOD %d seated %d"),
                   Shot, D.actorKey.second, D.Id - 50, D.castAge, Pixels, Detail, Mesh->GetForcedLOD(), int(Body.Seated));
    }
    if (StreetPass == 41 && SmokeFrame % BuildingFrames == 0)
        UE_LOG(LogTemp, Display, TEXT("G41 view %d actor %d design %d layers %d bag %d umbrella %d phase %.2f"),
               SmokeFrame / BuildingFrames, D.actorKey.second, Design, int(Layered), int(Motion.bag),
               int(Motion.carry == Carry::Umbrella), Motion.phase);
    if (RigPreview && ActorRole == Role::Resident)
    {
        const int Shot = (SmokeFrame - 1) / 20;
        // Pin each LOD in the last pair for a like-for-like silhouette comparison.
        Mesh->SetForcedLOD(Shot == 4 ? 2 : Shot == 5 ? 1 : 0);
        if (SmokeFrame % 20 == 16)
            UE_LOG(LogTemp, Display, TEXT("Dhaka G26 shot %d resident %d design %d pixels %.1f detail %.3f LOD %d"),
                   Shot, D.actorKey.second, D.Id - 50, Pixels, Detail, Mesh->GetForcedLOD());
    }
    Mesh->UpdateLODStatus();
    Mesh->TickAnimation(Delta, false);
    Mesh->RefreshBoneTransforms();
    if (AnimationPreview && ActorRole == Role::Family && Motion.clip == Clip::Walk)
    {
        if (Body.Stairs == 1)
        {
            for (int Side = 0; Side < 2; ++Side)
            {
                const auto Foot = Stairs::foot(Motion.origin, Motion.yaw, Motion.walk, Side);
                if (!Foot.planted)
                    continue;
                const auto Ankle = Mesh->GetSocketTransform(Side ? TEXT("foot_r") : TEXT("foot_l"));
                const FVector Actual = Ankle.TransformPosition(FVector(-4.7, 0, -8.9));
                const FVector Wanted = FVector(Foot.sole.Z, Foot.sole.X, Foot.sole.Y) * 100;
                const double Miss = FVector::Dist(Actual, Wanted);
                UE_LOG(LogTemp, Display, TEXT("Dhaka tread: foot %d, centre %.2f cm, miss %.3f cm"), Side, Actual.X, Miss);
                if (!(Miss < .5))
                    UE_LOG(LogTemp, Error, TEXT("Dhaka stair contact check failed"));
            }
        }
        else if (Replay.elapsed >= 148 && Replay.elapsed < 170)
        {
            const double Hip = Mesh->GetSocketTransform(TEXT("pelvis"), RTS_Component).GetLocation().Z;
            UE_LOG(LogTemp, Display, TEXT("Dhaka walk: pelvis %.2f cm"), Hip);
            for (int Side : {0, 1})
            {
                const auto& Step = Motion.footing.feet[Side];
                if (!Motion.footing.active || Step.airborne || Body.Stairs > 0)
                    continue;
                const auto Ankle = Mesh->GetSocketTransform(Side ? TEXT("foot_r") : TEXT("foot_l"));
                const FVector Actual = Ankle.GetLocation();
                const double Miss = FVector::Dist2D(Actual, FVector(-100. * Step.point.Y, 100. * Step.point.X, 0));
                UE_LOG(LogTemp, Display, TEXT("Dhaka level: frame %d foot %d xy %.3f %.3f miss %.3f cm"),
                       SmokeFrame, Side, Actual.X, Actual.Y, Miss);
            }
        }
    }
    if (((FleetPreview && SmokeFrame == 139) || (AnimationPreview && ActorRole == Role::Player && Street)) &&
        Motion.clip == Clip::Sit)
    {
        const double Hip = Mesh->GetSocketTransform(TEXT("pelvis"), RTS_Component).GetLocation().Z;
        const FVector Foot = Mesh->GetSocketTransform(TEXT("foot_l"), RTS_Component).GetLocation();
        UE_LOG(LogTemp, Display, TEXT("Dhaka cycle seat: pelvis %.1f cm, ankle %s"), Hip, *Foot.ToString());
        if (Hip < 46 || Hip > 64 || Foot.X > -25 || FMath::Abs(Foot.Z - 10) > 5)
            UE_LOG(LogTemp, Error, TEXT("Dhaka passenger missed the bench or footboard"));
    }

    // A pooled hand may still have the previous actor's grip, even
    // after a run of shared poses where displacement was disabled.
    if (GeneratedCast)
    {
        const float YawDelta = FMath::UnwindDegrees(Transform.Rotator().Yaw - Previous.Rotator().Yaw);
        Person.TurnLag = Changed || WasDistant ? 0.f :
            Dhaka::Cast::turnLag(Person.TurnLag, YawDelta, Scene.frameDt + Pending);
        const FVector Width = Transform.GetScaledAxis(EAxis::Y) * Person.Build;
        Person.Material->SetVectorParameterValue(TEXT("ChestWidth"), FLinearColor(Width.X, Width.Y, Width.Z, 0));
        const FVector Lateral = Transform.GetUnitAxis(EAxis::Y) * Dhaka::Cast::fabricFreedom(Motion);
        Person.Material->SetVectorParameterValue(TEXT("ClothSide"),
            FLinearColor(Lateral.X, Lateral.Y, Lateral.Z, Person.TurnLag));
        auto FingerPose = [&](int Side, FName Joint, FName Palm, FName Up, FName Curls)
        {
            const bool Open = Side && (Body.Wiping || ActorRole == Role::Shop || Motion.clip == Clip::Order);
            const bool TalkingWalk = Side && Motion.clip == Clip::Walk && Motion.acting.paired &&
                                     Motion.carry == Carry::None && !Body.Wiping;
            const float Gesture = TalkingWalk ? Detail * Motion.acting.gesture : Body.Gesture[Side];
            const auto Fingers = Gesture > 0 || TalkingWalk ? Dhaka::Cast::gesture(Gesture) :
                Dhaka::Cast::fingers(Side, Motion.carry, Body.Grip[Side], Open, Body.Waving, Motion.activityTime) * Detail;
            const bool Active = FMath::Abs(Fingers.thumb) > .001f || Fingers.spread > .001f;
            if (!Active && !Person.Flexed[Side])
                return;
            Person.Flexed[Side] = Active;
            const FTransform Hand = Mesh->GetSocketTransform(Joint);
            const FVector Inward = Hand.GetScaledAxis(EAxis::Y) * (Side ? -1. : 1.);
            const FVector Vertical = Hand.GetScaledAxis(EAxis::Z);
            Person.Material->SetVectorParameterValue(Palm, FLinearColor(Inward.X, Inward.Y, Inward.Z, Fingers.thumb));
            Person.Material->SetVectorParameterValue(Up, FLinearColor(Vertical.X, Vertical.Y, Vertical.Z, Fingers.spread));
            Person.Material->SetVectorParameterValue(Curls, FLinearColor(Fingers.index, Fingers.middle, Fingers.ring, Fingers.little));
        };
        FingerPose(0, TEXT("hand_l"), TEXT("LeftPalm"), TEXT("LeftUp"), TEXT("LeftFingers"));
        FingerPose(1, TEXT("hand_r"), TEXT("RightPalm"), TEXT("RightUp"), TEXT("RightFingers"));
    }

    // Drive only the selected speaker's mouth from the dialogue playhead.
    const auto& TargetPerson = Game.actions.menu.target;
    bool Conversation = Game.menus.panel == Panel::Interact &&
                        (TargetPerson.kind == Target::Walker || TargetPerson.kind == Target::Resident);
    float Mouth = Conversation && ActorRole == Role::Player ? 0.f : Motion.speech;
    if ((D.actorKey == ActorKey{Role::Outing, 1} && Game.menus.panel == Panel::Encounter) ||
        (Conversation && D.actorKey == TargetPerson.speaker))
    {
        const auto& Voice = Sounds[Dhaka::Audio::Neighbour];
        int32 Samples = Voice.PCM.Num() / 2;
        int32 Begin = FMath::Clamp(Samples - FMath::RoundToInt(Voice.Seconds * 44100), 0, Samples);
        int32 End = FMath::Min(Samples, Begin + 1764);
        double Energy = 0;
        for (int32 I = Begin; I < End; ++I)
        {
            int16 Sample;
            FMemory::Memcpy(&Sample, Voice.PCM.GetData() + I * 2, sizeof(Sample));
            Energy += double(Sample) * Sample;
        }
        Mouth = FMath::Clamp((FMath::Sqrt(Energy / FMath::Max(1, End - Begin)) - 160.) / 3800., 0., 1.);
    }
    const auto Head = Mesh->GetSocketTransform(TEXT("head"));
    auto Direction = [&](EAxis::Type Axis, float Value)
    {
        FVector V = Head.GetScaledAxis(Axis);
        return FLinearColor(V.X, V.Y, V.Z, Value);
    };
    float Smile = Motion.smile, Blink = Motion.blink, Glance = Body.EyeSide;
    if (ExpressionPreview && (Lead || GeneratedCast) && SmokeFrame > 0)
    {
        // Exercise the endpoints with the usual animated mesh and lights.
        const int Expression = ((SmokeFrame - 1) / 20) % 4;
        Smile = Expression == 0 ? 1.f : .1f;
        Blink = Expression == 2 ? 1.f : 0.f;
        Glance = Expression == 1 ? -.28f : 0.f;
        Mouth = Expression == 3 ? .85f : 0.f;
    }
    if (GeneratedCast && (Detail > 0 || Person.Expressive))
    {
        const auto Face = Dhaka::Cast::expression(Smile, Mouth, Glance, Blink, Motion.acting.brow);
        Person.Material->SetVectorParameterValue(TEXT("Expression"),
            FLinearColor(Face.leftBrow, Face.rightBrow, Face.squint, Face.jaw) * Detail);
        Person.Expressive = Detail > 0;
    }
    if (AnimationPreview && Motion.clip == Clip::Sit && Motion.acting.paired &&
        (ActorRole == Role::Player || ActorRole == Role::Customer))
    {
        const auto Hand = Mesh->GetSocketTransform(TEXT("hand_r"), RTS_Component).GetLocation();
        UE_LOG(LogTemp, Display, TEXT("Dhaka dinner: frame %d guest %d voice %.3f brow %.3f nod %.3f hand %.2f"),
               SmokeFrame, int(ActorRole == Role::Customer), Mouth, Motion.acting.brow, -Body.HeadPitch, Hand.Z);
    }
    Person.Material->SetVectorParameterValue(TEXT("HeadUp"), Direction(EAxis::Z, Mouth));
    Person.Material->SetVectorParameterValue(TEXT("HeadSide"), Direction(EAxis::Y, Smile));
    Person.Material->SetVectorParameterValue(TEXT("Motion"),
        FLinearColor(Motion.phase, GeneratedCast ? Motion.walk * (1 + Motion.jog + Motion.sprint) :
                                            (Motion.clip == Clip::Walk ? 1 + Motion.jog + Motion.sprint : 0),
                     Transform.GetScale3D().Z, Detail));
    // Keep the same gaze in close-ups and gameplay. Compensate for the
    // new resting pitch so the eyes still settle on the action.
    if (Lead || GeneratedCast)
    {
        const float Up = Motion.eyeUp + ChinDrop * .86f;
        // The alpha channel dims the eye reflection and skin fill at night.
        const float Daylight = Game.avatar.inside && Game.household.blackout() ? 0.f : 1.f - Night;
        Person.Material->SetVectorParameterValue(TEXT("Gaze"),
            FLinearColor(Glance, Up, Blink, Daylight));
    }
    auto Shade = FLinearColor::FromSRGBColor(Color(rgb(Dhaka::Cast::HairDyes[Motion.hair], Motion.hair ? 255 : 0)));
    Person.Material->SetVectorParameterValue(TEXT("Hair"), Shade);
}

// Exercise the cooked AnimGraph on a real visibility trace. A tilted step
// under the right foot must not raise the planted left foot.
void FDhakaStage::CheckAnimation()
{
    auto* Step = NewObject<UBoxComponent>(WorldRoot);
    Step->SetBoxExtent(FVector(40, 7, 2));
    Step->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Step->SetCollisionResponseToAllChannels(ECR_Ignore);
    Step->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    const FVector Base(-160000, -160000, 100 * Dhaka::TerrainHeight);
    const FRotator Slope(10, 0, 0);
    Step->SetWorldLocationAndRotation(Base + FVector(0, 10, 10), Slope);
    Step->RegisterComponent();

    Dhaka::Draw Probe{};
    Probe.Id = 50;
    Probe.actorKey = {Dhaka::Role::Player, -1};
    auto& State = Game.scene.animations[Probe.actorKey];
    State.clip = Dhaka::Clip::Idle;
    Game.scene.animationDt = 1.f / 30;
    DrawPerson(Probe, FTransform(Base));
    auto* Mesh = People.at(Probe.actorKey).Mesh;
    auto Socket = [&](FName Name) { return Mesh->GetSocketTransform(Name, RTS_Component); };
    double Left = Socket(TEXT("foot_l")).GetLocation().Z;
    double Right = Socket(TEXT("foot_r")).GetLocation().Z;
    double Alignment = Socket(TEXT("foot_r")).GetUnitAxis(EAxis::Z).Dot(Slope.RotateVector(FVector::UpVector));
    DrawPerson(Probe, FTransform(Base + FVector(0, 0, 8)));
    const double Drift = FMath::Abs(Socket(TEXT("foot_l")).GetLocation().Z + 8 - Left);
    Step->DestroyComponent();
    State.clip = Dhaka::Clip::Walk;
    for (int I = 0; I < 12; ++I)
        DrawPerson(Probe, FTransform(Base));
    auto Start = Socket(TEXT("foot_l")).GetLocation();
    State.phase = .25f;
    DrawPerson(Probe, FTransform(Base));
    double Swing = FVector::Distance(Start, Socket(TEXT("foot_l")).GetLocation());
    UE_LOG(LogTemp, Display,
           TEXT("Dhaka ABP test: feet %.2f / %.2f cm, slope alignment %.5f, drift %.2f cm, stride %.2f cm"), Left,
           Right, Alignment, Drift, Swing);
    if (FMath::Abs(Left - 8.9) > 1 || Right - Left < 9 || Alignment < .996 || Drift > .5 || Swing < 20)
        UE_LOG(LogTemp, Error, TEXT("Dhaka Animation Blueprint or terrain IK check failed"));
    // Sample the actual graph after the transition, including the cooked clips.
    auto Gesture = [&](Dhaka::Clip Clip, float Time, FName Bone)
    {
        State.clip = Clip;
        State.activityTime = Time;
        for (int I = 0; I < 8; ++I)
            DrawPerson(Probe, FTransform(Base));
        return Socket(Bone);
    };
    using Dhaka::Clip;
    const auto Hand = Gesture(Clip::Wave, .62f, TEXT("hand_r")).GetLocation();
    const auto Look = Gesture(Clip::CheckRoad, .2f, TEXT("head")).GetUnitAxis(EAxis::X);
    const auto Other = Gesture(Clip::CheckRoad, .55f, TEXT("head")).GetUnitAxis(EAxis::X);
    const auto Lean = Gesture(Clip::Browse, 1.f, TEXT("head")).GetUnitAxis(EAxis::X);
    const auto Reach = Gesture(Clip::Order, .8f, TEXT("hand_r")).GetLocation();
    UE_LOG(LogTemp, Display, TEXT("Dhaka gestures: wave %.1f cm, scan %.2f, lean %.2f, reach %.1f cm"),
           Hand.Z, Look.Dot(Other), Lean.Z, -Reach.X);
    if (Hand.Z < 145 || Look.Dot(Other) > .6 || FMath::Abs(Lean.Z) < .12 || Reach.X > -32)
        UE_LOG(LogTemp, Error, TEXT("Dhaka gesture playback check failed"));
    State.carry = Dhaka::Carry::Phone;
    State.bag = true;
    State.blink = 1;
    const FVector Phone = Gesture(Clip::Idle, 0, TEXT("hand_r")).GetLocation();
    const double Bag = Socket(TEXT("hand_l")).GetLocation().Y;
    const double Eyes = Socket(TEXT("eyes")).GetScale3D().Z;
    auto CheckGrip = [&](float LeftAmount, float RightAmount)
    {
        if (!GeneratedCast)
            return;
        FLinearColor L, R, Curls;
        auto* Paint = People.at(Probe.actorKey).Material;
        if (!Paint->GetVectorParameterValue(FMaterialParameterInfo(TEXT("LeftPalm")), L) ||
            !Paint->GetVectorParameterValue(FMaterialParameterInfo(TEXT("RightPalm")), R) ||
            !Paint->GetVectorParameterValue(FMaterialParameterInfo(TEXT("RightFingers")), Curls) ||
            !Curls.Equals(RightAmount != 0 ? FLinearColor(.5f, .68f, .74f, .87f) : FLinearColor::Transparent) ||
            !FMath::IsNearlyEqual(L.A, LeftAmount) || !FMath::IsNearlyEqual(R.A, RightAmount))
            UE_LOG(LogTemp, Error, TEXT("Dhaka finger pose check failed"));
    };
    CheckGrip(.88f, -.385f);
    State.carry = Dhaka::Carry::None;
    State.bag = false;
    State.jog = State.sprint = 1;
    State.phase = .4f;
    const double Lift = Gesture(Clip::Walk, 0, TEXT("foot_l")).GetLocation().Z;
    CheckGrip(0, 0);
    UE_LOG(LogTemp, Display, TEXT("Dhaka body: phone %s, bag %.1f, eyes %.2f, sprint lift %.1f"),
           *Phone.ToString(), Bag, Eyes, Lift);
    if (FVector::Dist(Phone, FVector(-35, 12, 129)) > 2 || Bag > -32 || Eyes > .1 || Lift < 27)
        UE_LOG(LogTemp, Error, TEXT("Dhaka hand IK, blink or sprint check failed"));
    State.jog = State.sprint = State.blink = 0;
    State.headYaw = .55f;
    State.eyeSide = -.23f;
    State.reach = 1;
    State.wiping = true;
    State.hand = {.04f, .19f, -.155f};
    const auto Head = Gesture(Clip::Idle, 0, TEXT("head"));
    const FVector Gaze = Head.InverseTransformPosition(Socket(TEXT("eyes")).GetLocation());
    const FVector Brow = Head.InverseTransformPosition(Socket(TEXT("hand_r")).GetLocation());
    UE_LOG(LogTemp, Display, TEXT("Dhaka expression: head %.2f, eye offset %.2f cm, wipe %s"),
           Head.GetUnitAxis(EAxis::X).Y, Gaze.Y, *Brow.ToString());
    const FVector WipeTarget = GeneratedCast ? FVector(-22.5, 4, 25) : FVector(-15.5, 4, 19);
    if (Head.GetUnitAxis(EAxis::X).Y < .25 || Gaze.Y > -.15 || FVector::Dist(Brow, WipeTarget) > 2)
        UE_LOG(LogTemp, Error, TEXT("Dhaka gaze or forehead reach check failed"));
    if (GeneratedCast || !Leads.IsEmpty())
    {
        // Switch outfits on one component and check the cooked gaze parameter.
        State.blink = .75f;
        for (int Design : {1, 2, 0})
        {
            Probe.Id = 50 + Design;
            DrawPerson(Probe, FTransform(Base));
            auto* Expected = GeneratedCast || Design == 2 ? Wardrobe[Design].Get() : Leads[Design].Get();
            auto* Material = People.at(Probe.actorKey).Material;
            FLinearColor Value;
            const bool HasGaze = GeneratedCast || Design < 2;
            if (Mesh->GetSkeletalMeshAsset() != Expected || Mesh->GetMaterial(0) != Material ||
                (HasGaze && (!Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Gaze")), Value) ||
                             !FMath::IsNearlyEqual(Value.R, State.eyeSide) ||
                             !FMath::IsNearlyEqual(Value.B, State.blink))))
                UE_LOG(LogTemp, Error, TEXT("Dhaka lead mesh or eye control check failed for %d"), Design);
        }
    }
    Mesh->DestroyComponent();
    People.erase(Probe.actorKey);
    Game.scene.animations.erase(Probe.actorKey);
    if (!WalkerPoses.IsEmpty())
    {
        // Exercise the actual cooked socket transforms and a return to the
        // full graph, including the forced mesh and material state.
        TGuardValue<Dhaka::Camera> View(Game.scene.camera, {{}, {0, 0, 1}, {0, 1, 0}, 45, 0, 0, 0});
        TGuardValue<Dhaka::V2> Screen(Game.scene.screen, {1440, 900});
        TGuardValue<Dhaka::Panel> Menu(Game.menus.panel, Dhaka::Panel::None);
        Probe.actorKey = {Dhaka::Role::Walker, -1};
        Probe.Y = {0, .195f, 0};
        Probe.Origin = {0, 0, 8};
        auto& Walker = Game.scene.animations[Probe.actorKey];
        Walker.clip = Clip::Walk;
        Walker.walk = 1;
        Walker.carry = Dhaka::Carry::Umbrella;
        Walker.bag = true;
        DrawPerson(Probe, FTransform(Base));
        auto& Person = People.at(Probe.actorKey);
        Mesh = Person.Mesh;
        DrawPerson(Probe, FTransform(Base));
        const auto Foot = Socket(TEXT("foot_l")).GetLocation();
        Walker.phase = .25f;
        DrawPerson(Probe, FTransform(Base));
        if (Person.WalkerPose == INDEX_NONE || Mesh->GetForcedLOD() != 2 || Mesh->EvaluateWorldPositionOffset() ||
            FVector::Dist(Foot, Socket(TEXT("foot_l")).GetLocation()) < 20 ||
            FVector::Dist(Socket(TEXT("hand_r")).GetLocation(), FVector(-23, 23, 116)) > 2 ||
            Socket(TEXT("hand_l")).GetLocation().Y > -32)
            UE_LOG(LogTemp, Error, TEXT("Dhaka distant stride or grip check failed"));
        Probe.Origin.Z = 1.5f;
        Walker.phase = .5f;
        Walker.smile = .5f;
        DrawPerson(Probe, FTransform(Base));
        FLinearColor Digits, Face;
        if (!Person.Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("RightFingers")), Digits) ||
            !Digits.Equals(FLinearColor(.85f, .98f, 1, .94f)) ||
            !Person.Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Expression")), Face) ||
            !FMath::IsNearlyEqual(Face.B, .5f))
            UE_LOG(LogTemp, Error, TEXT("Dhaka nearby finger or cheek controls failed"));
        if (Person.WalkerPose != INDEX_NONE || Mesh->GetForcedLOD() || !Mesh->EvaluateWorldPositionOffset() ||
            CastChecked<UDhakaAnim>(Mesh->GetAnimInstance())->StrideTime != .5f)
            UE_LOG(LogTemp, Error, TEXT("Dhaka nearby animation restoration failed"));
        Mesh->DestroyComponent();
        People.erase(Probe.actorKey);
        Game.scene.animations.erase(Probe.actorKey);
    }
    Game.scene.animationDt = 0;
}
