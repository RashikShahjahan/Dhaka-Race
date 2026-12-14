#include "DhakaAnim.h"
#include "Animation/AnimInstanceProxy.h"
#include "TwoBoneIK.h"

void FAnimNode_DhakaFeet::Initialize_AnyThread(const FAnimationInitializeContext& Context)
{
    Source.Initialize(Context);
}

void FAnimNode_DhakaFeet::CacheBones_AnyThread(const FAnimationCacheBonesContext& Context)
{
    Source.CacheBones(Context);
}

void FAnimNode_DhakaFeet::Update_AnyThread(const FAnimationUpdateContext& Context)
{
    GetEvaluateGraphExposedInputs().Execute(Context);
    Source.Update(Context);
}

void FAnimNode_DhakaFeet::PreUpdate(const UAnimInstance* Instance)
{
    const auto* Anim = Cast<UDhakaAnim>(Instance);
    Grounded = Anim && Anim->Grounded;
    if (Grounded)
        for (int Side = 0; Side < 2; ++Side)
            Contacts[Side] = Anim->Contacts[Side];
}

void FAnimNode_DhakaFeet::Evaluate_AnyThread(FPoseContext& Output)
{
    Source.Evaluate(Output);
    if (!Grounded || Strength <= 0)
        return;
    // The shared skeleton has a non-moving root, then pelvis, spine, arms and legs.
    const auto& Bones = Output.Pose.GetBoneContainer();
    if (Bones.GetSkeletonAsset()->GetReferenceSkeleton().GetNum() < 17)
        return;
    auto Index = [&](int Bone) { return Bones.GetCompactPoseIndexFromSkeletonIndex(Bone + 1); };
    for (int Id : {0, 10, 11, 12, 13, 14, 15})
        if (!Index(Id).IsValid())
            return;
    const double Lower = FMath::Clamp(FMath::Min(Contacts[0].Height, Contacts[1].Height), -24., 18.) * Strength;
    Output.Pose[Index(0)].AddToTranslation(FVector(0, 0, Lower));
    FCSPose<FCompactPose> Pose;
    Pose.InitPose(Output.Pose);
    for (int Side = 0; Side < 2; ++Side)
    {
        const auto Thigh = Index(10 + Side), Shin = Index(12 + Side), Foot = Index(14 + Side);
        auto A = Pose.GetComponentSpaceTransform(Thigh);
        auto B = Pose.GetComponentSpaceTransform(Shin);
        auto C = Pose.GetComponentSpaceTransform(Foot);
        FVector Target = C.GetTranslation();
        const double Clearance = Target.Z - Lower - AnkleHeight;
        const double Plant = 1 - FMath::SmoothStep(1., 10., Clearance);
        // The pelvis already contributed Lower to this ankle. Apply only the
        // remainder, including at partial IK strength, and retain swing height.
        const double Delta = Strength * (Contacts[Side].Height - FMath::Min(Clearance, 0.)) - Lower;
        Target.Z += Delta;
        const FVector Pole = A.GetTranslation() + FVector(-100, Side ? 4 : -4, 0);
        const FQuat Tilt = FQuat::FindBetweenNormals(FVector::UpVector, Contacts[Side].Normal);
        const FQuat Shoe = FQuat::Slerp(FQuat::Identity, Tilt, Plant * Strength) * C.GetRotation();
        if (FMath::Abs(Delta) > .01)
            AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Target, false, 1., 1.);
        C.SetRotation(Shoe);
        Pose.SetComponentSpaceTransform(Thigh, A);
        Pose.SetComponentSpaceTransform(Shin, B);
        Pose.SetComponentSpaceTransform(Foot, C);
    }
    FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Pose), Output.Pose);
}
