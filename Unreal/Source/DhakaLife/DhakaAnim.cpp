#include "DhakaAnim.h"
#include "Animation/AnimInstanceProxy.h"
#include "TwoBoneIK.h"
#include "Proportions.h"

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
    Body = Anim ? Anim->Body : FDhakaBody{};
    if (Grounded)
        for (int Side = 0; Side < 2; ++Side)
            Contacts[Side] = Anim->Contacts[Side];
}

void FAnimNode_DhakaFeet::Evaluate_AnyThread(FPoseContext& Output)
{
    Source.Evaluate(Output);
    // The shared skeleton has a non-moving root, then pelvis, spine, arms and legs.
    const auto& Bones = Output.Pose.GetBoneContainer();
    if (Bones.GetSkeletonAsset()->GetReferenceSkeleton().GetNum() < 17)
        return;
    auto Index = [&](int Bone) { return Bones.GetCompactPoseIndexFromSkeletonIndex(Bone + 1); };
    for (int Id = 0; Id < 16; ++Id)
        if (!Index(Id).IsValid())
            return;
    // Seat the new head and sleeves before IK, also when reclining or
    // pedalling. Only the joint origins change. Arm lengths stay intact.
    if (Body.GeneratedCast)
    {
        Output.Pose[Index(2)].AddToTranslation(FVector(0, 0, -Dhaka::Proportions::NeckDrop));
        for (int Arm : {4, 5})
            Output.Pose[Index(Arm)].AddToTranslation(FVector(0, 0, -Dhaka::Proportions::ShoulderDrop));
    }
    Output.Pose[Index(3)].SetScale3D(FVector(1, 1, 1 - .965 * Body.Blink));
    if (!Grounded)
        return;
    // The walk sequence remains the base. A shorter support interval gives
    // running a flight phase, with one continuous phase through both blends.
    const double Run = Body.Jog, Fast = Body.Sprint;
    const double Turn = FMath::Abs(Body.Pivot);
    const double Wave = FMath::Sin(2 * UE_DOUBLE_PI * Body.Phase);
    const double Bounce = Wave * Wave;
    const double Walk = Body.Walk * (1 - Run);
    const double Stair = Body.Stairs * Strength;
    auto& Hips = Output.Pose[Index(0)];
    auto Pelvis = Hips.GetTranslation();
    // Soften the baked 7.1 cm bounce to 4.3 cm. Ease into the passing
    // pose over the support foot and let the shoulders follow slightly later.
    const double StartHeight = Pelvis.Z;
    Pelvis.Z -= 2.8 * (1 - Bounce) * Walk;
    if (Stair > 0)
    {
        double Height = FMath::Lerp(87., 74. - 3. * Bounce, double(Body.Walk));
        for (int Side = 0; Side < 2; ++Side)
        {
            // Leave a little knee bend even when the downhill heel lands.
            const FVector& Sole = Body.Sole[Side];
            const double Across = Sole.Y - Pelvis.Y - (Side ? 9.3 : -9.3);
            const double Drop = FMath::Sqrt(FMath::Max(0., 82. * 82. - Sole.X * Sole.X - Across * Across));
            Height = FMath::Min(Height, Sole.Z + AnkleHeight + Drop);
        }
        Pelvis.Z = FMath::Lerp(Pelvis.Z, Height, Stair);
    }
    const double HipShift = Pelvis.Z - StartHeight;
    Pelvis.Z = FMath::Lerp(Pelvis.Z, 84. + (7 + Fast * 3) * Bounce, Run) - Body.Step * 5;
    Pelvis.Y += 2.6 * Body.Pivot * FMath::Cos(2 * UE_DOUBLE_PI * Body.TurnPhase);
    const double FootWeight = Body.FootWeight * Strength;
    Pelvis.Y += (Body.Seated ? 0. : 2.5 * Body.Shift) - 2.2 * Body.Bank;
    if (FootWeight > 0)
    {
        // Keep a little bend in each knee at heel strike and while braking.
        // Account for the pelvis rotation and the two different floor heights.
        const double Floor = FMath::Min(Contacts[0].Height, Contacts[1].Height);
        double Height = Pelvis.Z;
        for (int Side : {0, 1})
        {
            const auto Hip = Hips.GetRotation().RotateVector(Output.Pose[Index(10 + Side)].GetTranslation());
            const FVector Gap = Body.Ankle[Side] - Pelvis - Hip;
            const double Drop = FMath::Sqrt(FMath::Max(0., 83.4 * 83.4 - Gap.SizeSquared2D()));
            Height = FMath::Min(Height, Body.Ankle[Side].Z + AnkleHeight + Drop - Hip.Z +
                                        Contacts[Side].Height - Floor);
        }
        // A sudden reversal can put the swinging ankle out of reach.
        // Let the leg extend instead of dragging the hips down with it.
        Pelvis.Z = FMath::Lerp(Pelvis.Z, FMath::Max(Height, 77.), FootWeight * (1 - Stair));
    }
    Hips.SetTranslation(Pelvis);
    auto Rotate = [&](int Bone, FVector Axis, double Angle)
    {
        auto& Local = Output.Pose[Index(Bone)];
        Local.SetRotation((FQuat(Axis, Angle) * Local.GetRotation()).GetNormalized());
    };
    Rotate(1, FVector::RightVector, -.13 * Run - .16 * Fast - .18 * Body.Step);
    if (Walk > 0)
    {
        const double Roll = .034 * Walk * FMath::Cos(2 * UE_DOUBLE_PI * Body.Phase - .38);
        Rotate(1, FVector::ForwardVector, Roll);
        Rotate(2, FVector::ForwardVector, -.72 * Roll);
    }
    Rotate(2, FVector::RightVector, .07 * Run + .09 * Fast - .23 * Body.Phone);
    Rotate(1, FVector::UpVector, .12 * Body.Pivot);
    Rotate(2, FVector::UpVector, .23 * Body.Pivot);
    const double Roll = .082 * Body.Bank - .055 * Body.Shift;
    Rotate(1, FVector::ForwardVector, Roll);
    Rotate(2, FVector::ForwardVector, -.72 * Roll);
    Rotate(1, FVector::RightVector, -Body.Lean - .18 * Body.Drive);
    Rotate(2, FVector::RightVector, Body.HeadPitch + .66 * Body.Lean);
    Rotate(2, FVector::UpVector, Body.HeadYaw);
    Output.Pose[Index(3)].AddToTranslation(FVector(0, Body.EyeSide, Body.EyeUp));
    Rotate(4, FVector::RightVector, -Wave * Body.Swing);
    Rotate(5, FVector::RightVector, Wave * Body.Swing);
    const double Lower = FMath::Clamp(FMath::Min(Contacts[0].Height, Contacts[1].Height), -24., 18.) * Strength;
    Hips.AddToTranslation(FVector(0, 0, Lower));
    FCSPose<FCompactPose> Pose;
    Pose.InitPose(Output.Pose);
    for (int Side = 0; Side < 2; ++Side)
    {
        const double Sign = Side ? 1 : -1;
        const auto Upper = Index(4 + Side), Elbow = Index(6 + Side), Hand = Index(8 + Side);
        auto A = Pose.GetComponentSpaceTransform(Upper);
        auto B = Pose.GetComponentSpaceTransform(Elbow);
        auto C = Pose.GetComponentSpaceTransform(Hand);
        FVector Goal = C.GetLocation();
        // The lower shoulder would put a relaxed hand inside the thigh.
        // Let the wrist settle above the lap as the knee comes forward.
        double Lap = 0;
        if (Body.Seated)
        {
            const FVector Hip = Pose.GetComponentSpaceTransform(Index(10 + Side)).GetLocation();
            const FVector Knee = Pose.GetComponentSpaceTransform(Index(12 + Side)).GetLocation();
            Lap = FMath::SmoothStep(15., 37., Hip.X - Knee.X);
            FVector Rest = FMath::Lerp(Hip, Knee, .53) + FVector(0, 3 * Sign, 18);
            Goal = FMath::Lerp(Goal, Rest, Lap);
        }
        // Carry the wave back up to eye level, following the clip's own
        // lift and sweep. Keep the original elbow plane and wrist rotation.
        double Greeting = 0;
        if (Side == 1 && Body.Waving)
        {
            Greeting = FMath::SmoothStep(-32., 2., Goal.Z - A.GetLocation().Z);
            Goal += FVector(0, 5, 13) * Greeting;
        }
        // Arms pump opposite the leading knee. A held prop takes priority.
        FVector Pump(-20 + Sign * Wave * (24 + 8 * Fast), Sign * 23, 111 - 13 * Sign * Wave + 9 * Fast + Lower);
        Goal = FMath::Lerp(Goal, Pump, Run);
        const double Gesture = Body.Gesture[Side];
        const FVector OpenPalm(-36, 27 * Sign, Body.Seated ? 97 : 118);
        Goal = FMath::Lerp(Goal, OpenPalm, Gesture);
        const double Grip = Body.Grip[Side];
        FVector Target = Body.Target[Side];
        if (Side == 1 && Body.Wiping)
            Target = Pose.GetComponentSpaceTransform(Index(2)).TransformPosition(Target);
        Goal = FMath::Lerp(Goal, Target, Grip);
        if (Gesture > .001 || Grip > .001 || Run > .001 || Greeting > .001 || Lap > .001)
        {
            auto Wrist = C.GetRotation();
            Wrist = FQuat::Slerp(Wrist, FQuat(FVector::RightVector, 1.5), Lap);
            const FQuat Present = FQuat(FVector::ForwardVector, -Sign * .96) * FQuat(FVector::RightVector, 1.78);
            Wrist = FQuat::Slerp(Wrist, Present, Gesture);
            FVector Pole = Greeting > .001 ? B.GetLocation() : A.GetLocation() + FVector(54, Sign * 34, -74);
            AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Goal, false, 1., 1.);
            FQuat Hold(FVector::RightVector, Body.Wrist[Side]);
            // Extend the fingers horizontally, then roll the thumb away
            // from the base of the dish. Local -Y now faces straight up.
            if (Side == 1 && Body.PalmUp)
                Hold = FQuat(FVector::ForwardVector, -.5 * UE_DOUBLE_PI) * Hold;
            C.SetRotation(FQuat::Slerp(Wrist, Hold, Grip));
            Pose.SetComponentSpaceTransform(Upper, A);
            Pose.SetComponentSpaceTransform(Elbow, B);
            Pose.SetComponentSpaceTransform(Hand, C);
        }
    }
    for (int Side = 0; Side < 2; ++Side)
    {
        const auto Thigh = Index(10 + Side), Shin = Index(12 + Side), Foot = Index(14 + Side);
        auto A = Pose.GetComponentSpaceTransform(Thigh);
        auto B = Pose.GetComponentSpaceTransform(Shin);
        auto C = Pose.GetComponentSpaceTransform(Foot);
        FVector Target = C.GetTranslation();
        Target.Z -= HipShift;
        const double Sign = Side ? 1 : -1;
        double t = FMath::Frac(double(Body.Phase) + .5 * Side);
        const double Support = .32 - .09 * Fast;
        t = FMath::Frac(t + Support * .5);
        double swing = FMath::Max(0., (t - Support) / (1 - Support));
        double lift = FMath::Sin(UE_DOUBLE_PI * swing);
        double stride = 197 + Fast * 85;
        double forward = stride * (.5 * Support - t + FMath::SmoothStep(0., 1., swing));
        // Fold the trailing leg early in recovery, then drive the knee up.
        double rise = (29 + 19 * Fast) * lift * lift * (1 + .4 * FMath::Sin(2 * UE_DOUBLE_PI * swing));
        Target = FMath::Lerp(Target, FVector(-forward, Sign * 9, Lower + AnkleHeight + rise), Run);
        double shuffle = FMath::Sin(2 * UE_DOUBLE_PI * (Body.TurnPhase + .5 * Side));
        Target.Z += Turn * FMath::Max(0., shuffle) * 8 + Body.Step * (Side ? 7 : 24);
        Target.X += Sign * Body.Pivot * FMath::Cos(2 * UE_DOUBLE_PI * Body.TurnPhase) * 7;
        Target.X -= Body.Step * (Side ? -8 : 18);
        const double Clearance = Target.Z - Lower - AnkleHeight;
        const double Plant = 1 - FMath::SmoothStep(1., 10., Clearance);
        // The pelvis already contributed Lower to this ankle. Apply only the
        // remainder, including at partial IK strength, and retain swing height.
        const double Delta = Strength * (Contacts[Side].Height - FMath::Min(Clearance, 0.)) - Lower;
        Target.Z += Delta;
        const FVector Pole = A.GetTranslation() + FVector(-100, Side ? 4 : -4, 0);
        const FQuat Tilt = FQuat::FindBetweenNormals(FVector::UpVector, Contacts[Side].Normal);
        const FQuat Toe = FQuat::Slerp(C.GetRotation(), FQuat(FVector::RightVector, -.8 * lift), Run);
        FQuat Shoe = FQuat::Slerp(FQuat::Identity, Tilt, Plant * Strength) * Toe;
        if (FootWeight > 0)
        {
            const FVector Ankle = Body.Ankle[Side] + FVector(0, 0, AnkleHeight + Contacts[Side].Height);
            Target = FMath::Lerp(Target, Ankle, FootWeight);
            const double Arc = FMath::Clamp(Body.Ankle[Side].Z / 11.5, 0., 1.);
            const FQuat Heading(FVector::UpVector, Body.FootYaw[Side]);
            const FQuat RollOff(FVector::RightVector, -.24 * Arc);
            Shoe = FQuat::Slerp(Shoe, FQuat::Slerp(Tilt, FQuat::Identity, Arc) * Heading * RollOff, FootWeight);
        }
        if (Stair > 0)
        {
            Target = FMath::Lerp(Target, Body.Sole[Side] + FVector(0, 0, AnkleHeight), Stair);
            Shoe = FQuat::Slerp(Shoe, FQuat::Identity, Stair);
        }
        if (FVector::DistSquared(Target, C.GetLocation()) > .0001)
            AnimationCore::SolveTwoBoneIK(A, B, C, Pole, Target, false, 1., 1.);
        C.SetRotation(Shoe);
        Pose.SetComponentSpaceTransform(Thigh, A);
        Pose.SetComponentSpaceTransform(Shin, B);
        Pose.SetComponentSpaceTransform(Foot, C);
    }
    FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Pose), Output.Pose);
}
