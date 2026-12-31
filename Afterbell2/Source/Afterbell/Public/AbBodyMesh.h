#pragma once
#include "Components/SkinnedMeshComponent.h"
#include "AbBodyMesh.generated.h"

/** A skinned body whose bones are placed directly, each by itself. The rules animate, so there is no animation graph here. */
UCLASS()
class UAbBodyMesh : public USkinnedMeshComponent
{
	GENERATED_BODY()
public:
	/** Bones relative to this component, the root first. */
	void Pose(TArrayView<const FTransform> Bones);
	virtual void RefreshBoneTransforms(FActorComponentTickFunction* TickFunction = nullptr) override;
	virtual bool AllocateTransformData() override;
	/** Also reaches what lies far from the body, such as a forearm that broke off and stayed behind. */
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;

private:
	void Fill();
	TArray<FTransform> Wanted;
};
