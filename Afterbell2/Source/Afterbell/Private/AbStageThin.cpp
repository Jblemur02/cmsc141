// Parts of the stage that change what is baked: a bow that bends, a weapon whose light goes out, and posts that thin out before the camera.
#include "AbStage.h"
#include "AbConvert.h"
#include "AbData.h"
#include "AbHost.h"
#include "AbTile.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

void AAbStage::Lull(UStaticMeshComponent* Shape, bool bAsleep) const
{
	Shape->EmptyOverrideMaterials();
	if (!bAsleep) { return; }
	for (int32 I = 0; I < Shape->GetNumMaterials(); ++I)
	{
		const int32 Was = Book->BodyMaterials.IndexOfByKey(Shape->GetMaterial(I));
		if (Was == INDEX_NONE) { continue; }
		const int32 Dull = static_cast<int32>(ab::Asleep(static_cast<ab::Mat>(Was)));
		if (Dull != Was && Book->BodyMaterials.IsValidIndex(Dull)) { Shape->SetMaterial(I, Book->BodyMaterials[Dull]); }
	}
}

void AAbStage::Bend()
{
	const ab::Cast& Troupe = Host->Core().Troupe;
	const ab::Cast::Stave& S = Troupe.stave;
	const bool bOn = S.gear != ab::Gear::None && !S.parts.empty();
	if (Stave->IsVisible() != bOn) { Stave->SetVisibility(bOn); }
	if (!bOn) { return; }
	const int32 Gear = static_cast<int32>(S.gear), Count = static_cast<int32>(S.parts.size());
	if (Gear != StaveGear || S.turn != StaveTurn)
	{
		const bool bNew = Gear != StaveGear || Count != StaveParts;
		if (bNew) { Stave->ClearAllMeshSections(); }
		static const TArray<FVector2D> NoUV;
		static const TArray<FLinearColor> NoColour;
		for (int32 K = 0; K < Count; ++K)
		{
			const ab::MeshPart& Part = S.parts[static_cast<size_t>(K)];
			TArray<FVector> Points, Normals;
			TArray<FVector2D> UV;
			TArray<FProcMeshTangent> Tangents;
			for (size_t I = 0; I < Part.pos.size(); ++I)
			{
				const FVector Out = AbTo::Vec(Part.nrm[I]);
				Points.Add(AbTo::Vec(Part.pos[I])); Normals.Add(Out); UV.Add(FVector2D(Part.uv[I].x, Part.uv[I].y));
				Tangents.Emplace(FVector::CrossProduct(Out, FMath::Abs(Out.Z) < 0.9 ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal(), false);
			}
			if (!bNew) { Stave->UpdateMeshSection_LinearColor(K, Points, Normals, UV, NoUV, NoUV, NoUV, NoColour, Tangents); continue; }
			TArray<int32> Faces;
			for (const uint32_t I : Part.idx) { Faces.Add(static_cast<int32>(I)); }
			Stave->CreateMeshSection_LinearColor(K, Points, Faces, Normals, UV, NoUV, NoUV, NoUV, NoColour, Tangents, false);
			const int32 Look = static_cast<int32>(Part.mat);
			if (Book->BodyMaterials.IsValidIndex(Look)) { Stave->SetMaterial(K, Book->BodyMaterials[Look]); }
		}
		StaveGear = Gear; StaveTurn = S.turn; StaveParts = Count;
	}
	Stave->SetWorldTransform(FTransform(AbTo::Quat(S.at.m), AbTo::Vec(S.at.pos), FVector(S.scale)));
	const FDoll* Ren = Cast_.FindByPredicate([](const FDoll& D) { return D.Key == ab::Cast::kHeroKey; });
	Stave->SetCustomPrimitiveDataFloat(0, Ren ? FMath::Max(Ren->Fade, 0.f) : 1.f);
}

void AAbStage::Thin()
{
	const ab::World& Map = Host->Core().Map;
	for (FThin& T : Thinned) { T.bSeen = false; }
	for (const ab::Game::Veiled& V : Host->Core().Game.thinned)
	{
		const ab::Placement& P = Map.items[static_cast<size_t>(V.item)];
		FThin* T = Thinned.FindByPredicate([&V](const FThin& Each) { return Each.Item == V.item; });
		if (!T)
		{
			UStaticMesh* Mesh = Book->Pieces.IsValidIndex(static_cast<int32>(P.piece)) ? Book->Pieces[static_cast<int32>(P.piece)].Get() : nullptr;
			AAbTile* Tile = Mesh ? Host->TileAt(P.pos, static_cast<uint8>(P.layer)) : nullptr;
			if (!Tile) { continue; }
			// The squares hold their pieces in the order of the map.
			int32 Instance = 0;
			for (int32 I = 0; I < V.item; ++I) { const ab::Placement& Q = Map.items[static_cast<size_t>(I)]; Instance += Q.piece == P.piece && Q.layer == P.layer && AAbTile::At(Q.pos) == AAbTile::At(P.pos) ? 1 : 0; }
			if (!Tile->Lift(Mesh, Instance, P, true)) { continue; }
			T = &Thinned.AddDefaulted_GetRef();
			T->Item = V.item; T->Instance = Instance; T->Tile = Tile; T->Shape = Take(Mesh, 0, true);
			// It wears the same surfaces as before, in the kind that can be faded, and is as solid as it was.
			for (int32 I = 0; I < T->Shape->GetNumMaterials(); ++I)
			{
				const int32 Look = Book->KitMaterials.IndexOfByKey(T->Shape->GetMaterial(I));
				if (Book->BodyMaterials.IsValidIndex(Look)) { T->Shape->SetMaterial(I, Book->BodyMaterials[Look]); }
			}
			T->Shape->SetWorldTransform(FTransform(FRotator(0.f, P.yaw, 0.f), AbTo::Vec(P.pos), AbTo::Vec(P.scale)));
			if (!ab::GetPiece(P.piece).solids.empty()) { T->Shape->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName); }
		}
		T->bSeen = true;
		T->Shape->SetCustomPrimitiveDataFloat(0, V.show);
	}
	for (int32 I = Thinned.Num() - 1; I >= 0; --I)
	{
		FThin& T = Thinned[I];
		if (T.bSeen) { continue; }
		if (AAbTile* Tile = T.Tile.Get()) { const ab::Placement& P = Map.items[static_cast<size_t>(T.Item)]; Tile->Lift(Book->Pieces[static_cast<int32>(P.piece)], T.Instance, P, false); }
		Give(T.Shape);
		Thinned.RemoveAtSwap(I);
	}
}
