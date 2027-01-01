#include "AbBakeLibrary.h"
#include "AbConvert.h"
#include "AbData.h"
#include "AbTile.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Async/ParallelFor.h"
#include "Editor.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Rendering/SkeletalMeshModel.h"
#include "Sound/SoundWave.h"
#include "SkeletalMeshAttributes.h"
#include "StaticMeshAttributes.h"
#include "StaticToSkeletalMeshConverter.h"
#include "UObject/Package.h"
#include "WorldPartition/DataLayer/DataLayerAsset.h"
#include "ab/Armor.h"
#include "ab/Cast.h"
#include "ab/Figure.h"
#include "ab/Panes.h"
#include "ab/Screens.h"
#include "ab/Skills.h"
#include "ab/Sound.h"
#include "ab/World.h"

namespace
{
const TCHAR* const kData = TEXT("/Game/Afterbell/Data");
const TCHAR* const kBaked = TEXT("/Game/Afterbell/Baked");

const ab::World& Land()
{
	static TUniquePtr<ab::World> World;
	if (!World) { World = MakeUnique<ab::World>(); World->Build(); }
	return *World;
}

/** Finds or creates an asset. `bNew` tells whether its values are still the class defaults. */
template <class T> T* Asset(const FString& Folder, const FString& Name, bool& bNew)
{
	const FString Path = Folder / Name;
	bNew = false;
	if (T* Old = LoadObject<T>(nullptr, *(Path + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet)) { return Old; }
	UPackage* Package = CreatePackage(*Path);
	T* Made = NewObject<T>(Package, FName(*Name), RF_Public | RF_Standalone);
	FAssetRegistryModule::AssetCreated(Made);
	bNew = true;
	return Made;
}
void Touch(UObject* Object) { Object->MarkPackageDirty(); }

// ---- Meshes ----

struct FCorner { FVector3f Pos, Normal; FVector2f UV; FVector4f Colour = FVector4f(1.f, 1.f, 1.f, 1.f); };
struct FPart { FName Slot; UMaterialInterface* Material = nullptr; TArray<FCorner> Corners; TArray<uint32> Faces; };
enum class ESolid : uint8 { None, Hulls, Exact };

template <class T> void SetNanite(T* Mesh, bool bOn)
{
	// The setting moved behind functions in newer engine versions.
	if constexpr (requires { Mesh->SetNaniteSettings(Mesh->GetNaniteSettings()); })
	{
		auto Settings = Mesh->GetNaniteSettings();
		Settings.bEnabled = bOn;
		Mesh->SetNaniteSettings(Settings);
	}
	else { Mesh->NaniteSettings.bEnabled = bOn; }
}

/** Everything a mesh is made of, as one number. A mesh whose number has not changed is left as it is. */
uint32 Stamp(const TArray<FPart>& Parts, const std::vector<ab::Hull>* Hulls, ESolid Solid, bool bNanite)
{
	uint32 H = HashCombine(static_cast<uint32>(Solid) * 2u + (bNanite ? 1u : 0u), 3u);
	for (const FPart& P : Parts)
	{
		H = FCrc::StrCrc32(*P.Slot.ToString(), H);
		H = FCrc::StrCrc32(P.Material ? *P.Material->GetPathName() : TEXT("none"), H);
		H = FCrc::MemCrc32(P.Corners.GetData(), static_cast<int32>(P.Corners.Num() * sizeof(FCorner)), H);
		H = FCrc::MemCrc32(P.Faces.GetData(), static_cast<int32>(P.Faces.Num() * sizeof(uint32)), H);
	}
	if (Hulls) { for (const ab::Hull& Each : *Hulls) { H = FCrc::MemCrc32(Each.pts.data(), static_cast<int32>(Each.pts.size() * sizeof(ab::Vec3)), H); } }
	return H;
}

UStaticMesh* MakeMesh(const FString& Folder, const FString& Name, const TArray<FPart>& Parts, const std::vector<ab::Hull>* Hulls, ESolid Solid, bool bNanite)
{
	bool bNew = false;
	UStaticMesh* Mesh = Asset<UStaticMesh>(Folder, Name, bNew);
	UAbCatalogue* Book = UAbBakeLibrary::Catalogue();
	const uint32 Now = Stamp(Parts, Hulls, Solid, bNanite);
	const uint32* Then = Book->Stamps.Find(FName(*Name));
	if (!bNew && Then && *Then == Now) { return Mesh; }
	Book->Stamps.Add(FName(*Name), Now);
	Touch(Book);
	Mesh->PreEditChange(nullptr);
	Mesh->SetNumSourceModels(1);
	FMeshBuildSettings& Build = Mesh->GetSourceModel(0).BuildSettings;
	Build.bRecomputeNormals = false; Build.bRecomputeTangents = true; Build.bUseMikkTSpace = true; Build.bRemoveDegenerates = true;
	Build.bGenerateLightmapUVs = false; Build.bUseFullPrecisionUVs = true;
	TArray<FStaticMaterial> Slots;
	FMeshDescription* Desc = Mesh->CreateMeshDescription(0);
	FStaticMeshAttributes Attributes(*Desc);
	Attributes.Register();
	TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector2f> UVs = Attributes.GetVertexInstanceUVs();
	TVertexInstanceAttributesRef<FVector4f> Colours = Attributes.GetVertexInstanceColors();
	TPolygonGroupAttributesRef<FName> Names = Attributes.GetPolygonGroupMaterialSlotNames();
	UVs.SetNumChannels(1);
	for (const FPart& P : Parts)
	{
		const FPolygonGroupID Group = Desc->CreatePolygonGroup();
		Names[Group] = P.Slot;
		Slots.Add(FStaticMaterial(P.Material, P.Slot, P.Slot));
		TArray<FVertexInstanceID> Made;
		Made.Reserve(P.Corners.Num());
		for (const FCorner& C : P.Corners)
		{
			const FVertexID Vertex = Desc->CreateVertex();
			Positions[Vertex] = C.Pos;
			const FVertexInstanceID Corner = Desc->CreateVertexInstance(Vertex);
			Normals[Corner] = C.Normal; UVs.Set(Corner, 0, C.UV); Colours[Corner] = C.Colour;
			Made.Add(Corner);
		}
		for (int32 I = 0; I + 2 < P.Faces.Num(); I += 3)
		{
			const uint32 A = P.Faces[I], B = P.Faces[I + 1], C = P.Faces[I + 2];
			if (A != B && B != C && A != C) { const FVertexInstanceID Three[3] = {Made[A], Made[B], Made[C]}; Desc->CreateTriangle(Group, MakeArrayView(Three, 3)); }
		}
	}
	Mesh->CommitMeshDescription(0);
	Mesh->SetStaticMaterials(Slots);
	SetNanite(Mesh, bNanite);

	Mesh->CreateBodySetup();
	UBodySetup* Body = Mesh->GetBodySetup();
	Body->Modify();
	Body->RemoveSimpleCollision();
	Body->CollisionTraceFlag = Solid == ESolid::Exact ? CTF_UseComplexAsSimple : CTF_UseSimpleAsComplex;
	if (Solid == ESolid::Hulls && Hulls)
	{
		for (const ab::Hull& H : *Hulls)
		{
			FKConvexElem Convex;
			for (const ab::Vec3& P : H.pts) { Convex.VertexData.Add(AbTo::Vec(P)); }
			Convex.UpdateElemBox();
			Body->AggGeom.ConvexElems.Add(Convex);
		}
	}
	Body->InvalidatePhysicsData();
	Mesh->Build(true);
	Body->CreatePhysicsMeshes();
	Mesh->PostEditChange();
	Touch(Mesh);
	return Mesh;
}

/** A model from the rules. Parts that share a material share a slot. */
UStaticMesh* FromKit(const FString& Folder, const FString& Name, const ab::KitMesh& Kit, const TArray<TObjectPtr<UMaterialInterface>>& Materials, ESolid Solid, bool bNanite)
{
	if (Kit.parts.empty()) { return nullptr; }
	TArray<FPart> Parts;
	for (const ab::MeshPart& In : Kit.parts)
	{
		const int32 M = static_cast<int32>(In.mat);
		const FName Slot = AbTo::Name(ab::GetMat(In.mat).id);
		FPart* Out = Parts.FindByPredicate([Slot](const FPart& P) { return P.Slot == Slot; });
		if (!Out) { Out = &Parts.AddDefaulted_GetRef(); Out->Slot = Slot; Out->Material = Materials.IsValidIndex(M) ? Materials[M].Get() : nullptr; }
		const uint32 Base = static_cast<uint32>(Out->Corners.Num());
		for (size_t I = 0; I < In.pos.size(); ++I)
		{
			FCorner& C = Out->Corners.AddDefaulted_GetRef();
			C.Pos = FVector3f(In.pos[I].x, In.pos[I].y, In.pos[I].z); C.Normal = FVector3f(In.nrm[I].x, In.nrm[I].y, In.nrm[I].z); C.UV = FVector2f(In.uv[I].x, In.uv[I].y);
		}
		for (const uint32_t I : In.idx) { Out->Faces.Add(Base + I); }
	}
	return MakeMesh(Folder, Name, Parts, &Kit.solids, Solid == ESolid::Hulls && Kit.solids.empty() ? ESolid::None : Solid, bNanite);
}

FVector3f GroundNormal(float X, float Y, float Step)
{
	const ab::Vec3 N = ab::Norm({ab::World::Height(X - Step, Y) - ab::World::Height(X + Step, Y), ab::World::Height(X, Y - Step) - ab::World::Height(X, Y + Step), 2.f * Step});
	return FVector3f(N.x, N.y, N.z);
}
/** What covers the ground at one place: red paving, green grass, blue rock, alpha snow. */
FVector4f GroundKind(float X, float Y)
{
	const ab::Mat M = ab::World::GroundMat(X, Y, ab::World::Height(X, Y), GroundNormal(X, Y, 100.f).Z);
	// Salt lies where snow would: the land material tells them apart by the place, and tints earth and rock the same way.
	const bool bRock = M == ab::Mat::Rock || M == ab::Mat::Basalt || M == ab::Mat::RedRock || M == ab::Mat::StoneMoss;
	return FVector4f(M == ab::Mat::Cobble ? 1.f : 0.f, M == ab::Mat::Grass ? 1.f : 0.f, bRock ? 1.f : 0.f, M == ab::Mat::Snow || M == ab::Mat::Salt ? 1.f : 0.f);
}
/** The same at every vertex of one square and two rows round it. */
struct FCover
{
	static constexpr int32 Edge = 2, Side = ab::kTileVerts + 2 * Edge;
	TArray<FVector4f> Kinds;
	FCover(float Bx, float By)
	{
		Kinds.SetNumUninitialized(Side * Side);
		ParallelFor(Side, [&](int32 J)
		{
			for (int32 I = 0; I < Side; ++I) { Kinds[J * Side + I] = GroundKind(Bx + (I - Edge) * ab::kGrid, By + (J - Edge) * ab::kGrid); }
		});
	}
	/** Weights for the land material. The rest is earth, and the coast finds its own sand. Paving keeps its edge; grass, rock and snow fade into each other. */
	FVector4f At(int32 I, int32 J) const
	{
		const auto Kind = [&](int32 X, int32 Y) { return Kinds[(J + Edge + Y) * Side + I + Edge + X]; };
		if (Kind(0, 0).X > 0.5f) { return Kind(0, 0); }
		FVector4f Mean(0.f, 0.f, 0.f, 0.f);
		float Sum = 0.f;
		for (int32 X = -Edge; X <= Edge; ++X) { for (int32 Y = -Edge; Y <= Edge; ++Y) { const float W = 1.f / (1.f + 0.7f * static_cast<float>(X * X + Y * Y)); Mean += Kind(X, Y) * W; Sum += W; } }
		Mean.X = 0.f;
		return Mean / Sum;
	}
};

// ---- Tables ----

UAbAttack* Attack(const FString& Folder, const ab::Move& M)
{
	if (!M.id || !M.id[0]) { return nullptr; }
	bool bNew = false;
	const FString Id = AbTo::Str(M.id);
	UAbAttack* A = Asset<UAbAttack>(Folder, TEXT("DA_") + Id.Replace(TEXT("."), TEXT("_")).Replace(TEXT(" "), TEXT("_")), bNew);
	if (bNew)
	{
		A->Id = FName(*Id); A->Length = M.total; A->ChainAt = M.chainAt; A->CancelAt = M.cancelAt; A->Lunge = M.lunge;
		for (const ab::Strike& S : M.strikes) { FAbStrikeWindow& W = A->Windows.AddDefaulted_GetRef(); W.Start = S.t0; W.End = S.t1; W.Damage = S.damage; W.GuardDamage = S.guard; }
		Touch(A);
	}
	return A;
}
FText Words(const char* S) { return FText::FromString(AbTo::Str(S)); }
} // namespace

UAbCatalogue* UAbBakeLibrary::Catalogue()
{
	bool bNew = false;
	return Asset<UAbCatalogue>(kData, TEXT("DA_Catalogue"), bNew);
}

TArray<FString> UAbBakeLibrary::MaterialRows()
{
	TArray<FString> Out;
	for (int32 I = 0; I < ab::kMats; ++I)
	{
		const ab::MatDef& M = ab::GetMat(static_cast<ab::Mat>(I));
		const ab::PaintDef& P = ab::GetPaint(static_cast<ab::Mat>(I));
		Out.Add(FString::Printf(TEXT("%s|%f|%f|%f|%f|%f|%f|%s|%f|%f|%f|%d"), *AbTo::Str(M.id), M.r, M.g, M.b, M.rough, M.metal, M.glow, *AbTo::Str(P.set), P.r, P.g, P.b, M.twoSided ? 1 : 0));
	}
	return Out;
}
TArray<FString> UAbBakeLibrary::LayerRows()
{
	TArray<FString> Out;
	for (int32 I = 0; I < ab::kLayers; ++I) { Out.Add(AbTo::Str(ab::LayerName(static_cast<ab::Layer>(I)))); }
	return Out;
}

FString UAbBakeLibrary::BakeSkills(const FString& JsonFile)
{
	FString Json, Error;
	if (!FFileHelper::LoadFileToString(Json, *JsonFile)) { return TEXT("Cannot read ") + JsonFile; }
	bool bNew = false;
	UAbSkillMap* Map = Asset<UAbSkillMap>(kData, TEXT("DA_Skills"), bNew);
	if (!Map->Import(Json, Error)) { return Error.IsEmpty() ? FString(TEXT("The file is not valid")) : Error; }
	Touch(Map);
	UAbCatalogue* Book = Catalogue();
	Book->Skills = Map;
	Touch(Book);
	return FString();
}

int32 UAbBakeLibrary::BakeTables()
{
	UAbCatalogue* Book = Catalogue();
	const FString Attacks = FString(kData) / TEXT("Attacks");
	bool bNew = false;
	int32 Count = 0;
	Book->Tuning = Asset<UAbTuning>(kData, TEXT("DA_Tuning"), bNew);
	if (bNew) { Book->Tuning->Fill(); Touch(Book->Tuning); ++Count; }
	Book->Presentation = Asset<UAbPresentation>(kData, TEXT("DA_Presentation"), bNew);
	if (bNew) { Book->Presentation->Fill(); Touch(Book->Presentation); ++Count; }

	Book->Weapons.SetNum(ab::kWeapons);
	for (int32 I = 0; I < ab::kWeapons; ++I)
	{
		const ab::WeaponDef& D = ab::GetWeapon(static_cast<ab::Weapon>(I));
		const FString Id = AbTo::Str(D.id);
		UAbWeapon* W = Asset<UAbWeapon>(FString(kData) / TEXT("Weapons"), TEXT("DA_Weapon_") + Id, bNew);
		if (bNew)
		{
			W->Id = FName(*Id); W->Name = Words(D.name); W->Description = Words(D.text);
			W->FirstModifier = D.mods[0].value; W->SecondModifier = D.mods[1].value; W->TrialGoal = D.trialGoal;
			for (const ab::Move* M : {&D.light[0], &D.light[1], &D.light[2], &D.heavy, &D.finisher, &D.plunge}) { if (UAbAttack* A = Attack(Attacks, *M)) { W->Attacks.Add(A); } }
			bool bNewForm = false;
			W->Transformation = Asset<UAbTransformation>(FString(kData) / TEXT("Weapons"), TEXT("DA_Awakened_") + Id, bNewForm);
			W->Transformation->Weapon = FName(*Id); W->Transformation->Name = Words(D.awakening);
			Touch(W->Transformation); Touch(W);
			++Count;
		}
		Book->Weapons[I] = W;
	}
	Book->Bosses.SetNum(ab::kBosses);
	for (int32 I = 0; I < ab::kBosses; ++I)
	{
		const ab::BossDef& D = ab::GetBoss(static_cast<ab::Boss>(I));
		UAbFoe* F = Asset<UAbFoe>(FString(kData) / TEXT("Bosses"), TEXT("DA_Boss_") + AbTo::Str(D.id), bNew);
		if (bNew)
		{
			F->Id = AbTo::Name(D.id); F->Name = Words(D.name); F->bBoss = true;
			F->Health = D.health; F->Guard = D.guard; F->Speed = D.speed; F->PreferredRange = D.preferred; F->PauseBetweenAttacks = D.pause;
			for (const ab::BossMove& M : D.moves) { if (UAbAttack* A = Attack(Attacks, M.move)) { F->Attacks.Add(A); } }
			Touch(F); ++Count;
		}
		Book->Bosses[I] = F;
	}
	const int32 Kinds = static_cast<int32>(ab::Foe::Count);
	Book->Foes.SetNum(Kinds);
	for (int32 I = 0; I < Kinds; ++I)
	{
		if (static_cast<ab::Foe>(I) == ab::Foe::Boss) { Book->Foes[I] = nullptr; continue; }   // bosses have their own list
		const ab::FoeDef& D = ab::GetFoe(static_cast<ab::Foe>(I));
		UAbFoe* F = Asset<UAbFoe>(FString(kData) / TEXT("Foes"), TEXT("DA_Foe_") + AbTo::Str(D.id), bNew);
		if (bNew)
		{
			F->Id = AbTo::Name(D.id); F->Name = Words(D.name);
			F->Health = D.health; F->Guard = D.guard; F->Speed = D.speed; F->PreferredRange = D.preferred; F->PauseBetweenAttacks = D.pause;
			for (const ab::Move& M : D.moves) { if (UAbAttack* A = Attack(Attacks, M)) { F->Attacks.Add(A); } }
			Touch(F); ++Count;
		}
		Book->Foes[I] = F;
	}
	Book->Encounters = Asset<UAbEncounters>(kData, TEXT("DA_Encounters"), bNew);
	if (bNew)
	{
		for (const ab::Encounter& E : Land().encounters)
		{
			FAbEncounterRow& Row = Book->Encounters->Rows.AddDefaulted_GetRef();
			Row.Id = AbTo::Name(E.id); Row.Name = FText::FromString(AbTo::Str(E.name)); Row.Location = AbTo::Vec(E.pos); Row.Radius = E.radius;
			for (const ab::Foe F : E.foes) { Row.Foes.Add(AbTo::Name(ab::GetFoe(F).id)); }
		}
		Touch(Book->Encounters); ++Count;
	}
	Touch(Book);
	return Count;
}

void UAbBakeLibrary::ResetLooks()
{
	UAbCatalogue* Book = Catalogue();
	if (Book->Presentation) { Book->Presentation->Fill(); Touch(Book->Presentation); }
}
int32 UAbBakeLibrary::PieceCount() { return ab::kPieces; }
int32 UAbBakeLibrary::BakeKit(int32 First, int32 Last)
{
	UAbCatalogue* Book = Catalogue();
	Book->Pieces.SetNum(ab::kPieces);
	int32 Count = 0;
	for (int32 I = FMath::Max(First, 0); I <= Last && I < ab::kPieces; ++I)
	{
		const ab::KitMesh Kit = ab::MakeFine(static_cast<ab::Piece>(I));
		// Water, lava and mirrors move or reflect in their materials. Everything else is solid architecture, which suits Nanite.
		bool bPlain = false;
		for (const ab::MeshPart& P : Kit.parts) { bPlain |= P.mat == ab::Mat::Water || P.mat == ab::Mat::Lava || P.mat == ab::Mat::Mirror; }
		Book->Pieces[I] = FromKit(FString(kBaked) / TEXT("Kit"), TEXT("SM_") + AbTo::Str(Kit.id), Kit, Book->KitMaterials, ESolid::Hulls, !bPlain);
		Count += Book->Pieces[I] ? 1 : 0;
	}
	Touch(Book);
	return Count;
}

bool UAbBakeLibrary::BakeSky()
{
	UAbCatalogue* Book = Catalogue();
	const auto Paint = [Book](int32 I) { return Book->SkyMaterials.IsValidIndex(I) ? Book->SkyMaterials[I].Get() : nullptr; };
	// A dome that follows the camera.
	TArray<FPart> Dome;
	FPart& D = Dome.AddDefaulted_GetRef();
	D.Slot = TEXT("Sky"); D.Material = Paint(0);
	constexpr int32 Seg = 48, Rings = 24;
	for (int32 J = 0; J <= Rings; ++J)
	{
		for (int32 I = 0; I <= Seg; ++I)
		{
			const float Ph = PI * J / Rings, Th = 2.f * PI * I / Seg;
			FCorner& C = D.Corners.AddDefaulted_GetRef();
			C.Normal = -FVector3f(FMath::Sin(Ph) * FMath::Cos(Th), FMath::Sin(Ph) * FMath::Sin(Th), FMath::Cos(Ph));
			C.Pos = C.Normal * -900000.f; C.UV = FVector2f(static_cast<float>(I) / Seg, static_cast<float>(J) / Rings);
		}
	}
	for (uint32 J = 0; J < Rings; ++J) { for (uint32 I = 0; I < Seg; ++I) { const uint32 A = J * (Seg + 1) + I, B = A + Seg + 1; D.Faces.Append({A, B, A + 1, A + 1, B, B + 1}); } }
	Book->SkyDome = MakeMesh(FString(kBaked) / TEXT("Sky"), TEXT("SM_Sky"), Dome, nullptr, ESolid::None, false);
	// Rain and snow: cards that all start at one point. The material reads each card's own place from its colour.
	Book->Falling.SetNum(2);
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		TArray<FPart> Parts;
		FPart& P = Parts.AddDefaulted_GetRef();
		P.Slot = TEXT("Drops"); P.Material = Paint(1 + Kind);
		ab::Rng Dice(static_cast<uint32>(31 + Kind));
		for (int32 I = 0; I < 5200; ++I)
		{
			// Colours are stored with a curve, so undo it first to keep the spread even.
			const FVector4f Own(FMath::Pow(Dice.F(), 2.2f), FMath::Pow(Dice.F(), 2.2f), FMath::Pow(Dice.F(), 2.2f), Dice.F());
			const uint32 V = static_cast<uint32>(P.Corners.Num());
			for (int32 K = 0; K < 4; ++K)
			{
				FCorner& C = P.Corners.AddDefaulted_GetRef();
				C.UV = FVector2f(K == 1 || K == 2 ? 1.f : 0.f, K >= 2 ? 1.f : 0.f);
				// Spread out a little here, because the engine drops triangles without an area.
				C.Pos = FVector3f(C.UV.X * 2.f, C.UV.Y * 2.f, 0.f); C.Normal = FVector3f(0.f, 0.f, 1.f); C.Colour = Own;
			}
			P.Faces.Append({V, V + 1, V + 2, V, V + 2, V + 3});
		}
		Book->Falling[Kind] = MakeMesh(FString(kBaked) / TEXT("Sky"), Kind == 0 ? TEXT("SM_Rain") : TEXT("SM_Snow"), Parts, nullptr, ESolid::None, false);
	}
	Touch(Book);
	return Book->SkyDome && Book->Falling[0] && Book->Falling[1];
}

namespace
{
/** Reads the figure files that Tools/Art/people writes. Every read is checked, so a cut-off file is refused. */
struct FFigureFile
{
	TArray<uint8> Data;
	int64 At = 4;
	bool bGood = true;
	template <class T> TArray<T> Take(int64 Count)
	{
		TArray<T> Out;
		const int64 Size = Count * static_cast<int64>(sizeof(T));
		if (!bGood || Count < 0 || Count > 100000000 || At + Size > Data.Num()) { bGood = false; return Out; }
		Out.SetNumUninitialized(static_cast<int32>(Count));
		if (Size > 0) { FMemory::Memcpy(Out.GetData(), Data.GetData() + At, static_cast<SIZE_T>(Size)); }
		At += Size;
		return Out;
	}
	uint32 One() { const TArray<uint32> V = Take<uint32>(1); return V.Num() > 0 ? V[0] : 0u; }
};

/** The bytes of a figure file, or none. */
TArray<uint8> FigureBytes(const FString& Id)
{
	TArray<uint8> Out;
	const FString File = FPaths::ProjectContentDir() / TEXT("Afterbell/Import/People") / (Id + TEXT(".abm"));
	if (!FFileHelper::LoadFileToArray(Out, *File, FILEREAD_Silent)) { UE_LOG(LogAfterbell, Error, TEXT("%s cannot be read"), *File); }
	return Out;
}
TArray<uint8> FigureBytes(const ab::SkinBody& Body)
{
	const std::vector<uint8_t> From = ab::WriteBody(Body);
	TArray<uint8> Out;
	Out.SetNumUninitialized(static_cast<int32>(From.size()));
	FMemory::Memcpy(Out.GetData(), From.data(), From.size());
	return Out;
}

/** One skinned body from the bytes of its file, or null when there are none or they are damaged. */
USkeletalMesh* MakeBody(const FString& Id, TArray<uint8> Bytes, bool bHorse, bool bGiant)
{
	FFigureFile In;
	In.Data = MoveTemp(Bytes);
	if (In.Data.Num() < 12 || FMemory::Memcmp(In.Data.GetData(), "ABM1", 4) != 0) { UE_LOG(LogAfterbell, Error, TEXT("%s is no figure file"), *Id); return nullptr; }
	const FString Name = TEXT("SK_") + Id;
	bool bNew = false;
	USkeletalMesh* Mesh = Asset<USkeletalMesh>(FString(kBaked) / TEXT("People"), Name, bNew);
	UAbCatalogue* Book = UAbBakeLibrary::Catalogue();
	// The file of a guardian does not change when his skeleton grows, but the mesh made from it does.
	const uint32 Now = FCrc::MemCrc32(In.Data.GetData(), In.Data.Num(), bGiant ? 11u + static_cast<uint32>(ab::kGiantBones) : 11u);
	const uint32* Then = Book->Stamps.Find(FName(*Name));
	if (!bNew && Then && *Then == Now) { return Mesh; }

	const int32 Main = static_cast<int32>(In.One()), Lods = static_cast<int32>(In.One());
	const TArray<float> Frames = In.Take<float>(static_cast<int64>(Main) * 12);
	const bool bFits = bHorse ? Main == ab::kHorseBones : bGiant ? Main == ab::kGiantFew || Main == ab::kGiantMain : Main == ab::kMainBones;
	if (!bFits || Lods < 1 || Lods > 6 || !In.bGood) { UE_LOG(LogAfterbell, Error, TEXT("%s has another layout"), *Id); return nullptr; }
	// A horse stands on her own skeleton. A person gets the half-way bones added, and a guardian also has more joints behind them.
	const int32 All = bHorse ? ab::kHorseBones : bGiant ? ab::kGiantBones : ab::kBones;
	std::vector<ab::Frame3> Bind(static_cast<size_t>(All));
	for (int32 I = 0; I < Main; ++I)
	{
		const float* F = Frames.GetData() + I * 12;
		// The files are rounded, and Unreal wants axes of exactly one.
		Bind[static_cast<size_t>(bGiant ? ab::GiantBone(I) : I)] = {{ab::Norm({F[3], F[4], F[5]}), ab::Norm({F[6], F[7], F[8]}), ab::Norm({F[9], F[10], F[11]})}, {F[0], F[1], F[2]}};
	}
	// Where nothing swings the file ends before the bones for it. They rest on the chest, as in the rules.
	for (int32 I = Main; bGiant && I < ab::kGiantMain; ++I) { Bind[static_cast<size_t>(ab::GiantBone(I))] = Bind[static_cast<size_t>(ab::Joint::Chest)]; }
	if (bGiant) { std::array<ab::Frame3, ab::kGiantBones> Whole; std::copy(Bind.begin(), Bind.end(), Whole.begin()); ab::HalfBones(Whole); std::copy(Whole.begin(), Whole.end(), Bind.begin()); }
	else if (!bHorse) { std::array<ab::Frame3, ab::kBones> Whole; std::copy(Bind.begin(), Bind.end(), Whole.begin()); ab::HalfBones(Whole); std::copy(Whole.begin(), Whole.end(), Bind.begin()); }
	// Every bone hangs directly from the root, because the rules place each one by itself.
	FReferenceSkeleton Bones;
	{
		FReferenceSkeletonModifier Change(Bones, nullptr);
		Change.Add(FMeshBoneInfo(TEXT("Root"), TEXT("Root"), INDEX_NONE), FTransform::Identity);
		for (int32 I = 0; I < All; ++I)
		{
			const FString Bone = AbTo::Str(bHorse ? ab::HorseBoneName(I) : ab::BoneName(I));
			const ab::Frame3& F = Bind[static_cast<size_t>(I)];
			Change.Add(FMeshBoneInfo(FName(*Bone), Bone, 0), FTransform(AbTo::Quat(F.m), AbTo::Vec(F.pos)));
		}
	}
	TArray<FMeshDescription> Shapes;
	Shapes.SetNum(Lods);
	TArray<FSkeletalMaterial> Slots;
	for (FMeshDescription& Desc : Shapes)
	{
		FSkeletalMeshAttributes Attributes(Desc);
		Attributes.Register();
		TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector2f> UVs = Attributes.GetVertexInstanceUVs();
		TVertexInstanceAttributesRef<FVector4f> Colours = Attributes.GetVertexInstanceColors();
		TPolygonGroupAttributesRef<FName> Names = Attributes.GetPolygonGroupMaterialSlotNames();
		FSkinWeightsVertexAttributesRef Skin = Attributes.GetVertexSkinWeights();
		UVs.SetNumChannels(1);
		const uint32 Sections = In.One();
		for (uint32 S = 0; S < Sections && In.bGood; ++S)
		{
			TArray<uint8> Letters = In.Take<uint8>(In.One());
			Letters.Add(0);
			const FString Slot = UTF8_TO_TCHAR(reinterpret_cast<const char*>(Letters.GetData()));
			const int64 Points = In.One(), Corners = In.One();
			const TArray<FVector3f> Pos = In.Take<FVector3f>(Points), Nrm = In.Take<FVector3f>(Points);
			const TArray<FVector2f> UV = In.Take<FVector2f>(Points);
			const TArray<uint8> Shade = In.Take<uint8>(Points), Which = In.Take<uint8>(Points * 4), Much = In.Take<uint8>(Points * 4);
			const TArray<uint32> Faces = In.Take<uint32>(Corners);
			if (!In.bGood) { break; }
			const FName SlotName(*Slot);
			if (!Slots.ContainsByPredicate([SlotName](const FSkeletalMaterial& M) { return M.MaterialSlotName == SlotName; }))
			{
				const FString Surface = AbTo::Str(ab::SurfaceOf(AbFrom::Str(Slot)));
				const FString Path = FString::Printf(TEXT("/Game/Afterbell/Materials/People/MI_%s.MI_%s"), *Surface, *Surface);
				UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
				if (!Look) { UE_LOG(LogAfterbell, Error, TEXT("%s has no surface called %s"), *Id, *Surface); }
				Slots.Add(FSkeletalMaterial(Look, SlotName, SlotName));
			}
			const FPolygonGroupID Group = Desc.CreatePolygonGroup();
			Names[Group] = SlotName;
			TArray<FVertexInstanceID> Made;
			Made.Reserve(Pos.Num());
			for (int32 I = 0; I < Pos.Num(); ++I)
			{
				const FVertexID Vertex = Desc.CreateVertex();
				Positions[Vertex] = Pos[I];
				UE::AnimationCore::FBoneWeight Pull[4];
				int32 Count = 0;
				for (int32 K = 0; K < 4; ++K) { if (Much[I * 4 + K] > 0) { Pull[Count++] = UE::AnimationCore::FBoneWeight(static_cast<FBoneIndexType>(Which[I * 4 + K] + 1), static_cast<uint8>(Much[I * 4 + K])); } }
				Skin.Set(Vertex, UE::AnimationCore::FBoneWeights::Create(MakeArrayView(Pull, Count)));
				const FVertexInstanceID Corner = Desc.CreateVertexInstance(Vertex);
				const float Dark = static_cast<float>(Shade[I]) / 255.f;
				Normals[Corner] = Nrm[I]; UVs.Set(Corner, 0, UV[I]); Colours[Corner] = FVector4f(Dark, Dark, Dark, 1.f);
				Made.Add(Corner);
			}
			for (int32 I = 0; I + 2 < Faces.Num(); I += 3)
			{
				const uint32 A = Faces[I], B = Faces[I + 1], C = Faces[I + 2], Limit = static_cast<uint32>(Made.Num());
				if (A < Limit && B < Limit && C < Limit && A != B && B != C && A != C) { const FVertexInstanceID Three[3] = {Made[A], Made[B], Made[C]}; Desc.CreateTriangle(Group, MakeArrayView(Three, 3)); }
			}
		}
	}
	if (!In.bGood) { UE_LOG(LogAfterbell, Error, TEXT("%s ends too early"), *Id); return nullptr; }

	// The converter only fills an empty mesh.
	if (!bNew)
	{
		Mesh->ReleaseResources();
		Mesh->ReleaseResourcesFence.Wait();
		Mesh->GetImportedModel()->LODModels.Empty();
		Mesh->SetNumSourceModels(0);
	}
	TArray<const FMeshDescription*> Ask;
	for (const FMeshDescription& Desc : Shapes) { Ask.Add(&Desc); }
	FStaticToSkeletalMeshConverter::FInitializationParams How;
	How.Materials = Slots;
	if (!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(Mesh, Ask, Bones, How)) { UE_LOG(LogAfterbell, Error, TEXT("%s could not be built"), *Id); return nullptr; }
	Mesh->SetHasVertexColors(true);
	static const float Sizes[6] = {1.f, 0.36f, 0.13f, 0.06f, 0.03f, 0.015f};
	for (int32 L = 0; L < Mesh->GetLODNum(); ++L) { if (FSkeletalMeshLODInfo* Info = Mesh->GetLODInfo(L)) { Info->ScreenSize = FPerPlatformFloat(Sizes[FMath::Min(L, 5)]); } }
	Book->Stamps.Add(FName(*Name), Now);
	Touch(Book);
	Touch(Mesh);
	return Mesh;
}
} // namespace

int32 UAbBakeLibrary::BakePeople()
{
	UAbCatalogue* Book = Catalogue();
	Book->Bodies.SetNum(ab::kLooks);
	int32 Count = 0;
	for (int32 L = 0; L < ab::kLooks; ++L)
	{
		const ab::FigureDef& D = ab::GetFigure(static_cast<ab::Look>(L));
		if (!D.modelled) { Book->Bodies[L] = nullptr; continue; }
		const FString Id = AbTo::Str(D.id);
		TArray<uint8> Bytes = FigureBytes(Id);
		if (L == static_cast<int32>(ab::Look::Ren))
		{
			// Ren comes apart where armor can cover him, and every piece is made to his measure.
			ab::SkinBody Ren;
			if (!ab::ReadBody(Bytes.GetData(), static_cast<size_t>(Bytes.Num()), Ren)) { UE_LOG(LogAfterbell, Error, TEXT("%s is damaged"), *Id); return -1; }
			ab::CutRen(Ren);
			Bytes = FigureBytes(Ren);
			const ab::ArmorForge Forge(Ren);
			Book->Armor.SetNum(ab::kSets * ab::kGearSlots);
			for (int32 I = 0; I < Book->Armor.Num(); ++I)
			{
				const ab::ArmorSet Set = static_cast<ab::ArmorSet>(I / ab::kGearSlots);
				const ab::GearSlot Place = static_cast<ab::GearSlot>(I % ab::kGearSlots);
				USkeletalMesh* Piece = MakeBody(AbTo::Str(ab::ArmorName(Set, Place)), FigureBytes(Forge.Make(Set, Place)), false, false);
				if (!Piece) { return -1; }
				Book->Armor[I] = Piece;
				++Count;
			}
		}
		Book->Bodies[L] = MakeBody(Id, MoveTemp(Bytes), D.mount, D.giant);
		if (!Book->Bodies[L]) { return -1; }
		++Count;
	}
	Touch(Book);
	return Count;
}

int32 UAbBakeLibrary::BakeFigures()
{
	UAbCatalogue* Book = Catalogue();
	Book->Joints.SetNum(ab::kLooks * ab::kJoints);
	Book->Gear.SetNum(ab::kGears);
	int32 Count = 0;
	for (int32 L = 0; L < ab::kLooks; ++L)
	{
		const ab::FigureDef& D = ab::GetFigure(static_cast<ab::Look>(L));
		const FString Id = AbTo::Str(D.id).Replace(TEXT(" "), TEXT("_"));
		for (int32 J = 0; J < ab::kJoints; ++J)
		{
			const ab::KitMesh& Kit = D.parts[static_cast<size_t>(J)];
			const FString Name = FString::Printf(TEXT("SM_%s_%s"), *Id, *AbTo::Str(ab::JointName(static_cast<ab::Joint>(J))));
			Book->Joints[L * ab::kJoints + J] = FromKit(FString(kBaked) / TEXT("Figures") / Id, Name, Kit, Book->BodyMaterials, ESolid::None, false);
			Count += Kit.parts.empty() ? 0 : 1;
		}
	}
	for (int32 I = 0; I < ab::kGears; ++I)
	{
		const ab::KitMesh& Kit = ab::GetGear(static_cast<ab::Gear>(I));
		Book->Gear[I] = FromKit(FString(kBaked) / TEXT("Gear"), FString::Printf(TEXT("SM_Gear_%02d_%s"), I, *AbTo::Str(Kit.id)), Kit, Book->BodyMaterials, ESolid::None, false);
		Count += Book->Gear[I] ? 1 : 0;
	}
	Touch(Book);
	return Count;
}

int32 UAbBakeLibrary::BakeLand(int32 First, int32 Last)
{
	UAbCatalogue* Book = Catalogue();
	constexpr int32 Squares = ab::kLandRows * ab::kLandCols, N = ab::kTileVerts;
	Book->Land.SetNum(Squares);
	Book->Water.SetNum(Squares);
	const int32 WaterMat = static_cast<int32>(ab::Mat::Water);
	UMaterialInterface* Wet = Book->KitMaterials.IsValidIndex(WaterMat) ? Book->KitMaterials[WaterMat].Get() : nullptr;
	int32 Count = 0;
	for (int32 X = FMath::Max(First, 0); X <= FMath::Min(Last, ab::kLandRows - 1); ++X)
	{
		for (int32 Y = 0; Y < ab::kLandCols; ++Y)
		{
			const FVector Base = AAbTile::Corner(X, Y);
			const float Bx = static_cast<float>(Base.X), By = static_cast<float>(Base.Y);
			TArray<FPart> Parts;
			const FCover Cover(Bx, By);
			FPart& Ground = Parts.AddDefaulted_GetRef();
			Ground.Slot = TEXT("Land"); Ground.Material = Book->LandMaterial;
			for (int32 J = 0; J < N; ++J)
			{
				for (int32 I = 0; I < N; ++I)
				{
					const float Px = Bx + I * ab::kGrid, Py = By + J * ab::kGrid, Z = ab::World::Height(Px, Py);
					FCorner& C = Ground.Corners.AddDefaulted_GetRef();
					C.Pos = FVector3f(I * ab::kGrid, J * ab::kGrid, Z);
					C.Normal = GroundNormal(Px, Py, 100.f);
					C.UV = FVector2f(Px / 500.f, Py / 500.f);
					C.Colour = Cover.At(I, J);
				}
			}
			// Split along the (1,0)-(0,1) diagonal, the same way World::MeshHeight reads the grid.
			for (int32 J = 0; J + 1 < N; ++J)
			{
				for (int32 I = 0; I + 1 < N; ++I)
				{
					const uint32 A = J * N + I, B = A + 1, C = A + N, D = C + 1;
					Ground.Faces.Append({A, C, B, B, C, D});
				}
			}
			Book->Land[AAbTile::Index(X, Y)] = MakeMesh(FString(kBaked) / TEXT("Land"), FString::Printf(TEXT("SM_Land_%02d_%02d"), X, Y), Parts, nullptr, ESolid::Exact, false);
			++Count;

			// Water. Panes share their corners, so a falling river has no steps.
			TArray<FPart> Sheets;
			FPart& Sea = Sheets.AddDefaulted_GetRef();
			Sea.Slot = TEXT("Water"); Sea.Material = Wet;
			for (const ab::Pane& P : ab::WaterPanes(Land(), Bx, By))
			{
				const uint32 V = static_cast<uint32>(Sea.Corners.Num());
				for (const ab::Vec3& At : P.p)
				{
					FCorner& C = Sea.Corners.AddDefaulted_GetRef();
					C.Pos = FVector3f(At.x - Bx, At.y - By, At.z); C.Normal = FVector3f(P.n.x, P.n.y, P.n.z);
					C.UV = FVector2f(At.x / 900.f, At.y / 900.f);
				}
				Sea.Faces.Append({V, V + 2, V + 1, V + 1, V + 2, V + 3});
			}
			Book->Water[AAbTile::Index(X, Y)] = Sea.Faces.Num() > 0 ? MakeMesh(FString(kBaked) / TEXT("Water"), FString::Printf(TEXT("SM_Water_%02d_%02d"), X, Y), Sheets, nullptr, ESolid::None, false) : nullptr;
		}
	}
	Touch(Book);
	return Count;
}

bool UAbBakeLibrary::BakeFarLand()
{
	UAbCatalogue* Book = Catalogue();
	constexpr int32 N = 129, M = 257;     // points along x and along y
	constexpr float Step = (ab::kMapNorth - ab::kMapSouth) / (N - 1);
	static_assert((M - 1) * ab::kLandRows == (N - 1) * ab::kLandCols);
	TArray<FPart> Parts;
	Parts.SetNum(2);
	FPart& Ground = Parts[0];
	Ground.Slot = TEXT("Land"); Ground.Material = Book->LandMaterial;
	for (int32 J = 0; J < M; ++J)
	{
		for (int32 I = 0; I < N; ++I)
		{
			const float X = ab::kMapSouth + I * Step, Y = ab::kMapWest + J * Step;
			// Each point takes the lowest land around it, and sinks a little more, so the coarse copy never pokes through the real one.
			float Low = 1e9f;
			for (int32 V = -4; V <= 4; ++V) { for (int32 U = -4; U <= 4; ++U) { Low = FMath::Min(Low, ab::World::Height(X + U * Step * 0.25f, Y + V * Step * 0.25f)); } }
			FCorner& C = Ground.Corners.AddDefaulted_GetRef();
			C.Pos = FVector3f(X, Y, Low - 150.f);
			C.Normal = GroundNormal(X, Y, Step * 0.5f);
			C.UV = FVector2f(X / 500.f, Y / 500.f);
			C.Colour = GroundKind(X, Y);
		}
	}
	for (int32 J = 0; J + 1 < M; ++J) { for (int32 I = 0; I + 1 < N; ++I) { const uint32 A = J * N + I; Ground.Faces.Append({A, A + N, A + 1, A + 1, A + N, A + N + 1}); } }
	FPart& Sea = Parts[1];
	const int32 WaterMat = static_cast<int32>(ab::Mat::Water);
	Sea.Slot = TEXT("Water"); Sea.Material = Book->KitMaterials.IsValidIndex(WaterMat) ? Book->KitMaterials[WaterMat].Get() : nullptr;
	// Lines at both ends of each slope of the tide, so the material lifts this sheet like the near water.
	constexpr float Far = 1200000.f;
	const float Rows[6] = {-Far, ab::kTideEdge - ab::kTideFade, ab::kTideEdge, ab::kCoveNorth, ab::kCoveNorth + ab::kTideFade, Far};
	const float Columns[4] = {-Far, ab::kCoveEast, ab::kCoveEast + ab::kTideFade, Far};
	for (const float X : Rows) { for (const float Y : Columns) { FCorner& C = Sea.Corners.AddDefaulted_GetRef(); C.Pos = FVector3f(X, Y, -60.f); C.Normal = FVector3f(0.f, 0.f, 1.f); C.UV = FVector2f(X / 900.f, Y / 900.f); } }
	for (uint32 I = 0; I < 5; ++I) { for (uint32 K = 0; K < 3; ++K) { const uint32 A = I * 4 + K; Sea.Faces.Append({A, A + 1, A + 4, A + 4, A + 1, A + 5}); } }
	// The lake of the second shore lies far above the sea, so it needs panes of its own.
	for (int32 J = 0; J + 1 < M; ++J)
	{
		for (int32 I = 0; I + 1 < N; ++I)
		{
			const float X = ab::kMapSouth + I * Step, Y = ab::kMapWest + J * Step, Level = Y > ab::kFarShore ? ab::World::WaterAt(X + Step * 0.5f, Y + Step * 0.5f) : 0.f;
			if (Level < 2700.f) { continue; }
			const uint32 V = static_cast<uint32>(Sea.Corners.Num());
			for (const FVector2f& P : {FVector2f(X, Y), FVector2f(X + Step, Y), FVector2f(X, Y + Step), FVector2f(X + Step, Y + Step)}) { FCorner& C = Sea.Corners.AddDefaulted_GetRef(); C.Pos = FVector3f(P.X, P.Y, Level - 60.f); C.Normal = FVector3f(0.f, 0.f, 1.f); C.UV = FVector2f(P.X / 900.f, P.Y / 900.f); }
			Sea.Faces.Append({V, V + 2, V + 1, V + 1, V + 2, V + 3});
		}
	}
	Book->FarLand = MakeMesh(FString(kBaked) / TEXT("Land"), TEXT("SM_FarLand"), Parts, nullptr, ESolid::None, false);
	Touch(Book);
	return Book->FarLand != nullptr;
}

bool UAbBakeLibrary::BakeMapPicture(int32 Size)
{
	const std::vector<uint8_t> Picture = ab::Screens::MapPicture(Size);
	const int32 Wide = Size * ab::kLandCols / ab::kLandRows;
	if (Picture.size() != static_cast<size_t>(Size) * static_cast<size_t>(Wide) * 4u) { return false; }
	TArray<uint8> Swapped;
	Swapped.SetNumUninitialized(static_cast<int32>(Picture.size()));
	for (int32 I = 0; I < Swapped.Num(); I += 4) { const size_t K = static_cast<size_t>(I); Swapped[I] = Picture[K + 2]; Swapped[I + 1] = Picture[K + 1]; Swapped[I + 2] = Picture[K]; Swapped[I + 3] = Picture[K + 3]; }
	bool bNew = false;
	UTexture2D* Texture = Asset<UTexture2D>(kBaked, TEXT("T_Map"), bNew);
	Texture->PreEditChange(nullptr);
	Texture->Source.Init(Wide, Size, 1, 1, TSF_BGRA8, Swapped.GetData());
	Texture->SRGB = true;
	Texture->CompressionSettings = TC_EditorIcon;
	Texture->MipGenSettings = TMGS_NoMipmaps;
	Texture->LODGroup = TEXTUREGROUP_UI;
	Texture->NeverStream = true;
	Texture->AddressX = TA_Clamp; Texture->AddressY = TA_Clamp;
	Texture->PostEditChange();
	Touch(Texture);
	UAbCatalogue* Book = Catalogue();
	Book->MapPicture = Texture;
	Touch(Book);
	return true;
}

TArray<FString> UAbBakeLibrary::WriteSounds(const FString& Folder)
{
	TArray<FString> Out;
	const std::vector<ab::SoundDef>& Defs = ab::Sounds();
	for (int32 I = 0; I < static_cast<int32>(Defs.size()); ++I)
	{
		const ab::SoundDef& D = Defs[static_cast<size_t>(I)];
		const std::string Bytes = ab::WavBytes(ab::RenderSound(I));
		const FString Name = TEXT("S_") + AbTo::Str(D.id);
		const TArrayView<const uint8> View(reinterpret_cast<const uint8*>(Bytes.data()), static_cast<int32>(Bytes.size()));
		if (!FFileHelper::SaveArrayToFile(View, *(Folder / Name + TEXT(".wav")))) { UE_LOG(LogAfterbell, Error, TEXT("Cannot write %s"), *Name); return {}; }
		Out.Add(FString::Printf(TEXT("%s|%d"), *Name, D.loop ? 1 : 0));
	}
	return Out;
}

int32 UAbBakeLibrary::ClearSquares()
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World) { return 0; }
	TArray<AAbTile*> Old;
	for (TActorIterator<AAbTile> It(World); It; ++It) { Old.Add(*It); }
	for (AAbTile* T : Old) { World->EditorDestroyActor(T, true); }
	return Old.Num();
}

TArray<AAbTile*> UAbBakeLibrary::PlaceSquares(int32 Layer)
{
	TArray<AAbTile*> Out;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World || Layer < 0 || Layer >= ab::kLayers) { return Out; }
	const UAbCatalogue* Book = Catalogue();
	TSet<FIntPoint> Used;
	for (const ab::Placement& P : Land().items) { if (static_cast<int32>(P.layer) == Layer) { Used.Add(AAbTile::At(P.pos)); } }
	for (int32 X = 0; X < ab::kLandRows; ++X)
	{
		for (int32 Y = 0; Y < ab::kLandCols; ++Y)
		{
			if (Layer != 0 && !Used.Contains(FIntPoint(X, Y))) { continue; }
			AAbTile* Tile = World->SpawnActor<AAbTile>(AAbTile::StaticClass(), FTransform(AAbTile::Corner(X, Y)));
			if (!Tile) { continue; }
			if (!Tile->Build(*Book, Land(), X, Y, static_cast<uint8>(Layer))) { World->EditorDestroyActor(Tile, false); continue; }
			const FString LayerId = AbTo::Str(ab::LayerName(static_cast<ab::Layer>(Layer)));
			Tile->SetActorLabel(FString::Printf(TEXT("%s_%02d_%02d"), *LayerId, X, Y));
			Tile->SetFolderPath(FName(*(TEXT("Squares/") + LayerId)));
			Tile->MarkPackageDirty();
			Out.Add(Tile);
		}
	}
	return Out;
}

TArray<FString> UAbBakeLibrary::Check()
{
	TArray<FString> Out;
	const UAbCatalogue* B = Catalogue();
	const auto Need = [&Out](bool bOk, const FString& What) { if (!bOk) { Out.Add(What); } };
	const auto Full = [](const auto& List, int32 Count) { if (List.Num() != Count) { return false; } for (const auto& Each : List) { if (Each == nullptr) { return false; } } return true; };
	Need(B->Tuning != nullptr, TEXT("tuning"));
	Need(B->Skills && B->Skills->Nodes.Num() == 1200 && B->Skills->LinkCount == 1476, TEXT("skill map with 1,200 nodes and 1,476 links"));
	Need(Full(B->Weapons, ab::kWeapons), TEXT("weapons"));
	Need(Full(B->Bosses, ab::kBosses), TEXT("bosses"));
	Need(B->Foes.Num() == static_cast<int32>(ab::Foe::Count), TEXT("foes"));
	for (int32 I = 0; I < B->Foes.Num(); ++I) { if (!B->Foes[I] && static_cast<ab::Foe>(I) != ab::Foe::Boss) { Out.Add(FString::Printf(TEXT("foe %d"), I)); } }
	Need(B->Encounters && B->Encounters->Rows.Num() == static_cast<int32>(Land().encounters.size()), TEXT("encounters"));
	Need(B->Presentation && B->Presentation->Regions.Num() == ab::kRegions, TEXT("regional looks"));
	Need(Full(B->Pieces, ab::kPieces), TEXT("kit pieces"));
	Need(B->Joints.Num() == ab::kLooks * ab::kJoints, TEXT("figures"));
	for (int32 I = 0; I < B->Joints.Num(); ++I) { if (!ab::GetFigure(static_cast<ab::Look>(I / ab::kJoints)).parts[static_cast<size_t>(I % ab::kJoints)].parts.empty() && !B->Joints[I]) { Out.Add(FString::Printf(TEXT("figure part %d"), I)); } }
	Need(Full(B->Gear, ab::kGears), TEXT("gear"));
	for (int32 I = 0; I < ab::kLooks; ++I) { const ab::FigureDef& D = ab::GetFigure(static_cast<ab::Look>(I)); Need(!D.modelled || (B->Bodies.IsValidIndex(I) && B->Bodies[I]), TEXT("body of ") + AbTo::Str(D.id)); }
	Need(B->Armor.Num() == ab::kSets * ab::kGearSlots && !B->Armor.ContainsByPredicate([](const TSoftObjectPtr<USkeletalMesh>& P) { return P.IsNull(); }), TEXT("armor"));
	Need(B->Land.Num() == ab::kLandRows * ab::kLandCols && !B->Land.ContainsByPredicate([](const TSoftObjectPtr<UStaticMesh>& P) { return P.IsNull(); }), TEXT("land squares"));
	Need(B->FarLand != nullptr, TEXT("distant land"));
	Need(Full(B->KitMaterials, ab::kMats), TEXT("kit materials"));
	Need(Full(B->BodyMaterials, ab::kMats), TEXT("figure materials"));
	Need(Full(B->VeilMaterials, static_cast<int32>(ab::Veil::Count) - 1), TEXT("spirit materials"));
	Need(Full(B->EffectMaterials, 3), TEXT("effect materials"));
	Need(B->LandMaterial != nullptr, TEXT("land material"));
	Need(B->Weather && B->SkyDome && Full(B->SkyMaterials, 3) && Full(B->Falling, 2), TEXT("sky and weather"));
	Need(Full(B->Sounds, static_cast<int32>(ab::Sounds().size())), TEXT("sounds"));
	Need(B->MapPicture != nullptr, TEXT("map picture"));
	Need(Full(B->Layers, ab::kLayers), TEXT("data layers"));
	return Out;
}
