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
    FDhakaContact Contacts[2];
    bool Grounded = false;
};
