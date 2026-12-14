#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "AnimGraphNode_Base.h"
#include "DhakaLife/DhakaAnim.h"
#include "DhakaRig.generated.h"

UCLASS()
class UAnimGraphNode_DhakaFeet : public UAnimGraphNode_Base
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Settings")
    FAnimNode_DhakaFeet Node;

    virtual FText GetNodeTitle(ENodeTitleType::Type) const override { return FText::FromString(TEXT("Dhaka Terrain Foot IK")); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Ground the blended pose using independent left and right contacts.")); }
    virtual FString GetNodeCategory() const override { return TEXT("Dhaka"); }
};

UCLASS()
class UDhakaRigCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UDhakaRigCommandlet();
    virtual int32 Main(const FString& Params) override;
};
