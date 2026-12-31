#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimNodeBase.h"
#include "DhakaAnim.generated.h"

struct FDhakaContact
{
    FVector Normal = FVector::UpVector;
    double Height = 0;
};

// Copied in PreUpdate. Worker threads never read live gameplay state.
struct FDhakaBody
{
    bool GeneratedCast = false;
    float Lean = 0, Swing = 0, HeadYaw = 0, HeadPitch = 0, EyeSide = 0, EyeUp = 0;
    float Jog = 0, Sprint = 0, Phase = 0, Pivot = 0, TurnPhase = 0, Step = 0, Blink = 0, Phone = 0;
    float Walk = 0, Stairs = 0;
    FVector Sole[2]{};
    FVector Ankle[2]{};
    float FootYaw[2]{}, FootWeight = 0, Bank = 0, Drive = 0;
    float Shift = 0, Gesture[2]{};
    double Grip[2]{}, Wrist[2]{};
    bool PalmUp = false;
    FVector Target[2]{};
    bool Wiping = false, Waving = false, Seated = false;
};

UCLASS(Transient, Blueprintable)
class DHAKALIFE_API UDhakaAnim : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly, Category="Dhaka")
    int32 Action = 0;

    UPROPERTY(BlueprintReadOnly, Category="Dhaka")
    float ActivityTime = 0;

    UPROPERTY(BlueprintReadOnly, Category="Dhaka")
    float StrideTime = 0;

    FDhakaBody Body;
    FDhakaContact Contacts[2];
    bool Grounded = false;
};

USTRUCT(BlueprintInternalUseOnly)
struct DHAKALIFE_API FAnimNode_DhakaFeet : public FAnimNode_Base
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category="Links")
    FPoseLink Source;

    UPROPERTY(EditAnywhere, Category="Foot IK", meta=(ClampMin="0", ClampMax="1"))
    float Strength = 1;

    UPROPERTY(EditAnywhere, Category="Foot IK", meta=(ClampMin="0"))
    float AnkleHeight = 8.9f;

    virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override;
    virtual void CacheBones_AnyThread(const FAnimationCacheBonesContext& Context) override;
    virtual void Update_AnyThread(const FAnimationUpdateContext& Context) override;
    virtual void Evaluate_AnyThread(FPoseContext& Output) override;
    virtual bool HasPreUpdate() const override { return true; }
    virtual void PreUpdate(const UAnimInstance* Instance) override;

private:
    FDhakaBody Body;
    FDhakaContact Contacts[2];
    bool Grounded = false;
};
