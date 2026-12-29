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
