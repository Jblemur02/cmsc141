#include "AbBodyMesh.h"
#include "Engine/SkinnedAsset.h"

void UAbBodyMesh::Pose(TArrayView<const FTransform> Bones)
{
	Wanted = Bones;
	RefreshBoneTransforms();
}

void UAbBodyMesh::Fill()
{
	TArray<FTransform>& Space = GetEditableComponentSpaceTransforms();
	const FReferenceSkeleton& Skeleton = GetSkinnedAsset()->GetRefSkeleton();
	const bool bReady = Wanted.Num() == Space.Num();
	// All bones hang from a root that never moves, so the reference pose is already in component space.
	for (int32 I = 0; I < Space.Num(); ++I) { Space[I] = bReady ? Wanted[I] : Skeleton.GetRefBonePose()[I]; }
	bNeedToFlipSpaceBaseBuffers = true;
}

bool UAbBodyMesh::AllocateTransformData()
{
	if (!Super::AllocateTransformData()) { return false; }
	Fill();
	FinalizeBoneTransform();
	return true;
}

void UAbBodyMesh::RefreshBoneTransforms(FActorComponentTickFunction*)
{
	if (!GetSkinnedAsset() || GetNumComponentSpaceTransforms() == 0) { return; }
	Fill();
	FinalizeBoneTransform();
	UpdateBounds();
	MarkRenderTransformDirty();
	MarkRenderDynamicDataDirty();
}

FBoxSphereBounds UAbBodyMesh::CalcBounds(const FTransform& LocalToWorld) const
{
	const FBoxSphereBounds Whole = Super::CalcBounds(LocalToWorld);
	const FBox Near = Whole.GetBox();
	FBox Lost(ForceInit);
	for (const FTransform& Each : Wanted)
	{
		const FVector At = LocalToWorld.TransformPosition(Each.GetLocation());
		if (!Near.IsInsideOrOn(At)) { Lost += At; }
	}
	// A sword reaches this far beyond the last bone of an arm.
	return Lost.IsValid ? Whole + FBoxSphereBounds(Lost.ExpandBy(110.0 * LocalToWorld.GetScale3D().X)) : Whole;
}
