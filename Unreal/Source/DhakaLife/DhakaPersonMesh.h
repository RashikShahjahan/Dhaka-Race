#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "DhakaPersonMesh.generated.h"

// The stage drives these components synchronously with ticking and collision
// disabled. All cast designs have the same 17 bones in the same order.
UCLASS(Transient)
class UDhakaPersonMesh : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    void PublishWalkerPose(const TArray<FTransform>& Pose)
    {
        check(IsInGameThread() && !IsComponentTickEnabled());
        check(Pose.Num() == GetNumComponentSpaceTransforms());
        GetEditableComponentSpaceTransforms() = Pose;
        bNeedToFlipSpaceBaseBuffers = true;
        // Swap buffers before Stage reads hand sockets for this frame's
        // accessories. Keep the previous pose for renderer motion vectors.
        FinalizeBoneTransform();
        InvalidateCachedBounds();
        UpdateBounds();
        MarkRenderTransformDirty();
        MarkRenderDynamicDataDirty();
    }
};
